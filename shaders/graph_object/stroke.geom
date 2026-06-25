#version 330 core

layout (lines_adjacency) in;
layout (triangle_strip, max_vertices = 4) out;

uniform mat4  model;
uniform mat4  view;
uniform mat4  projection;
uniform float u_line_width;
uniform float uProgress;
uniform int   vertexCount;
uniform int   u_layer;
uniform float uMiterLimit;

out vec2  fragPos;
out vec2  bezierP0;
out vec2  bezierC1;
out vec2  bezierC2;
out vec2  bezierP1;
out vec3  fragColor;
out float fragProgress;
out float uProgressOut;
out float strokeWidth;

out vec2  miterCut0;
out vec2  miterCut1;
out float isCap0;
out float isCap1;

in VS_OUT {
    vec3 position;
    vec3 prevPos;
    vec3 nextPos;
    vec3 color;
    float capMarker;
} gs_in[];

flat in int vId[];

vec2 safeDir(vec2 value, vec2 fallback)
{
    float len = length(value);
    if (len > 1e-6)
        return value / len;
    return fallback;
}

vec2 cubicStartTangent(vec2 p0, vec2 c1, vec2 c2, vec2 p1, vec2 fallback)
{
    vec2 tangent = c1 - p0;
    if (length(tangent) > 1e-6)
        return normalize(tangent);

    tangent = c2 - p0;
    if (length(tangent) > 1e-6)
        return normalize(tangent);

    return safeDir(p1 - p0, fallback);
}

vec2 cubicEndTangent(vec2 p0, vec2 c1, vec2 c2, vec2 p1, vec2 fallback)
{
    vec2 tangent = p1 - c2;
    if (length(tangent) > 1e-6)
        return normalize(tangent);

    tangent = p1 - c1;
    if (length(tangent) > 1e-6)
        return normalize(tangent);

    return safeDir(p1 - p0, fallback);
}

void main()
{
    vec3 P0 = gs_in[0].position;
    vec3 C1 = gs_in[1].position;
    vec3 C2 = gs_in[2].position;
    vec3 P1 = gs_in[3].position;

    vec3 prevP0 = gs_in[0].prevPos;
    vec3 prevC1 = gs_in[1].prevPos;
    vec3 prevC2 = gs_in[2].prevPos;
    vec3 prevP1 = gs_in[3].prevPos;

    vec3 nextP0 = gs_in[0].nextPos;
    vec3 nextC1 = gs_in[1].nextPos;
    vec3 nextC2 = gs_in[2].nextPos;
    vec3 nextP1 = gs_in[3].nextPos;

    vec2 dirVec = P1.xy - P0.xy;
    if (length(dirVec) < 1e-6)
        dirVec = C2.xy - C1.xy;
    if (length(dirVec) < 1e-6)
        dirVec = C1.xy - P0.xy;

    vec2 dirX = safeDir(dirVec, vec2(1.0, 0.0));
    vec2 dirY = vec2(-dirX.y, dirX.x);

    float u0 = dot(P0.xy, dirX), v0 = dot(P0.xy, dirY);
    float u1 = dot(C1.xy, dirX), v1 = dot(C1.xy, dirY);
    float u2 = dot(C2.xy, dirX), v2 = dot(C2.xy, dirY);
    float u3 = dot(P1.xy, dirX), v3 = dot(P1.xy, dirY);

    float minU = min(min(u0, u1), min(u2, u3));
    float maxU = max(max(u0, u1), max(u2, u3));
    float minV = min(min(v0, v1), min(v2, v3));
    float maxV = max(max(v0, v1), max(v2, v3));

    bool connectedStart = length(prevP1.xy - P0.xy) < 0.001;
    bool connectedEnd   = length(nextP0.xy - P1.xy) < 0.001;

    isCap0 = (gs_in[0].capMarker > 0.5 || !connectedStart) ? 1.0 : 0.0;
    isCap1 = (gs_in[3].capMarker > 0.5 || !connectedEnd)   ? 1.0 : 0.0;

    vec2 T_in0  = cubicEndTangent(prevP0.xy, prevC1.xy, prevC2.xy, prevP1.xy, dirX);
    vec2 T_out0 = cubicStartTangent(P0.xy, C1.xy, C2.xy, P1.xy, dirX);
    vec2 T_in1  = cubicEndTangent(P0.xy, C1.xy, C2.xy, P1.xy, dirX);
    vec2 T_out1 = cubicStartTangent(nextP0.xy, nextC1.xy, nextC2.xy, nextP1.xy, dirX);

    miterCut0 = T_in0 + T_out0;
    if (length(miterCut0) < 1e-4)
        miterCut0 = T_out0;

    miterCut1 = T_in1 + T_out1;
    if (length(miterCut1) < 1e-4)
        miterCut1 = T_in1;

    float cosTheta0 = dot(T_in0, T_out0);
    float cosHalf0  = sqrt(max(0.0, (1.0 + cosTheta0) * 0.5));
    float mLen0     = (isCap0 > 0.5) ? 1.0 : min(1.0 / max(cosHalf0, 0.01), 100.0);

    float cosTheta1 = dot(T_in1, T_out1);
    float cosHalf1  = sqrt(max(0.0, (1.0 + cosTheta1) * 0.5));
    float mLen1     = (isCap1 > 0.5) ? 1.0 : min(1.0 / max(cosHalf1, 0.01), 100.0);

    float objHalfW = u_line_width * 0.05;
    strokeWidth = objHalfW;

    float maxExp = min(max(mLen0, mLen1), uMiterLimit);
    float R = objHalfW * maxExp + objHalfW * 2.0;

    minU -= R; maxU += R;
    minV -= R; maxV += R;

    vec2 c0 = dirX * minU + dirY * minV;
    vec2 c1 = dirX * maxU + dirY * minV;
    vec2 c2 = dirX * minU + dirY * maxV;
    vec2 c3 = dirX * maxU + dirY * maxV;

    mat4 pvm = projection * view * model;
    float zBias = float(u_layer) * 0.001 + 0.0001;
    float depthZ = P0.z;

    bezierP0 = P0.xy;
    bezierC1 = C1.xy;
    bezierC2 = C2.xy;
    bezierP1 = P1.xy;
    uProgressOut = uProgress;

    int segIdx   = vId[0] / 4;
    int segCount = max(1, vertexCount / 4);
    float pStart = float(segIdx)     / float(segCount);
    float pEnd   = float(segIdx + 1) / float(segCount);
    float lenSafe = max(length(P1.xy - P0.xy), 1e-6);
    float progLeft  = pStart + clamp((minU - u0) / lenSafe, 0.0, 1.0) * (pEnd - pStart);
    float progRight = pStart + clamp((maxU - u0) / lenSafe, 0.0, 1.0) * (pEnd - pStart);

    fragPos      = c2;
    fragProgress = progLeft;
    fragColor    = gs_in[0].color;
    gl_Position  = pvm * vec4(c2, depthZ, 1.0);
    gl_Position.z -= zBias * gl_Position.w;
    EmitVertex();

    fragPos      = c0;
    fragProgress = progLeft;
    fragColor    = gs_in[0].color;
    gl_Position  = pvm * vec4(c0, depthZ, 1.0);
    gl_Position.z -= zBias * gl_Position.w;
    EmitVertex();

    fragPos      = c3;
    fragProgress = progRight;
    fragColor    = gs_in[3].color;
    gl_Position  = pvm * vec4(c3, depthZ, 1.0);
    gl_Position.z -= zBias * gl_Position.w;
    EmitVertex();

    fragPos      = c1;
    fragProgress = progRight;
    fragColor    = gs_in[3].color;
    gl_Position  = pvm * vec4(c1, depthZ, 1.0);
    gl_Position.z -= zBias * gl_Position.w;
    EmitVertex();

    EndPrimitive();
}
