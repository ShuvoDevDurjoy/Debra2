#version 330 core

layout (triangles) in;
layout (triangle_strip, max_vertices = 4) out;

uniform float uProgress;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 model;
uniform float u_line_width;
uniform vec2 uViewportSize;
uniform int vertexCount;
uniform int u_layer;
uniform float uMiterLimit = 2.0;

out vec2 perpControl;
out vec2 prepStart;
out vec2 prevEnd;
out vec2 pCurrent;
out float pProgress;
out float progress;
out float stroke_width;
out vec3 outColor;

out vec2 miterCut0;
out vec2 miterCut1;
out vec2 bevelDir0;
out vec2 bevelDir1;
out float isCap0;
out float isCap1;

in VS_OUT{
    vec3 cp;
    vec3 pP;
    vec3 nP;
    vec3 color;
    vec2 tileCoord;
    float capMarker;
} gs_in[];

flat in int vId[];

void main()
{
    // Points for current segment: P0 (Anchor), Pc (Control), P1 (Anchor)
    vec3 P0 = gs_in[0].cp;
    vec3 Pc = gs_in[1].cp;
    vec3 P1 = gs_in[2].cp;

    // We form an oriented bounding box based on the direction from P0 to P1
    vec2 dirVec = P1.xy - P0.xy;
    float len = length(dirVec);
    vec2 dirX;
    vec2 dirY;
    if (len < 1e-6) {
        dirX = vec2(1.0, 0.0);
        dirY = vec2(0.0, 1.0);
    } else {
        dirX = dirVec / len;
        dirY = vec2(-dirX.y, dirX.x);
    }

    // Determine the U,V extents of the anchor and control points
    float u0 = dot(P0.xy, dirX);
    float v0 = dot(P0.xy, dirY);

    float uc = dot(Pc.xy, dirX);
    float vc = dot(Pc.xy, dirY);

    float u1 = dot(P1.xy, dirX);
    float v1 = dot(P1.xy, dirY);

    float minU = min(u0, min(uc, u1));
    float maxU = max(u0, max(uc, u1));
    float minV = min(v0, min(vc, v1));
    float maxV = max(v0, max(vc, v1));

    // Neighbor points for joins
    vec3 P0_prev = gs_in[0].pP;
    vec3 Pc_prev = gs_in[1].pP;
    vec3 P1_prev = gs_in[2].pP;
    vec3 P0_next = gs_in[0].nP;
    vec3 Pc_next = gs_in[1].nP;
    vec3 P1_next = gs_in[2].nP;

    bool connectedStart = length(P1_prev.xy - P0.xy) < 0.001;
    bool connectedEnd = length(P0_next.xy - P1.xy) < 0.001;

    // Use C++ cap markers plus direct segment connectivity checks.
    isCap0 = (gs_in[0].capMarker > 0.5 || !connectedStart) ? 1.0 : 0.0;
    isCap1 = (gs_in[2].capMarker > 0.5 || !connectedEnd) ? 1.0 : 0.0;

    // Calculate tangent vectors for bisector computation
    vec2 T_in0;
    float len_in0 = length(P0.xy - Pc_prev.xy);
    if(len_in0 < 1e-4) T_in0 = dirX; // dummy
    else T_in0 = (P0.xy - Pc_prev.xy) / len_in0;

    vec2 T_out0;
    float len_out0 = length(Pc.xy - P0.xy);
    if(len_out0 < 1e-4) T_out0 = dirX; // dummy
    else T_out0 = (Pc.xy - P0.xy) / len_out0;

    vec2 T_in1;
    float len_in1 = length(P1.xy - Pc.xy);
    if(len_in1 < 1e-4) T_in1 = dirX; // dummy
    else T_in1 = (P1.xy - Pc.xy) / len_in1;

    vec2 T_out1;
    float len_out1 = length(Pc_next.xy - P1.xy);
    if(len_out1 < 1e-4) T_out1 = dirX; // dummy
    else T_out1 = (Pc_next.xy - P1.xy) / len_out1;

    miterCut0 = T_in0 + T_out0;
    if (length(miterCut0) < 1e-4) miterCut0 = T_out0; // Parallel opposite lines

    miterCut1 = T_in1 + T_out1;
    if (length(miterCut1) < 1e-4) miterCut1 = T_in1;

    bevelDir0 = T_in0 - T_out0;
    if (length(bevelDir0) < 1e-4) bevelDir0 = vec2(0.0);
    else bevelDir0 = normalize(bevelDir0);

    bevelDir1 = T_in1 - T_out1;
    if (length(bevelDir1) < 1e-4) bevelDir1 = vec2(0.0);
    else bevelDir1 = normalize(bevelDir1);

    float cosTheta0 = dot(T_in0, T_out0);
    // Correct miter length: objHalfW / sin(inner_angle/2) = objHalfW / cos(theta/2)
    float cosHalf0 = sqrt(max(0.0, (1.0 + cosTheta0) / 2.0));
    float mLength0 = (isCap0 > 0.5) ? 1.0 : min(1.0 / max(cosHalf0, 0.01), 100.0); // Safety clamp to avoid infinite OBB

    float cosTheta1 = dot(T_in1, T_out1);
    float cosHalf1 = sqrt(max(0.0, (1.0 + cosTheta1) / 2.0));
    float mLength1 = (isCap1 > 0.5) ? 1.0 : min(1.0 / max(cosHalf1, 0.01), 100.0);

    float objHalfW = u_line_width * 0.05;
    stroke_width = objHalfW;

    // Expand bounding box by ample margin covering dynamic miter distance
    float maxExpansion = min(max(mLength0, mLength1), uMiterLimit);
    float R = objHalfW * maxExpansion + objHalfW * 2.0;

    minU -= R;
    maxU += R;
    minV -= R;
    maxV += R;

    // Create 4 corners of the Quad in XY plane
    vec2 c0 = dirX * minU + dirY * minV; // Bottom-Left
    vec2 c1 = dirX * maxU + dirY * minV; // Bottom-Right
    vec2 c2 = dirX * minU + dirY * maxV; // Top-Left
    vec2 c3 = dirX * maxU + dirY * maxV; // Top-Right

    mat4 pvm = projection * view * model;
    float zBias = float(u_layer) * 0.001 + 0.0001;

    // Assign uniform segment variables
    prepStart = P0.xy;
    perpControl = Pc.xy;
    prevEnd = P1.xy;
    progress = uProgress;

    // Emulate progress along segment by interpolating along the u axis (dirX)
    int segmentIndex = vId[0] / 3;
    int segmentCount = max(1, vertexCount / 3);
    float startProg = float(segmentIndex) / float(segmentCount);
    float endProg = float(segmentIndex + 1) / float(segmentCount);

    // If len == 0, safe division handles it, but let's be explicitly safe:
    float lenSafe = max(len, 1e-6);
    float pProgC02 = startProg + clamp((minU - u0) / lenSafe, 0.0, 1.0) * (endProg - startProg);
    float pProgC13 = startProg + clamp((maxU - u0) / lenSafe, 0.0, 1.0) * (endProg - startProg);

    float depthZ = P0.z;

    // Vertex 0 : Top-Left
    pCurrent = c2;
    pProgress = pProgC02;
    outColor = gs_in[0].color; // base color on Left
    gl_Position = pvm * vec4(c2, depthZ, 1.0);
    gl_Position.z -= zBias * gl_Position.w;
    EmitVertex();

    // Vertex 1 : Bottom-Left
    pCurrent = c0;
    pProgress = pProgC02;
    outColor = gs_in[0].color;
    gl_Position = pvm * vec4(c0, depthZ, 1.0);
    gl_Position.z -= zBias * gl_Position.w;
    EmitVertex();

    // Vertex 2 : Top-Right
    pCurrent = c3;
    pProgress = pProgC13;
    outColor = gs_in[2].color; // base color on Right
    gl_Position = pvm * vec4(c3, depthZ, 1.0);
    gl_Position.z -= zBias * gl_Position.w;
    EmitVertex();

    // Vertex 3 : Bottom-Right
    pCurrent = c1;
    pProgress = pProgC13;
    outColor = gs_in[2].color;
    gl_Position = pvm * vec4(c1, depthZ, 1.0);
    gl_Position.z -= zBias * gl_Position.w;
    EmitVertex();

    EndPrimitive();
}
