#version 330 core

in vec2 vUV;
uniform bool useTexture;
uniform bool useWaterMask;
uniform bool useReflection;
uniform sampler2D reflectionTexture;
uniform vec2 reflectionViewport;
uniform sampler2D waterMask;
uniform sampler2D colorTexture;
uniform vec2 textureRepeat;
uniform vec2 textureOffset;
uniform float textureBlend;
uniform vec2 textureOffset2;
uniform float textureLayerMix;
in vec3 vWorldPos;
in vec3 vWorldNormal;
out vec4 fragColor;
in vec3 vWorldTangent;
in vec3 vWorldBitangent;
uniform bool useNormalMap;
uniform sampler2D normalTexture;
uniform vec2 normalRepeat, normalOffset, normalOffset2;
uniform float normalLayerMix, normalStrength;

uniform float globalKa;
uniform float globalKd;
uniform float globalKs;

flat in vec3 vAmbient;
flat in vec3 vDiffuse;
flat in vec3 vSpecular;
flat in float vShininess;
uniform vec3 cameraPosition;

// Exactly eight total lights, regardless of the mix of types.
const int MAX_LIGHTS = 8;
const int LIGHT_POINT = 0;
const int LIGHT_DIRECTIONAL = 1;
const int LIGHT_SPOT = 2;

uniform int numLights;
uniform int lightTypes[MAX_LIGHTS];
uniform vec3 lightColors[MAX_LIGHTS];
uniform vec3 lightPositions[MAX_LIGHTS];
uniform vec3 lightDirections[MAX_LIGHTS];
uniform vec3 lightAttenuations[MAX_LIGHTS]; // c0, c1, c2
uniform float lightAngles[MAX_LIGHTS];      // outer cone angle, in radians
uniform float lightPenumbrae[MAX_LIGHTS];   // outer - inner angle, radians

float distanceAttenuation(int i, float d) {
    vec3 c = lightAttenuations[i];
    float denominator = c.x + c.y * d + c.z * d * d;
    // The project uses min(1, 1/(c0 + c1*d + c2*d*d)).
    // A zero denominator is treated as no falloff (factor 1).
    return min(1.0, 1.0 / max(denominator, 1e-6));
}

float spotlightFactor(int i, vec3 lightToFragment) {
    // The spotlight's direction is the direction light rays travel,
    // whereas lightToFragment points from the light to this surface.
    vec3 axis = normalize(lightDirections[i]);
    float cosine = clamp(dot(axis, lightToFragment), -1.0, 1.0);
    float theta = acos(cosine);

    float outer = max(lightAngles[i], 0.0);
    float inner = max(outer - max(lightPenumbrae[i], 0.0), 0.0);

    if (theta >= outer) return 0.0;
    if (theta <= inner) return 1.0;
    if (outer <= inner) return 0.0; // zero-width penumbra

    // Cubic smoothstep: full strength at the inner cone, zero at the outer.
    float t = (theta - inner) / (outer - inner);
    return 1.0 - (3.0 * t * t - 2.0 * t * t * t);
}

vec3 mappedNormal(vec3 N) {
    // Orthogonalize the transformed tangent; retain the UV frame handedness.
    vec3 T = normalize(vWorldTangent - N * dot(N, vWorldTangent));
    vec3 B = normalize(cross(N, T));
    if (dot(B, vWorldBitangent) < 0.0) B = -B;
    vec3 sampled = texture(normalTexture, vUV * normalRepeat + normalOffset).rgb * 2.0 - 1.0;
    if (normalLayerMix > 0.0) {
        vec3 second = texture(normalTexture, vUV * normalRepeat * 1.75 + normalOffset2).rgb * 2.0 - 1.0;
        sampled = mix(sampled, second, normalLayerMix);
    }
    // 8-bit neutral normal (128,128,255) is nearly, but not exactly, (0,0,1).
    if (normalStrength <= 0.0) return N;
    sampled.xy *= normalStrength;
    sampled.z = max(sampled.z, 0.001);
    return normalize(mat3(T, B, N) * normalize(sampled));
}

void main() {
    if (useWaterMask) {
        vec2 maskUV=vec2((vWorldPos.x+8000.0)/26000.0,(8000.0-vWorldPos.z)/16000.0);
        if (vWorldNormal.y<0.5 || any(lessThan(maskUV,vec2(0))) || any(greaterThan(maskUV,vec2(1)))) discard;
        if (textureLod(waterMask,maskUV,0.0).r<.5) discard;
    }
    vec3 N = normalize(vWorldNormal);
    if (useNormalMap) N = mappedNormal(N);
    vec3 V = normalize(cameraPosition - vWorldPos);

    // Ambient term is independent of individual lights.
    vec3 ambient = vAmbient;
    vec3 diffuseColor = vDiffuse;
    if (useTexture) {
        vec3 tex = texture(colorTexture, vUV * textureRepeat + textureOffset).rgb;
        if (textureLayerMix > 0.0) {
            vec3 second = texture(colorTexture, vUV * textureRepeat * 1.75 + textureOffset2).rgb;
            tex = mix(tex, second, textureLayerMix);
        }
        ambient = mix(ambient, tex, textureBlend);
        diffuseColor = mix(diffuseColor, tex, textureBlend);
    }
    vec3 color = globalKa * ambient;

    for (int i = 0; i < numLights; ++i) {
        vec3 L; // unit vector from fragment TOWARD light
        float attenuation = 1.0;
        int type = lightTypes[i];

        if (type == LIGHT_DIRECTIONAL) {
            // JSON direction indicates travel, so reverse for surface->light.
            L = normalize(-lightDirections[i]);
        } else if (type == LIGHT_POINT || type == LIGHT_SPOT) {
            vec3 toLight = lightPositions[i] - vWorldPos;
            float d = length(toLight);
            if (d <= 1e-6) continue;
            L = toLight / d;
            attenuation = distanceAttenuation(i, d);

            if (type == LIGHT_SPOT) {
                // -L is the vector from the light TOWARD the surface.
                attenuation *= spotlightFactor(i, -L);
            }
        } else {
            continue;
        }

        if (attenuation <= 0.0) continue;
        float nDotL = max(dot(N, L), 0.0);
        if (nDotL <= 0.0) continue;

        vec3 diffuse = globalKd * diffuseColor * nDotL;

        // Manual reflection direction (no glm::reflect helper).
        vec3 R = normalize(2.0 * dot(N, L) * N - L);
        float rDotV = max(dot(R, V), 0.0);
        float specAmount = 0.0;
        if (rDotV > 0.0) {
            // Avoid pow(0,0), which is undefined in GLSL.
            specAmount = vShininess <= 0.0
                       ? 1.0 : pow(rDotV, vShininess);
        }
        vec3 specular = globalKs * vSpecular * specAmount;

        // Both diffuse and specular receive the same light color and falloff.
        color += attenuation * lightColors[i] * (diffuse + specular);
    }

    if(useWaterMask && useReflection){vec2 uv=gl_FragCoord.xy/reflectionViewport; uv+=N.xz*.012; float fresnel=.12+.73*pow(1-clamp(dot(N,V),0,1),5); color=mix(color,texture(reflectionTexture,clamp(uv,vec2(.001),vec2(.999))).rgb,fresnel);}
    fragColor = vec4(color, 1.0);
}
