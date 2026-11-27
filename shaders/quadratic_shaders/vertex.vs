#version 330 core

layout (location = 0) in vec3 prevPos;
layout (location = 1) in vec3 currPos;
layout (location = 2) in vec3 nextPos;
layout (location = 3) in vec3 strokeColor;

out VS_OUT {
    vec3 pP;
    vec3 cP;
    vec3 nP;
    vec3 color;
    int vid;
} vs_out;

void main()
{
    vs_out.pP = prevPos;
    vs_out.cP = currPos;
    vs_out.nP = nextPos;
    vs_out.color = strokeColor;
    vs_out.vid = gl_VertexID;

    gl_Position = vec4(currPos, 1.0);
}
