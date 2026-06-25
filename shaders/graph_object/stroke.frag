#version 330 core

out vec4 FragColor;

// ── Uniforms ──
uniform float u_stroke_opacity;
uniform float uMiterLimit;

// ── Interpolated from geometry shader ──
in vec2  fragPos;
in vec2  bezierP0;
in vec2  bezierC1;
in vec2  bezierC2;
in vec2  bezierP1;
in vec3  fragColor;
in float fragProgress;
in float uProgressOut;
in float strokeWidth;

in vec2  miterCut0;
in vec2  miterCut1;
in float isCap0;
in float isCap1;

// ── Signed distance to a line segment ──
float sdSegment(vec2 p, vec2 a, vec2 b)
{
    vec2 pa = p - a, ba = b - a;
    float h = clamp(dot(pa, ba) / dot(ba, ba), 0.0, 1.0);
    return length(pa - ba * h);
}

// ── Exact signed distance to quadratic Bezier (Iq's formula) ──
float sdQuadraticBezier(vec2 pos, vec2 A, vec2 B, vec2 C)
{
    vec2 a = B - A;
    vec2 b = A - 2.0 * B + C;
    vec2 c = a * 2.0;
    vec2 d = A - pos;

    float bb = dot(b, b);
    if (bb < 1e-4)
        return sdSegment(pos, A, C);

    float kk = 1.0 / bb;
    float kx = kk * dot(a, b);
    float ky = kk * (2.0 * dot(a, a) + dot(d, b)) / 3.0;
    float kz = kk * dot(d, a);

    float p = ky - kx * kx;
    float p3 = p * p * p;
    float q = kx * (2.0 * kx * kx - 3.0 * ky) + kz;
    float h = q * q + 4.0 * p3;
    float res;

    if (h >= 0.0) {
        h = sqrt(h);
        vec2 x = (vec2(h, -h) - q) / 2.0;
        vec2 uv = sign(x) * pow(abs(x), vec2(1.0 / 3.0));
        float t = clamp(uv.x + uv.y - kx, 0.0, 1.0);
        res = dot(d + (c + b * t) * t, d + (c + b * t) * t);
    } else {
        float z = sqrt(-p);
        float v = acos(clamp(q / (p * z * 2.0), -1.0, 1.0)) / 3.0;
        float m = cos(v);
        float n = sin(v) * 1.732050808;
        vec3 t = clamp(vec3(m + m, -n - m, n - m) * z - kx, 0.0, 1.0);
        res = min(dot(d + (c + b * t.x) * t.x, d + (c + b * t.x) * t.x),
                  dot(d + (c + b * t.y) * t.y, d + (c + b * t.y) * t.y));
        res = min(res, dot(d + (c + b * t.z) * t.z, d + (c + b * t.z) * t.z));
    }

    return sqrt(res);
}

// ── Cubic Bezier SDF via 2-quadratic subdivision ──
// Splits the cubic at t=0.5 using de Casteljau, degree-reduces each
// half to a quadratic, and returns min distance of both.
float sdCubicBezier(vec2 pos, vec2 p0, vec2 c1, vec2 c2, vec2 p1)
{
    // De Casteljau subdivision at t=0.5
    vec2 q0 = (p0 + c1) * 0.5;
    vec2 q1 = (c1 + c2) * 0.5;
    vec2 q2 = (c2 + p1) * 0.5;
    vec2 r0 = (q0 + q1) * 0.5;
    vec2 r1 = (q1 + q2) * 0.5;
    vec2 mid = (r0 + r1) * 0.5;  // point on curve at t=0.5

    // Left half cubic: (p0, q0, r0, mid)
    // Degree-reduce to quadratic: control = (-start + 3*c1 + 3*c2 - end) / 4
    vec2 ctrl_left = (-p0 + 3.0 * q0 + 3.0 * r0 - mid) / 4.0;

    // Right half cubic: (mid, r1, q2, p1)
    vec2 ctrl_right = (-mid + 3.0 * r1 + 3.0 * q2 - p1) / 4.0;

    float d1 = sdQuadraticBezier(pos, p0, ctrl_left, mid);
    float d2 = sdQuadraticBezier(pos, mid, ctrl_right, p1);

    return min(d1, d2);
}

void main()
{
    // ── Progress-based animation clipping ──
    float pAlpha = 1.0;
    if (uProgressOut < 0.999) {
        float edge = fragProgress - uProgressOut;
        float w = fwidth(fragProgress);
        pAlpha = 1.0 - smoothstep(-w, w, edge);
        if (pAlpha <= 0.01) discard;
    }

    // ── SDF distance to the cubic Bezier curve ──
    float d = sdCubicBezier(fragPos, bezierP0, bezierC1, bezierC2, bezierP1);

    // ── Miter extension at endpoints for sharp corners ──
    // Uses cubic tangent directions: start tangent = C1-P0, end tangent = P1-C2

    // Start endpoint miter
    vec2 startTan = bezierC1 - bezierP0;
    float startTanLen = length(startTan);
    if (startTanLen < 1e-6) {
        startTan = bezierC2 - bezierP0;
        startTanLen = length(startTan);
    }
    if (startTanLen > 1e-6 && isCap0 < 0.5) {
        float cutLen0 = length(miterCut0);
        float mLength0 = (cutLen0 < 1e-5) ? 100.0 : 1.0 / max(cutLen0 * 0.5, 0.01);
        if (mLength0 <= uMiterLimit) {
            vec2 T0 = startTan / startTanLen;
            vec2 N0 = vec2(-T0.y, T0.x);
            if (dot(fragPos - bezierP0, T0) < 0.0) {
                d = min(d, abs(dot(fragPos - bezierP0, N0)));
            }
        }
    }

    // End endpoint miter
    vec2 endTan = bezierP1 - bezierC2;
    float endTanLen = length(endTan);
    if (endTanLen < 1e-6) {
        endTan = bezierP1 - bezierC1;
        endTanLen = length(endTan);
    }
    if (endTanLen > 1e-6 && isCap1 < 0.5) {
        float cutLen1 = length(miterCut1);
        float mLength1 = (cutLen1 < 1e-5) ? 100.0 : 1.0 / max(cutLen1 * 0.5, 0.01);
        if (mLength1 <= uMiterLimit) {
            vec2 T1 = endTan / endTanLen;
            vec2 N1 = vec2(-T1.y, T1.x);
            if (dot(fragPos - bezierP1, T1) > 0.0) {
                d = min(d, abs(dot(fragPos - bezierP1, N1)));
            }
        }
    }

    if (isCap0 < 0.5) {
        vec2 cutN0 = miterCut0;
        float cutLen0 = length(cutN0);
        if (cutLen0 > 1e-5) {
            cutN0 /= cutLen0;
            if (dot(fragPos - bezierP0, cutN0) < -0.001) discard;
        }
    }

    if (isCap1 < 0.5) {
        vec2 cutN1 = miterCut1;
        float cutLen1 = length(cutN1);
        if (cutLen1 > 1e-5) {
            cutN1 /= cutLen1;
            if (dot(fragPos - bezierP1, cutN1) > 0.001) discard;
        }
    }

    // ── Anti-aliased stroke edge ──
    float radius = strokeWidth;
    float aaWidth = fwidth(d);
    float alpha = smoothstep(radius + aaWidth, radius - aaWidth, d);

    alpha *= u_stroke_opacity * pAlpha;

    if (alpha <= 0.005) discard;

    FragColor = vec4(fragColor, alpha);
}
