#version 330 core

flat in vec2 f_P0;
flat in vec2 f_C0;
flat in vec2 f_P1;
in vec2 v_fragPixelPos;

uniform float u_line_width;
uniform float u_stroke_opacity;

out vec4 fragColor;

// ---------------------------------------------------------------------------
// Robust unsigned distance from `pos` to the quadratic Bezier p0,c0,p1.
//
// Design goals, in order:
//   1. Never compute a meaningful quantity as the difference of two much
//      larger near-equal numbers (catastrophic cancellation). This rules
//      out both "shift-then-difference" coefficient construction AND
//      closed-form cubic formulas (Cardano/trig), whose branch-selecting
//      terms are themselves cancellation-prone for near-degenerate curves.
//   2. Guarantee the true global minimum is found regardless of how
//      non-uniformly B(t) is parametrized in arc length.
//   3. Fixed, small, unrolled cost -- no data-dependent loop lengths.
//
// Method: bracket-and-bisect root isolation.
//   - g(t) = |B(t)-pos|^2 is quartic; we need roots of its derivative,
//     the CUBIC  F(t) = dot(B(t)-pos, B'(t)).
//   - F(t)'s own turning points are roots of the QUADRATIC F'(t)=0,
//     solved with the standard cancellation-safe quadratic formula.
//   - Those turning points split [0,1] into up to 3 monotonic pieces of
//     F(t); bisect each bracket for a sign change. Bisection only ever
//     compares signs, so it cannot suffer the cancellation failure mode
//     that broke the closed-form solve.
//   - Evaluate g(t) at every candidate root plus both endpoints; the
//     minimum of these is the answer.
// ---------------------------------------------------------------------------

#define BISECT_ITERS 14

// F(t) = F0 + F1*t + F2*t^2 + F3*t^3, evaluated via Horner's method.
float evalF(float t, float F0, float F1, float F2, float F3)
{
    return F0 + t * (F1 + t * (F2 + t * F3));
}

// Bisect for a root of F within [lo,hi], given F(lo)/F(hi) already known.
// Assumes (but does not require) a sign change is present; if not, it
// simply converges toward whichever side stays closer to zero, which is
// harmless since the caller treats this purely as a candidate to test.
float bisectRoot(float lo, float hi, float Flo, float Fhi,
                  float F0, float F1, float F2, float F3)
{
    for (int i = 0; i < BISECT_ITERS; ++i)
    {
        float mid = 0.5 * (lo + hi);
        float Fmid = evalF(mid, F0, F1, F2, F3);
        if ((Fmid < 0.0) == (Flo < 0.0))
        {
            lo = mid; Flo = Fmid;
        }
        else
        {
            hi = mid; Fhi = Fmid;
        }
    }
    return 0.5 * (lo + hi);
}

float sdBezier(vec2 pos, vec2 p0, vec2 c0, vec2 p1)
{
    // Curve-shape coefficients from RAW control points only.
    vec2 a = c0 - p0;
    vec2 b = p0 - 2.0 * c0 + p1;
    vec2 chord = p1 - p0;

    // Scale-normalize using the curve's own geometry (never pos-dependent).
    float curveExtent = max(max(abs(a.x), abs(a.y)), max(abs(b.x), abs(b.y)));
    float chordLen = length(chord);
    float scale = max(curveExtent, chordLen);

    if (scale < 1e-6) return length(p0 - pos);

    float inv_scale = 1.0 / scale;
    vec2 aS = a * inv_scale;
    vec2 bS = b * inv_scale;
    vec2 cS = aS * 2.0;
    vec2 dS = (p0 - pos) * inv_scale;

    // Near-linear fallback: negligible curvature -> exact line distance.
    // (Also guarantees F3 below is safely bounded away from 0, so the
    // cubic-root machinery never has to deal with a near-zero leading
    // coefficient.)
    float bLen2 = dot(bS, bS);
    if (bLen2 < 1e-10)
    {
        float chordLen2 = chordLen * chordLen;
        float t = (chordLen2 < 1e-10) ? 0.0
                    : clamp(dot(pos - p0, chord) / chordLen2, 0.0, 1.0);
        return length(pos - (p0 + t * chord));
    }

    // Cubic F(t) = dot(B(t)-pos, B'(t)) coefficients, ascending powers.
    float F0 = dot(dS, cS);
    float F1 = 2.0 * dot(dS, bS) + dot(cS, cS);
    float F2 = 3.0 * dot(bS, cS);
    float F3 = 2.0 * dot(bS, bS);   // > 0, guaranteed by bLen2 check above

    // Turning points of F(t): roots of F'(t) = F1 + 2 F2 t + 3 F3 t^2,
    // i.e. of  A t^2 + B t + C = 0  with A=3F3 (>0), B=2F2, C=F1.
    // Stable quadratic formula -- avoids cancellation between B and sqrt.
    float A = 3.0 * F3;
    float Bc = 2.0 * F2;
    float Cc = F1;
    float disc = Bc * Bc - 4.0 * A * Cc;

    // Always-valid candidates: both endpoints.
    vec2 d0 = dS;                          // B(0)-pos, scaled
    vec2 d1 = dS + cS + bS;                // B(1)-pos, scaled
    float bestRes = min(dot(d0, d0), dot(d1, d1));

    float F_at0 = F0;
    float F_at1 = evalF(1.0, F0, F1, F2, F3);

    if (disc < 0.0)
    {
        // F(t) is monotonic on [0,1]: at most one interior root.
        if ((F_at0 < 0.0) != (F_at1 < 0.0))
        {
            float t = bisectRoot(0.0, 1.0, F_at0, F_at1, F0, F1, F2, F3);
            vec2 qpos = dS + (cS + bS * t) * t;
            bestRes = min(bestRes, dot(qpos, qpos));
        }
    }
    else
    {
        float sq = sqrt(disc);
        float q = -0.5 * (Bc + (Bc >= 0.0 ? sq : -sq));
        float root1 = q / A;
        float root2 = (abs(q) > 1e-12) ? Cc / q : root1;
        float tc1 = clamp(min(root1, root2), 0.0, 1.0);
        float tc2 = clamp(max(root1, root2), 0.0, 1.0);

        float F_tc1 = evalF(tc1, F0, F1, F2, F3);
        float F_tc2 = evalF(tc2, F0, F1, F2, F3);

        // Sub-interval [0, tc1]
        if ((F_at0 < 0.0) != (F_tc1 < 0.0))
        {
            float t = bisectRoot(0.0, tc1, F_at0, F_tc1, F0, F1, F2, F3);
            vec2 qpos = dS + (cS + bS * t) * t;
            bestRes = min(bestRes, dot(qpos, qpos));
        }
        // Sub-interval [tc1, tc2]
        if ((F_tc1 < 0.0) != (F_tc2 < 0.0))
        {
            float t = bisectRoot(tc1, tc2, F_tc1, F_tc2, F0, F1, F2, F3);
            vec2 qpos = dS + (cS + bS * t) * t;
            bestRes = min(bestRes, dot(qpos, qpos));
        }
        // Sub-interval [tc2, 1]
        if ((F_tc2 < 0.0) != (F_at1 < 0.0))
        {
            float t = bisectRoot(tc2, 1.0, F_tc2, F_at1, F0, F1, F2, F3);
            vec2 qpos = dS + (cS + bS * t) * t;
            bestRes = min(bestRes, dot(qpos, qpos));
        }

        // The turning points themselves are also cheap, safe candidates
        // (covers cases where a bracket's sign test is right at the noise
        // floor and gets skipped, but the extremum is still near tc1/tc2).
        vec2 q1 = dS + (cS + bS * tc1) * tc1;
        vec2 q2 = dS + (cS + bS * tc2) * tc2;
        bestRes = min(bestRes, min(dot(q1, q1), dot(q2, q2)));
    }

    return sqrt(bestRes) * scale;
}

void main()
{
    float dist = sdBezier(v_fragPixelPos, f_P0, f_C0, f_P1);

    float halfWidth = u_line_width * 0.5;

    // Antialiased edge. Clamp aa: fwidth(dist) can spike right at the
    // t=0/1 clamp boundary (slope discontinuity of the distance field
    // there), which would otherwise over-widen the transition band.
    float aa = fwidth(dist) * 0.75 + 1e-4;
    aa = min(aa, halfWidth * 0.5);

    float coverage = 1.0 - smoothstep(halfWidth - aa, halfWidth + aa, dist);

    fragColor = vec4(1.0, 1.0, 1.0, coverage * u_stroke_opacity);
}