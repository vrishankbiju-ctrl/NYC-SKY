"""Generate deterministic scrolling texture tests. Requires Pillow and numpy."""
from pathlib import Path
import json, random, numpy as np
from PIL import Image
ROOT=Path(__file__).resolve().parent
TEX=ROOT.parent/'textures'; TEX.mkdir(exist_ok=True)
n=256
y,x=np.mgrid[0:n,0:n]; u=x/n; v=y/n
checker=np.where(((x//32+y//32)%2)[...,None],np.array([230,230,230]),np.array([28,40,66])).astype('uint8')
Image.fromarray(checker).save(TEX/'scroll_checker.png')
# Directional grid: different colored markers distinguish U and V and their sign.
a=np.zeros((n,n,3),dtype='uint8'); a[:]=[25,35,54]
a[:,x[0]%64<5]=[245,90,75]; a[y[:,0]%64<5,:]=[74,205,145]
a[32:49,17:29]=[250,218,75]; a[144:173,102:118]=[85,150,250]
Image.fromarray(a).save(TEX/'scroll_grid.png')
# Periodic integer-frequency waves, no discontinuity at repeat boundaries.
f=2*np.pi; wave=np.sin(f*(3*u+7*v)+1.7*np.sin(f*(2*u-v)))
wave2=np.sin(f*(7*u-4*v)+1.2*np.sin(f*(u+3*v)))
ridge=(.5+.5*np.sin(f*(2*u+11*v)+2*wave+wave2))**5
water=np.stack([12+35*ridge+5*wave2,38+60*ridge+8*wave,67+80*ridge+12*wave2],axis=-1)
Image.fromarray(np.clip(water,0,255).astype('uint8')).save(TEX/'scroll_water.png')
def cube(pos,scale,tex=None,repeat=(1,1),speed=(0,0),blend=1,color=(.3,.4,.6),**extra):
    p=dict(type='cube',ambient=list(color),diffuse=list(color),specular=[.35]*3,shininess=32)
    if tex: p.update(textureFile='textures/'+tex+'.png',textureU=repeat[0],textureV=repeat[1],scrollU=speed[0],scrollV=speed[1],blend=blend,**extra)
    return dict(translate=pos,scale=scale,primitives=[p])
def scene(name,groups,eye=(0,12,12),look=(0,-1,-1),lit=False):
    d=dict(name=name,globalData=dict(ambientCoeff=.65 if lit else 1,diffuseCoeff=.65 if lit else 0,specularCoeff=.6 if lit else 0),cameraData=dict(position=eye,look=look,up=[0,1,0],heightAngle=50),groups=([dict(lights=[dict(type='directional',color=[.85,.9,1],direction=[-.5,-1,-.6])])] if lit else [])+groups)
    (ROOT/(name+'.json')).write_text(json.dumps(d,indent=2)+'\n')
scene('01_static_checker',[cube([0,0,0],[8,.12,8],'scroll_checker',(2,2))])
scene('02_scroll_u',[cube([0,0,0],[8,.12,8],'scroll_grid',(2,2),(.25,0))])
scene('03_scroll_v',[cube([0,0,0],[8,.12,8],'scroll_grid',(2,2),(0,.25))])
scene('04_speed_direction',[cube([x,0,0],[3,.12,5],'scroll_grid',(1,2),(speed,0)) for x,speed in zip([-4,0,4],[-.25,.25,.5])],eye=(0,15,15))
scene('05_repeat_blend',[cube([x,0,0],[3,.12,5],'scroll_checker',rep,(.2,0),b) for x,rep,b in [(-4,(1,1),1),(0,(4,4),1),(4,(4,4),.35)]],eye=(0,15,15))
scene('06_missing_texture',[cube([0,0,0],[8,.12,8],'missing_file',(2,2),(.25,0))])
scene('07_water_layers',[cube([x,0,0],[7,.12,9],'scroll_water',(3,4),(.08,.025),layerMix=mix,scroll2U=-.035,scroll2V=.065) for x,mix in [(-4,0),(4,.5)]],eye=(0,18,18),lit=True)
r=random.Random(1230)
city=[cube([0,-.1,0],[32,.15,16],'scroll_water',(8,4),(.08,.025),layerMix=.5,scroll2U=-.035,scroll2V=.065),cube([0,-.15,-13],[32,.2,10],color=(.16,.18,.22))]
for i in range(16):
    for j in range(4):
        h=r.uniform(2,9); c=r.uniform(.15,.45)
        city.append(cube([-15+i*2,h/2,-9-j*2.4],[1.4,h,1.6],color=(c,c*1.1,c*1.3)))
scene('08_skyline_water',city,eye=(22,14,25),look=(-22,-9,-33),lit=True)
