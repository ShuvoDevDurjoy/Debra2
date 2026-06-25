#version 330 core

// Interleaved StrokeVertex layout
layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aPrevPos;
layout (location = 2) in vec3 aNextPos;
layout (location = 3) in vec3 aColor;
layout (location = 4) in float aCapMarker;

out VS_OUT {
    vec3 position;
    vec3 prevPos;
    vec3 nextPos;
    vec3 color;
    float capMarker;
} vs_out;

flat out int vId;

void main()
{
    vs_out.position  = aPosition;
    vs_out.prevPos   = aPrevPos;
    vs_out.nextPos   = aNextPos;
    vs_out.color     = aColor;
    vs_out.capMarker = aCapMarker;
    vId = gl_VertexID;
}
