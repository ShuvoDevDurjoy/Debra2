#version 330 core

layout(triangles) in;
layout(triangle_strip, max_vertices = 4) out;

in vec3 v_current[3];
in vec3 v_prev[3];
in vec3 v_next[3];

uniform mat4  model;
uniform mat4  view;
uniform mat4  projection;
uniform float u_line_width;
uniform vec2  u_viewport_size;

flat out vec2 f_P0;
flat out vec2 f_C0;
flat out vec2 f_P1;

out vec2 v_fragPixelPos;

// ---- helpers ---------------------------------------------------------------

vec2 toScreenPixels(vec4 clipPos)
{
    vec3 ndc = clipPos.xyz / clipPos.w;
    return (ndc.xy * 0.5 + 0.5) * u_viewport_size;
}

vec2 toClipPixels(vec3 modelPos, mat4 mvp)
{
    return toScreenPixels(mvp * vec4(modelPos, 1.0));
}

vec2 safeDir(vec2 from, vec2 to, vec2 fallback)
{
    vec2 d = to - from;
    float len = length(d);
    if (len < 1e-5) return fallback;
    return d / len;
}

vec2 miterOffset(vec2 dirA, vec2 dirB, float halfWidth)
{
    vec2 normalA = vec2(-dirA.y, dirA.x);
    vec2 normalB = vec2(-dirB.y, dirB.x);
    vec2 miterDir = normalA + normalB;
    float miterLen = length(miterDir);
    if (miterLen < 1e-5) return normalA * halfWidth;
    miterDir /= miterLen;
    float cosHalfAngle = dot(miterDir, normalA);
    cosHalfAngle = max(cosHalfAngle, 0.35);
    return miterDir * (halfWidth / cosHalfAngle);
}

void quadraticBezierBounds(vec2 p0, vec2 c0, vec2 p1,
                            out vec2 bMin, out vec2 bMax)
{
    bMin = min(p0, p1);
    bMax = max(p0, p1);

    vec2 denom = p0 - 2.0 * c0 + p1;

    for (int axis = 0; axis < 2; ++axis)
    {
        if (abs(denom[axis]) < 1e-4) continue;
        float t = (p0[axis] - c0[axis]) / denom[axis];
        if (t <= 0.0 || t >= 1.0) continue;
        float s  = 1.0 - t;
        float pt = s*s*p0[axis] + 2.0*s*t*c0[axis] + t*t*p1[axis];
        bMin[axis] = min(bMin[axis], pt);
        bMax[axis] = max(bMax[axis], pt);
    }
}

void main()
{
    mat4 mvp = projection * view * model;

    vec2 P0 = toClipPixels(v_current[0], mvp);
    vec2 C0 = toClipPixels(v_current[1], mvp);
    vec2 P1 = toClipPixels(v_current[2], mvp);

    vec2 prevC0 = toClipPixels(v_prev[1], mvp);
    vec2 prevP1 = toClipPixels(v_prev[2], mvp);
    vec2 nextP0 = toClipPixels(v_next[0], mvp);
    vec2 nextC0 = toClipPixels(v_next[1], mvp);

    // Current segment tangents at t=0 and t=1.
    // Quadratic Bezier: tangent at t=0 is (C0-P0), at t=1 is (P1-C0).
    vec2 curStartTangent = safeDir(P0, C0, safeDir(P0, P1, vec2(1.0, 0.0)));
    vec2 curEndTangent   = safeDir(C0, P1, safeDir(P0, P1, vec2(1.0, 0.0)));

    // Previous segment tangent at t=1: normalize(prevP1 - prevC0).
    // When v_prev == v_current (no predecessor), prevC0==C0 and prevP1==P1,
    // so safeDir(prevC0, prevP1) = curEndTangent — wrong tangent for the
    // miter at P0.  Detect this and fall back to curStartTangent so the
    // miter degenerates to a flat perpendicular cap.
    bool hasPrev = (length(prevP1 - P0) < 1e-4);
    vec2 prevEndTangent = hasPrev
        ? safeDir(prevC0, prevP1, curStartTangent)
        : curStartTangent;

    // Next segment tangent at t=0: normalize(nextC0 - nextP0).
    // When v_next == v_current (no successor), nextP0==P0 and nextC0==C0,
    // so safeDir(nextP0, nextC0) = curStartTangent — wrong tangent for the
    // miter at P1.  Fall back to curEndTangent for a flat cap.
    bool hasNext = (length(nextP0 - P1) < 1e-4);
    vec2 nextStartTangent = hasNext
        ? safeDir(nextP0, nextC0, curEndTangent)
        : curEndTangent;

    float halfWidth = u_line_width * 0.5;

    vec2 miterP0 = miterOffset(prevEndTangent, curStartTangent, halfWidth);
    vec2 miterP1 = miterOffset(curEndTangent,  nextStartTangent, halfWidth);

    vec2 bMin, bMax;
    quadraticBezierBounds(P0, C0, P1, bMin, bMax);

    bMin -= vec2(halfWidth);
    bMax += vec2(halfWidth);

    bMin = min(bMin, min(P0 - miterP0, P0 + miterP0));
    bMin = min(bMin, min(P1 - miterP1, P1 + miterP1));
    bMax = max(bMax, max(P0 - miterP0, P0 + miterP0));
    bMax = max(bMax, max(P1 - miterP1, P1 + miterP1));

    vec2 corners[4];
    corners[0] = vec2(bMin.x, bMin.y);
    corners[1] = vec2(bMax.x, bMin.y);
    corners[2] = vec2(bMin.x, bMax.y);
    corners[3] = vec2(bMax.x, bMax.y);

    for (int i = 0; i < 4; ++i)
    {
        f_P0 = P0;
        f_C0 = C0;
        f_P1 = P1;

        v_fragPixelPos = corners[i];

        vec2 ndc = (corners[i] / u_viewport_size) * 2.0 - 1.0;
        gl_Position = vec4(ndc, 0.0, 1.0);
        EmitVertex();
    }
    EndPrimitive();
}