#!/usr/bin/env python3
"""Bake a world-aligned height grid and land-cover atlas. Offline fallback uses NYC building elevations.
Optional --dem GeoTIFF (USGS bare earth, meters), --roads / --parks WGS84 GeoJSON,
--imagery georeferenced RGB GeoTIFF. Requires numpy scipy pillow; rasterio for TIFF inputs.
"""
import argparse, struct, math, json, urllib.request, urllib.parse, time, hashlib, os
from pathlib import Path
import numpy as np
from scipy.spatial import cKDTree
from PIL import Image, ImageDraw
from bake_footprints import to_world, ORIGIN_LAT, ORIGIN_LON, EARTH_RADIUS_M, GRID_BEARING_DEG
ROOT=Path(__file__).resolve().parents[1]/'resources/city'
X0,Z0=-8000,-8000; DX=50; NX,NZ=521,321

def buildings():
    with (ROOT/'manhattan.bin').open('rb') as f:
        magic,version,n=struct.unpack('<4sII',f.read(12)); assert magic==b'NYCB' and version==2
        for _ in range(n):
            bid,borough,roof,ground,nr=struct.unpack('<IBffH',f.read(15)); p=None
            for r in range(nr):
                nv=struct.unpack('<H',f.read(2))[0]; a=np.frombuffer(f.read(nv*8),dtype='<f4').reshape(-1,2)
                if r==0: p=a.mean(axis=0)
            if p is not None and np.isfinite(ground) and -15<ground<250: yield (*p,ground)

def lonlat(x,z):
    b=math.radians(GRID_BEARING_DEG); e=x*math.sin(b)+z*math.cos(b); n=x*math.cos(b)-z*math.sin(b)
    return ORIGIN_LON+np.degrees(e/(EARTH_RADIUS_M*math.cos(math.radians(ORIGIN_LAT)))), ORIGIN_LAT+np.degrees(n/EARTH_RADIUS_M)

def sample_raster(path,x,z,bands):
    import rasterio
    from rasterio.warp import transform
    lon,lat=lonlat(x,z)
    with rasterio.open(path) as ds:
        xx,yy=transform('EPSG:4326',ds.crs,lon.ravel(),lat.ravel()); vals=np.array(list(ds.sample(zip(xx,yy),indexes=bands,masked=True)),dtype=float)
        # Explicit bounds and nodata checks; retain fallback outside source.
        valid=(np.array(xx)>=ds.bounds.left)&(np.array(xx)<=ds.bounds.right)&(np.array(yy)>=ds.bounds.bottom)&(np.array(yy)<=ds.bounds.top)
        valid &= np.all(np.isfinite(vals),axis=1)
        for j,b in enumerate(bands):
            nd=ds.nodatavals[b-1]
            if nd is not None: valid &= vals[:,j]!=nd
        return vals.reshape(x.shape+(len(bands),)),valid.reshape(x.shape)

def download_dem():
    cache=ROOT.parent.parent/'tools/.cache';cache.mkdir(parents=True,exist_ok=True);out=cache/'terrain_dem.tif'
    lon,lat=lonlat(np.array([X0,X0,18000,18000]),np.array([Z0,8000,Z0,8000]));bbox=','.join(map(str,[lon.min()-.005,lat.min()-.005,lon.max()+.005,lat.max()+.005]))
    url='https://elevation.nationalmap.gov/arcgis/rest/services/3DEPElevation/ImageServer/exportImage?'+urllib.parse.urlencode(dict(bbox=bbox,bboxSR=4326,imageSR=4326,size='1800,1800',format='tiff',pixelType='F32',f='image'))
    print('Downloading USGS elevation raster...')
    with urllib.request.urlopen(url,timeout=180) as r: data=r.read()
    if data[:4] not in (b'II*\x00',b'MM\x00*'): raise RuntimeError('USGS service did not return a TIFF')
    out.write_bytes(data);return out

def download_osm():
    cache=ROOT.parent.parent/'tools/.cache';cache.mkdir(parents=True,exist_ok=True)
    endpoints=['https://overpass-api.de/api/interpreter','https://overpass.private.coffee/api/interpreter']
    override=os.environ.get('NYC_OSM_ENDPOINT')
    if override: endpoints.insert(0,override)
    lon,lat=lonlat(np.array([X0,X0,18000,18000]),np.array([Z0,8000,Z0,8000]))
    south,west,north,east=lat.min()-.005,lon.min()-.005,lat.max()+.005,lon.max()+.005
    def fetch(kind, box):
        bbox=','.join(f'{v:.6f}' for v in box)
        selectors=['way["highway"]'] if kind=='roads' else ['way["leisure"="park"]','way["landuse"="forest"]','way["natural"="wood"]']
        q='[out:json][timeout:60];('+''.join(f'{sel}({bbox});' for sel in selectors)+');out geom;'
        path=cache/('osm_'+hashlib.sha256(q.encode()).hexdigest()[:20]+'.json')
        if path.exists():
            try:
                data=json.loads(path.read_text(encoding='utf-8'))
                if isinstance(data.get('elements'),list) and not data.get('remark'): return data['elements']
            except (ValueError,OSError): pass
        for attempt in range(4):
            endpoint=endpoints[attempt%len(endpoints)]
            request=urllib.request.Request(endpoint,data=urllib.parse.urlencode({'data':q}).encode(),headers={'User-Agent':'NYC-SKY student terrain baker'})
            try:
                with urllib.request.urlopen(request,timeout=90) as r: data=json.load(r)
                if data.get('remark') or not isinstance(data.get('elements'),list): raise RuntimeError(data.get('remark','Invalid response'))
                tmp=path.with_suffix('.tmp');tmp.write_text(json.dumps(data),encoding='utf-8');tmp.replace(path)
                time.sleep(2)
                return data['elements']
            except (OSError,ValueError,RuntimeError) as exc:
                print(f'  {endpoint}: {exc}',flush=True)
                if attempt<3: time.sleep(5*2**attempt)
        raise RuntimeError(f'OSM {kind} tile {bbox} failed. Rerun --download-osm to resume from cache.')
    paths=[]
    for kind in ('roads','parks'):
        step=.045
        ns=math.ceil((north-south)/step); ne=math.ceil((east-west)/step)
        features={}
        for i in range(ns):
            for j in range(ne):
                box=(south+i*step,west+j*step,min(north,south+(i+1)*step),min(east,west+(j+1)*step))
                print(f'{kind}: tile {i*ne+j+1}/{ns*ne}',flush=True)
                for el in fetch(kind,box):
                    tags=el.get('tags',{});coords=[[v['lon'],v['lat']] for v in el.get('geometry',[]) if v and 'lon' in v and 'lat' in v]
                    if kind=='roads' and len(coords)>=2: geometry={'type':'LineString','coordinates':coords}
                    elif kind=='parks' and len(coords)>3 and coords[0]==coords[-1]: geometry={'type':'Polygon','coordinates':[coords]}
                    else: continue
                    features[el['id']]={'type':'Feature','properties':tags,'geometry':geometry}
        if not features: raise RuntimeError(f'No OSM {kind} returned')
        path=cache/(kind+'.geojson');tmp=path.with_suffix('.tmp');tmp.write_text(json.dumps({'type':'FeatureCollection','features':list(features.values())}),encoding='utf-8');tmp.replace(path);paths.append(path)
    return paths

def main():
    p=argparse.ArgumentParser();p.add_argument('--dem');p.add_argument('--download-dem',action='store_true');p.add_argument('--download-osm',action='store_true');p.add_argument('--roads');p.add_argument('--parks');p.add_argument('--imagery');p.add_argument('--vertical-offset',type=float,default=0);a=p.parse_args()
    if a.download_dem and not a.dem:a.dem=download_dem()
    if a.download_osm and not a.dem and not (ROOT/'elevation.bin').exists():
        cached=ROOT.parent.parent/'tools/.cache/terrain_dem.tif'
        if cached.exists():
            a.dem=cached
            print('Reusing cached USGS DEM',flush=True)
    preserve_elevation=not a.dem and (ROOT/'elevation.bin').exists()
    try: previous_sources=json.loads((ROOT/'terrain_sources.json').read_text(encoding='utf-8'))
    except (OSError,ValueError): previous_sources={}
    if a.download_osm:
        roads,parks=download_osm();a.roads=a.roads or roads;a.parks=a.parks or parks
    x,z=np.meshgrid(X0+DX*np.arange(NX),Z0+DX*np.arange(NZ)); pts=np.array(list(buildings())); tree=cKDTree(pts[:,:2]); d,i=tree.query(np.c_[x.ravel(),z.ravel()],k=8); w=1/np.maximum(d,10)**2
    h=(np.sum(w*pts[i,2],axis=1)/w.sum(axis=1)*np.clip(1-(d[:,0]-100)/1800,0,1)).reshape(x.shape)
    if a.dem:
        v,ok=sample_raster(a.dem,x,z,[1]); ok &= (v[:,:,0]>-100)&(v[:,:,0]<1000); h[ok]=v[:,:,0][ok]+a.vertical_offset
    h=np.maximum(h,0.05)
    if not preserve_elevation:
        (ROOT/'elevation.bin').write_bytes(struct.pack('<4sII',b'NYTE',NX,NZ)+h.astype('<f4').tobytes())
    else:
        print('Preserving existing elevation.bin',flush=True)
    W,H=4096,2520
    def pix(c):
        xx,zz=to_world(*c[:2]);return ((xx-X0)/26000*(W-1),(zz-Z0)/16000*(H-1))
    cover=Image.new('RGB',(W,H),(0,0,0)); roads=Image.new('L',(W,H)); parks=Image.new('L',(W,H)); rd=ImageDraw.Draw(roads); pd=ImageDraw.Draw(parks)
    # Approximate Central Park boundary only, not an official park polygon.
    central=[(-73.9819,40.7680),(-73.9730,40.7645),(-73.9497,40.7969),(-73.9587,40.8005)]
    pd.polygon([pix(c) for c in central],fill=255)
    if a.parks:
        parks=Image.new('L',(W,H));pd=ImageDraw.Draw(parks)
        for f in json.load(open(a.parks))['features']:
            g=f.get('geometry') or {}; c=g.get('coordinates',[])
            for poly in ([c] if g.get('type')=='Polygon' else c if g.get('type')=='MultiPolygon' else []):
                if poly: pd.polygon([pix(q) for q in poly[0]],fill=255); [pd.polygon([pix(q) for q in ring],fill=0) for ring in poly[1:]]
    if a.roads:
        for f in json.load(open(a.roads))['features']:
            g=f.get('geometry') or {}; c=g.get('coordinates',[])
            for line in ([c] if g.get('type')=='LineString' else c if g.get('type')=='MultiLineString' else []):
                if len(line)>1: rd.line([pix(q) for q in line],fill=255,width=2)
    # Built-up coverage derived from distance to real footprint centers.
    xx,zz=np.meshgrid(np.linspace(X0,18000,1024),np.linspace(Z0,8000,630)); dd,_=tree.query(np.c_[xx.ravel(),zz.ravel()]); density=Image.fromarray((np.clip(1-dd.reshape(xx.shape)/250,0,1)*255).astype('uint8')).resize((W,H),Image.Resampling.BILINEAR)
    Image.merge('RGB',(roads,parks,density)).save(ROOT/'landcover.png')
    if a.imagery:
        v,ok=sample_raster(a.imagery,xx,zz,[1,2,3]); v[~ok]=0; Image.fromarray(np.clip(v,0,255).astype('uint8')).save(ROOT/'terrain_imagery.png')
    (ROOT/'terrain_sources.json').write_text(json.dumps({'elevation':previous_sources.get('elevation','Existing elevation asset') if preserve_elevation else 'USGS/user GeoTIFF with NYC building fallback' if a.dem else 'NYC building ground elevations, IDW interpolation; not a DEM','roads':'user GeoJSON' if a.roads else 'procedural grid approximation','parks':'user GeoJSON' if a.parks else 'approximate Central Park polygon','imagery':a.imagery is not None,'vertical_offset_m':previous_sources.get('vertical_offset_m',0) if preserve_elevation else a.vertical_offset,'osm_attribution':'© OpenStreetMap contributors, ODbL' if a.download_osm else None},indent=2))
    print('Baked land-cover atlas' if preserve_elevation else f'Baked terrain {NX} {NZ} height range {h.min()} {h.max()}')
if __name__=='__main__':main()
