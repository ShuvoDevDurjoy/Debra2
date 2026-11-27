#version 330 core

layout (location = 0) in vec3 curveStart;
layout (location = 1) in vec3 curveHandle;
layout (location = 2) in vec3 curveEnd;
layout (location = 3) in vec3 subpathBase;

out VS_OUT {
    vec3 start;
    vec3 handle;
    vec3 end;
    vec3 base;
} vs_out;

void main() {
    vs_out.start = curveStart;
    vs_out.handle = curveHandle;
    vs_out.end = curveEnd;
    vs_out.base = subpathBase;
    gl_Position = vec4(curveStart, 1.0);
}
