#version 330 core
uniform mat4 view, projection;
uniform vec3 cameraPos;
uniform float elapsed, intensity;
uniform int layer, rainMode;
uniform sampler2D terrainHeight;
uniform bool hasTerrain;
uniform float rainSpeed, rainWidth, rainLength, rainWind;
out vec2 uv;
out vec4 tint;
flat out int isRain;
float hash(uint x) { x ^= x >> 16u; x *= 0x7feb352du; x ^= x >> 15u; x *= 0x846ca68bu; x ^= x >> 16u; return float(x & 0xffffffu)/16777216.0; }
void main(){
    vec2 corners[6]=vec2[6](vec2(-.5,-.5),vec2(.5,-.5),vec2(.5,.5),vec2(-.5,-.5),vec2(.5,.5),vec2(-.5,.5));
    int perCell=layer==0?64:16;
    int cell=gl_InstanceID/perCell, slot=gl_InstanceID%perCell;
    float spacing=layer==0?40.0:256.0;
    ivec2 tile=layer==0?ivec2(floor(cameraPos.xz/spacing))+ivec2(cell%9-4,cell/9-4):ivec2(cell%96-25,cell/96-16);
    uint seed=uint(tile.x)*73856093u ^ uint(tile.y)*19349663u ^ uint(slot)*83492791u ^ uint(layer+1)*9277u ^ uint(rainMode)*15485863u;
    float r=hash(seed+1u), s=hash(seed+2u), phase=hash(seed+3u);
    vec2 xz=(vec2(tile)+vec2(r,s))*spacing;
    float height=layer==0?360.0:850.0;
    float base=layer==0?max(0.0,floor(cameraPos.y/180.0)*180.0-180.0):0.0;
    float speed=rainMode==1?rainSpeed*mix(.85,1.15,hash(seed+4u)):2.0+hash(seed+4u)*2.0;
    float y=base+mod(phase*height-elapsed*speed,height);
    if(rainMode==1) xz.x+=rainWind*(height-(y-base))/speed;
    else xz+=vec2(sin(elapsed*.6+phase*6.28),cos(elapsed*.5+phase*6.28))*2.0;
    if(hasTerrain){vec2 t=(xz+vec2(8000))/vec2(26000,16000);if(all(greaterThanEqual(t,vec2(0)))&&all(lessThanEqual(t,vec2(1)))){vec2 tc=(t*vec2(520,320)+.5)/vec2(521,321);y+=texture(terrainHeight,tc).r;}}
    vec3 p=vec3(xz.x,y,xz.y); float d=length(p-cameraPos);
    float fade=layer==0?1.0-smoothstep(110.0,180.0,d):smoothstep(120.0,240.0,d)*(1.0-smoothstep(5000.0,8500.0,d));
    vec4 eye=view*vec4(p,1.0); vec4 clip=projection*eye;
    uv=corners[gl_VertexID]*2.0; isRain=rainMode;
    tint=rainMode==1?vec4(.65,.78,.95,.48*fade):vec4(.85,.92,1.0,.55*fade);
    if(hash(seed+5u)>=intensity || fade<.005 || clip.w<=0.0 || abs(clip.x)>clip.w*1.1 || abs(clip.y)>clip.w*1.1){ gl_Position=vec4(2,2,2,1); return; }
    float size=layer==0?mix(.08,.22,hash(seed+6u)):clamp(d*.0016,.25,6.0);
    if(rainMode==1){
        vec2 velocity=(view*vec4(rainWind,-speed,0.0,0.0)).xy;
        vec2 along=length(velocity)>1e-5?normalize(velocity):vec2(0,-1);
        vec2 across=vec2(-along.y,along.x);
        float width=layer==0?rainWidth:clamp(d*.00035,rainWidth,1.8);
        float streak=layer==0?rainLength:clamp(d*.003,rainLength,18.0);
        eye.xy+=across*corners[gl_VertexID].x*width+along*corners[gl_VertexID].y*streak;
    } else eye.xy+=corners[gl_VertexID]*size;
    gl_Position=projection*eye;
}
