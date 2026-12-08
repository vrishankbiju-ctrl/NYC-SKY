#!/usr/bin/env python3
"""Bake NYC hydrography into the existing city coordinate system. Requires Pillow.
Use --geojson FILE for an already downloaded WGS84 water-only FeatureCollection.
The default queries NYC's 2022 hydrography service. No synthetic shoreline fallback.
"""
import argparse, json, math, urllib.parse, urllib.request
from pathlib import Path
from PIL import Image, ImageDraw, ImageChops
from bake_footprints import to_world
URL='https://services6.arcgis.com/yG5s3afENB5iO9fj/ArcGIS/rest/services/Hydrography_2022/FeatureServer/8/query'
OUT=Path(__file__).resolve().parents[1]/'resources/city/water_mask.png'
W,H=8192,5042
# World extents must match showCity and surface.frag.
X0,X1,Z0,Z1=-8000,18000,-8000,8000

def query(**kwargs):
    url=URL+'?'+urllib.parse.urlencode(kwargs)
    with urllib.request.urlopen(url,timeout=120) as r: data=json.load(r)
    if 'error' in data: raise RuntimeError(data['error'])
    return data

def download():
    # Envelope wider than building bake to cover the visible water plane.
    common=dict(where='FEATURE_CODE IN (2600,2610,2620,2630,2660)',geometry='-74.17,40.59,-73.75,40.99',geometryType='esriGeometryEnvelope',inSR=4326,spatialRel='esriSpatialRelIntersects')
    ids=query(**common,returnIdsOnly='true',f='json').get('objectIds',[])
    if not ids: raise RuntimeError('No waterbody IDs returned')
    for i in range(0,len(ids),30):
        data=query(objectIds=','.join(map(str,ids[i:i+30])),outFields='OBJECTID,FEATURE_CODE',outSR=4326,returnGeometry='true',f='geojson')
        if data.get('exceededTransferLimit'): raise RuntimeError('Hydrography response truncated; use smaller batches')
        if len(data.get('features',[]))!=len(ids[i:i+30]): raise RuntimeError('Missing hydrography features')
        yield from data['features']
        print(f'Downloaded {min(i+30,len(ids))}/{len(ids)} features')

def pixel(coord):
    x,z=to_world(*coord[:2]); return ((x-X0)/(X1-X0)*W,(z-Z0)/(Z1-Z0)*H)

def add_polygon(mask,poly):
    if not poly or not poly[0]: return
    rings=[[pixel(c) for c in r] for r in poly]
    outer=rings[0]; left=max(0,math.floor(min(x for x,y in outer))); right=min(W,math.ceil(max(x for x,y in outer))+1)
    top=max(0,math.floor(min(y for x,y in outer))); bottom=min(H,math.ceil(max(y for x,y in outer))+1)
    if right<=left or bottom<=top: return
    local=Image.new('L',(right-left,bottom-top)); draw=ImageDraw.Draw(local)
    for i,ring in enumerate(rings): draw.polygon([(x-left,y-top) for x,y in ring],fill=255 if i==0 else 0)
    rect=(left,top,right,bottom); mask.paste(ImageChops.lighter(mask.crop(rect),local),rect)

def main():
    p=argparse.ArgumentParser();p.add_argument('--geojson',type=Path);p.add_argument('--output',type=Path,default=OUT);a=p.parse_args()
    features=json.loads(a.geojson.read_text())['features'] if a.geojson else download()
    mask=Image.new('L',(W,H)); count=0
    for f in features:
        geom=f.get('geometry') or {}; kind=geom.get('type'); coords=geom.get('coordinates',[])
        for poly in ([coords] if kind=='Polygon' else coords if kind=='MultiPolygon' else []):
            add_polygon(mask,poly);count+=1
    if not count or mask.getextrema()!=(0,255): raise RuntimeError('Invalid mask: expected both water and non-water pixels')
    a.output.parent.mkdir(parents=True,exist_ok=True);mask.save(a.output);print(f'Wrote {a.output} ({count} polygons)')
if __name__=='__main__': main()
