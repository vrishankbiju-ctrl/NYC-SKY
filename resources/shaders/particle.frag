#version 330 core
in vec2 uv;
in vec4 tint;
flat in int isRain;
out vec4 fragColor;
void main() {
    if (isRain == 1) {
        // Preserve a long visible core, with a short tapered tail and soft sides.
        float crossSection = 1.0 - smoothstep(0.55, 1.0, abs(uv.x));
        float trail = smoothstep(-1.0, -0.65, uv.y);
        float falloff = crossSection * trail;
        fragColor=vec4(tint.rgb,tint.a*falloff);
        return;
    }
    float r=length(uv);
    if(r>=1.0) discard;
    float falloff=1.0-smoothstep(0.15,1.0,r);
    fragColor=vec4(tint.rgb,tint.a*falloff);
}
