from pathlib import Path
import json, copy
import numpy as np
from PIL import Image
root=Path(__file__).resolve().parent; tex=root.parent/'textures'
n=256; y,x=np.mgrid[0:n,0:n]*2*np.pi/n
# PNG rows are top-down; tangent V increases upward.
def save(name,h,strength):
    dx=(np.roll(h,-1,1)-np.roll(h,1,1))*n/2
    dy=-(np.roll(h,-1,0)-np.roll(h,1,0))*n/2
    v=np.stack([-dx*strength,-dy*strength,np.ones_like(h)],axis=-1); v/=np.linalg.norm(v,axis=-1,keepdims=True)
    Image.fromarray(np.rint((v*.5+.5)*255).astype('uint8')).save(tex/name)
save('normal_flat.png',np.zeros_like(x),1)
save('normal_ripples.png',np.sin(3*x+5*y)+.45*np.sin(7*x-3*y)+.25*np.cos(11*x+9*y),.009)
# Rounded periodic tile relief, with staggered rows.
row=(y/(2*np.pi)*6)%1; col=(x/(2*np.pi)*4+ .5*(np.floor(y/(2*np.pi)*6)%2))%1
h=np.clip(np.minimum(np.minimum(row,1-row),np.minimum(col,1-col))*12,0,1); h=h*h*(3-2*h)
save('normal_bricks.png',h,.012)
def prim(**kw):
    return dict(type='cube',ambient=[.13,.16,.20],diffuse=[.42,.48,.55],specular=[.8,.8,.8],shininess=32,**kw)
def group(pos,scale,p,rot=None):
    g=dict(translate=pos,scale=scale,primitives=[p]);
    if rot:g['rotate']=rot
    return g
def scene(name,groups,ambient=.25,diffuse=.85,spec=.7):
    d=dict(name=name,globalData=dict(ambientCoeff=ambient,diffuseCoeff=diffuse,specularCoeff=spec),cameraData=dict(position=[0,11,15],look=[0,-.65,-1],up=[0,1,0],heightAngle=55),groups=[dict(lights=[dict(type='directional',color=[1,1,1],direction=[-.55,-1,-.7])])]+groups)
    write(name,d)
def write(name,d):
    (root/(name+'.json')).write_text(json.dumps(d,indent=2)+'\n')
def normal(name='normal_bricks.png',**kw):return prim(normalMapFile='textures/'+name,normalU=2,normalV=2,**kw)
def pair(a,b):return [group([-3.2,0,0],[5.8,.2,7],a),group([3.2,0,0],[5.8,.2,7],b)]
scene('01_neutral',pair(prim(),normal('normal_flat.png')))
scene('02_relief',pair(prim(),normal()))
scene('03_strength',[group([x,0,0],[4,.2,6],normal(normalStrength=s)) for x,s in [(-4.5,0),(0,1),(4.5,3)]])
scene('04_transforms',[group([-3,0,0],[4,.5,5],normal(),[0,1,0,35]),group([3,0,0],[5,1.5,2],normal(),[0,0,1,30])])
scene('05_missing',pair(prim(),normal('nonexistent_normal.png')))
scene('06_ambient_only',pair(prim(),normal()),1,0,0)
scene('07_animated_normals',pair(normal('normal_ripples.png'),normal('normal_ripples.png',normalScrollU=.13,normalScrollV=.07)))
scene('08_water_layers',pair(normal('normal_ripples.png',normalScrollU=.12,normalScrollV=.04),normal('normal_ripples.png',normalScrollU=.12,normalScrollV=.04,normalScroll2U=-.08,normalScroll2V=.10,normalLayerMix=.5)))
d=json.loads((root.parent/'particles'/'10_skyline_particles.json').read_text()); d['name']='09_skyline_normal_water'; p=d['groups'][1]['primitives'][0]; p.update(normalMapFile='textures/normal_ripples.png',normalU=8,normalV=4,normalStrength=1.4,normalScrollU=.08,normalScrollV=.025,normalScroll2U=-.035,normalScroll2V=.065,normalLayerMix=.5); p['specular']=[.8,.8,.8]; p['shininess']=48; write(d['name'],d)
scene('10_mixed_maps',[group([-4,0,0],[3,.2,5],prim(textureFile='textures/scroll_checker.png',textureU=2,textureV=2,blend=1)),group([0,0,0],[3,.2,5],normal()),group([4,0,0],[3,.2,5],normal(textureFile='textures/scroll_checker.png',textureU=2,textureV=2,blend=1))])
