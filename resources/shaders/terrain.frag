#version 330 core
in vec3 p,n;
out vec4 fragColor;
uniform int kind;
uniform bool hasMask,hasCover,hasPavement,hasPavementNormal;
uniform sampler2D mask,cover,pavementAlbedo,pavementNormal;
uniform float snow,pavementTileSize;
void main(){
    vec2 uv=(p.xz+vec2(8000))/vec2(26000,16000);
    vec3 N=normalize(n);
    vec3 L=normalize(vec3(-.35,.8,.5));
    vec3 col;
    if(kind==0 || kind==3){
        if(kind==0 && hasMask && textureLod(mask,uv,0.0).r>=.5)discard;
        // Ignore the road channel completely; retain park coverage.
        float park=hasCover?clamp(texture(cover,uv).g,0.0,1.0):0.0;
        vec2 tileUV=p.xz/max(pavementTileSize,.01);
        vec3 pavement=hasPavement?texture(pavementAlbedo,tileUV).rgb:vec3(.145,.15,.155);
        // Low frequency variation breaks up visible texture repetition.
        pavement*=1.0+.06*sin(p.x*.031)*sin(p.z*.027);
        vec3 grass=vec3(.055,.095,.047)*(1.0+.10*sin(p.x*.21)*sin(p.z*.17));
        col=mix(pavement,grass,park);
        float accumulation=clamp(snow,0.0,1.0)*.75;
        if(hasPavementNormal && kind==0){
            // The texture axes are world X and Z, projected onto the terrain.
            vec3 axis=vec3(1,0,0);
            if(abs(dot(axis,N))>.99)axis=vec3(0,0,1);
            vec3 T=normalize(axis-N*dot(axis,N));
            vec3 B=normalize(cross(T,N));
            vec3 detail=texture(pavementNormal,tileUV).xyz*2.0-1.0;
            detail=normalize(mat3(T,B,N)*detail);
            N=normalize(mix(N,detail,.55*(1.0-park)*(1.0-accumulation)));
        }
        col=mix(col,vec3(.65,.72,.8),accumulation);
    }else{
        col=mix(vec3(.025,.105,.045),vec3(.48,.58,.65),snow*max(N.y,0.0));
    }
    float lighting=.32+.52*max(dot(N,L),0.0);
    fragColor=vec4(col*lighting,1);
}
