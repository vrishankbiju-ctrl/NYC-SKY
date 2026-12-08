import json,copy,pathlib,random
P=pathlib.Path('scenefiles')
def load(f):return json.loads((P/f).read_text())
def save(d,f):
 p=P/f;p.parent.mkdir(exist_ok=True); d['name']=p.stem;p.write_text(json.dumps(d,indent=2))
base=load('particles/04_snow_no_wind.json'); base['particleSystem']={'rain':True,'rainRate':1800,'rainSpeed':14,'rainWind':0,'rainOrigin':[0,0,0],'rainExtent':[12,15,8],'rainGroundY':0,'rainLength':1.8,'rainWidth':.065,'seed':1230,'capacity':12000}
variants=[('13_rain_vertical',{}),('14_rain_wind',{'rainWind':5}),('15_rain_raised_ground',{'rainGroundY':4}),('16_rain_invalid_spawn',{'rainGroundY':16}),('17_rain_zero_rate',{'rainRate':0}),('18_rain_capacity',{'capacity':100,'rainRate':10000}),('19_rain_stress',{'capacity':20000,'rainRate':20000,'rainSpeed':10}),('20_rain_zero_capacity',{'capacity':0}),('21_rain_snow_fireworks',{'snow':True,'fireworks':True,'origin':[0,0,-3],'snowRate':200,'launchSpeed':8,'rocketLifetime':1,'burstCount':200})]
for name,opts in variants:
 d=copy.deepcopy(base);d['particleSystem'].update(opts)
 if name=='15_rain_raised_ground':d['groups'].append({'translate':[0,3.9,0],'scale':[24,.2,16],'primitives':[{'type':'cube','ambient':[.2,.25,.3],'diffuse':[.35,.4,.5]}]})
 save(d,'particles/'+name+'.json')
d=load('particles/09_occlusion.json'); d['particleSystem']=copy.deepcopy(base['particleSystem']);d['particleSystem'].update({'rainOrigin':[0,0,-4],'rainExtent':[8,15,2]});save(d,'particles/22_rain_occlusion.json')
# New isolated tests in existing feature directories.
d=load('instancing/04_mixed_primitives.json');d['groups']=[g for g in d['groups'] if 'lights' in g or any(p['type']=='sphere' for p in g.get('primitives',[]))];save(d,'instancing/06_spheres_only.json')
d=load('scrolling/04_speed_direction.json');g=d['groups']; objs=[x for x in g if 'primitives'in x];print('scroll groups',len(objs));
for obj,s in zip(objs,[0,1,-1]):obj['primitives'][0].update(scrollU=s,scrollV=0,textureU=1,textureV=1)
save(d,'scrolling/09_exact_period.json')
d=load('scrolling/07_water_layers.json');print('water',len(d['groups']));
for i,g in enumerate(x for x in d['groups'] if 'primitives' in x):g['primitives'][0].update(layerMix=float(i%2))
save(d,'scrolling/10_layer_endpoints.json')
d=load('normal_mapping/03_strength.json');
for i,g in enumerate(x for x in d['groups'] if 'primitives' in x):g['primitives'][0]['normalStrength']=[0,1,4][i%3]
save(d,'normal_mapping/11_strength_endpoints.json')
d=load('normal_mapping/02_relief.json');
for g in d['groups']:
 if 'primitives' in g:g['primitives'][0].update(normalMapFile='textures/normal_bricks.png',normalU=1,normalV=1,normalStrength=1)
# mirrored scale tests handedness; renderer culling may expose existing limitation
objs=[g for g in d['groups'] if 'primitives' in g];objs[-1]['scale'][0]*=-1
save(d,'normal_mapping/12_mirrored_transform.json')
# isolated manifest: existing combined scenes are deliberately excluded
for folder,excluded in [('instancing',[]),('scrolling',['08_skyline_water.json']),('particles',['10_skyline_particles.json']),('normal_mapping',['09_skyline_normal_water.json','10_mixed_maps.json'])]:
 for p in sorted((P/folder).glob('*.json')):
  if p.name in excluded:continue
  d=json.loads(p.read_text());
  def prims(o):
   if isinstance(o,dict):
    for k,v in o.items():
     if k=='primitives':yield from v
     else:yield from prims(v)
   elif isinstance(o,list):
    for v in o:yield from prims(v)
  ps=list(prims(d)); assert folder=='particles' or not d.get('particleSystem');
  assert folder=='scrolling' or all('textureFile' not in x for x in ps),(p,'color');assert folder=='normal_mapping' or all('normalMapFile' not in x for x in ps),(p,'normal')
  print(folder,p.name)
