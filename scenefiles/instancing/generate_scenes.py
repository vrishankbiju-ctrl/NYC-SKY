"""Reproduce the concrete JSON test scenes (standard library only)."""
import json, random
from pathlib import Path
OUT = Path(__file__).parent

def shape(pos, scale=(1,1,1), color=(.4,.6,.9), kind='cube', rotation=None, shine=24, spec=(.5,.5,.5), ambient=None):
    group = dict(translate=pos, scale=scale, primitives=[dict(type=kind, ambient=ambient if ambient is not None else [c*.4 for c in color], diffuse=color, specular=spec, shininess=shine)])
    if rotation: group['rotate'] = rotation
    return group

def write(name, objects, camera=(0,4,12), look=(0,-.25,-1), ambient_only=False):
    lights = [] if ambient_only else [dict(lights=[dict(type='directional',color=[1,1,1],direction=[-1,-2,-1])])]
    data = dict(name=name, globalData=dict(ambientCoeff=1 if ambient_only else .5,diffuseCoeff=0 if ambient_only else .8,specularCoeff=0 if ambient_only else .7), cameraData=dict(position=camera,look=look,up=[0,1,0],heightAngle=55), groups=lights+objects)
    (OUT/(name+'.json')).write_text(json.dumps(data, separators=(',',':'))+'\n')

write('00_empty',[])
write('01_single_cube',[shape((0,0,0))])
write('02_materials',[shape((i*2-3,0,0),color=c,ambient=c,spec=(0,0,0)) for i,c in enumerate([(1,0,0),(0,1,0),(0,0,1),(1,1,0)])],ambient_only=True)
write('03_transforms',[shape((-3,0,0),(1,3,.7),rotation=(0,0,1,30)),shape((0,0,0),(2,.6,1),rotation=(0,1,0,45)),dict(translate=[3,0,0],rotate=[0,1,0,35],scale=[1,2,.7],groups=[shape((0,.5,0),rotation=(0,0,1,35))])])
write('04_mixed_primitives',[shape((i*2-3,y,0),kind=k,color=c,shine=8 if y==0 else 90,spec=(.9,.9,.9)) for i,k in enumerate(['cube','cone','cylinder','sphere']) for y,c in [(0,(.7,.3,.2)),(2,(.2,.7,.8))]],camera=(0,3,12),look=(0,-.15,-1))
write('05_occlusion',[shape((0,0,1),(2,2,1),color=(.9,.2,.2)),shape((0,0,-1),(3,3,1),color=(.2,.8,.3))],camera=(0,0,10),look=(0,0,-1))
for n in [100,1000,5000,10000]:
    rng=random.Random(1230)
    cols=100 if n>=5000 else (40 if n>=1000 else 10)
    rows=(n+cols-1)//cols
    objs=[]
    for i in range(n):
        x=(i%cols-(cols-1)/2)*.45; z=(i//cols-(rows-1)/2)*.45
        h=rng.uniform(.25,2.5); c=tuple(rng.uniform(.25,.85) for _ in range(3))
        objs.append(shape((round(x,3),round(h/2,3),round(z,3)),(.32,round(h,3),.32),tuple(round(v,3) for v in c)))
    write(f'city_{n}',objs,camera=(0,48,38),look=(0,-48,-38))
