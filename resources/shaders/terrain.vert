#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec3 instancePosition;
uniform mat4 vp;
uniform int kind;
out vec3 p,n;
void main(){p=position+(kind==1?instancePosition:vec3(0));n=normal;gl_Position=vp*vec4(p,1);}
