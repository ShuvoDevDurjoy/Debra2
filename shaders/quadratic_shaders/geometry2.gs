#version 330 core

layout(triangles) in;
layout(triangle_strip, max_vertices = 6) out;   // 4 (no clip), 5 (one clip), 6 (two clips)

// gs_in[0] = start, gs_in[1] = control, gs_in[2] = end of the segment
// pP / cP / nP = that point of the prev / cur / next segment
in VS_OUT {
    vec3 pP;
    vec3 cP;
    vec3 nP;
} gs_in[];

uniform mat4  model;
uniform mat4  view;
uniform mat4  projection;
uniform float u_line_width;
uniform float uMiterLimit = 4.0;   // clip distance along the bisector, in half-widths (SVG-style limit)

mat4 mvp;

void emit(vec3 p)
{
    gl_Position = mvp * vec4(p, 1.0);
    EmitVertex();
}

// normalized a, or fb when a is (almost) zero
vec3 dirOr(vec3 a, vec3 fb)
{
    float l = length(a);
    return (l < 1e-6) ? fb : a / l;
}

// side direction: d made perpendicular to v (fallback if d is parallel to v)
vec3 sideVec(vec3 d, vec3 v)
{
    d -= v * dot(d, v);
    float l = length(d);
    if (l > 1e-6) return d / l;
    vec3 axis = (abs(v.x) < 0.9) ? vec3(1.0, 0.0, 0.0) : vec3(0.0, 1.0, 0.0);
    return normalize(cross(v, axis));
}

// slide of the side vector n along v so it lies in the miter plane (normal m)
float slideK(vec3 n, vec3 v, vec3 m)
{
    float d = dot(v, m);
    d = (abs(d) < 1e-4) ? 1e-4 : d;
    return dot(n, m) / d;
}

// tan(turnAngle / 2) from the two directions only (both segments at a joint agree on it)
float jointK(vec3 a, vec3 b)
{
    return length(a - b) / max(length(a + b), 1e-6);
}

// Distance along the miter line of one side: full width hw, unless the start and end
// miter lines cross earlier, then stop at their intersection.
// sigma = +1 for the +n edge, -1 for the -n edge.
float edgeT(float ks, float ke, float sigma, float L, float hw)
{
    float dn = sigma * (ke - ks);
    return (dn > 1e-6) ? min(hw, L / dn) : hw;
}

// ordinary miter vertex of side sg at joint point p
vec3 miterPt(vec3 p, vec3 n, vec3 v, float k, float sg, float tau)
{
    return p + sg * (n - v * k) * tau;
}

// Clip points of the outer side sg at joint point p:
//   tip  = point on the bisector at distance D from p            (cmx1)
//   edge = where the line through tip, perpendicular to the
//          bisector, meets this segment's outer edge             (cmx2)
void clipPts(vec3 p, vec3 n, vec3 v, float k, float sg, float hw, float D,
             out vec3 tip, out vec3 edge)
{
    vec3  b  = normalize(sg * (n - v * k));        // outer bisector direction
    float dv = dot(v, b);
    dv = (abs(dv) < 1e-5) ? ((dv < 0.0) ? -1e-5 : 1e-5) : dv;
    tip  = p + b * D;
    float t = (D - hw * dot(sg * n, b)) / dv;      // offset along v from p
    edge = p + sg * n * hw + v * t;
}

void main()
{
    vec3 ps = gs_in[0].pP, pe = gs_in[2].pP;
    vec3 s  = gs_in[0].cP, c  = gs_in[1].cP, e  = gs_in[2].cP;
    vec3 ns = gs_in[0].nP, ne = gs_in[2].nP;

    float L = length(e - s);
    if (L < 1e-9) return;                          // zero-length segment: nothing to draw

    // forward directions (prev / next fall back to v at the polyline ends)
    vec3 v = (e - s) / L;
    vec3 u = dirOr(pe - ps, v);
    vec3 w = dirOr(ne - ns, v);

    // miter plane normals
    vec3 mS = dirOr(u + v, v);
    vec3 mE = dirOr(v + w, v);

    // side direction of this segment in the s-c-e plane
    vec3 n = sideVec(c - s, v);

    float lim = max(uMiterLimit, 1.0);             // below 1 the clip line would cut into the quad
    float hw  = 0.5 * u_line_width * 0.1;
    float D   = lim * hw;                          // clip distance
    mvp = projection * view * model;

    // slides of the miter vertices
    float kS = slideK(n, v, mS);
    float kE = slideK(n, v, mE);

    // inner side = the side the path turns toward; outer = opposite
    float innerS = (dot(u, n) > 0.0)  ? -1.0 : 1.0;   // +1: +n side is the inner side
    float innerE = (dot(w, n) >= 0.0) ?  1.0 : -1.0;
    float outS = -innerS;                              // outer side sign at start
    float outE = -innerE;                              // outer side sign at end

    // clip when the miter tip (hw * sqrt(1 + k^2)) is farther than the clip distance
    // (an exact reversal is left as a square end)
    bool clipS = length(u + v) > 1e-4 && sqrt(1.0 + jointK(u, v) * jointK(u, v)) > lim;
    bool clipE = length(v + w) > 1e-4 && sqrt(1.0 + jointK(v, w) * jointK(v, w)) > lim;

    // crossing check per side (skipped for a side that has a clipped corner)
    float tp = ((clipS && outS > 0.0) || (clipE && outE > 0.0)) ? hw : edgeT(kS, kE, +1.0, L, hw);
    float tm = ((clipS && outS < 0.0) || (clipE && outE < 0.0)) ? hw : edgeT(kS, kE, -1.0, L, hw);

    vec3 tipS = vec3(0.0), edgeS = vec3(0.0), tipE = vec3(0.0), edgeE = vec3(0.0);
    if (clipS) clipPts(s, n, v, kS, outS, hw, D, tipS, edgeS);
    if (clipE) clipPts(e, n, v, kE, outE, hw, D, tipE, edgeE);

    // outline of the box, in order: start(-n), start(+n), end(+n), end(-n)
    // a clipped outer corner contributes two points (edge point + tip) in perimeter order
    vec3 P[6];
    int cnt = 0;

    if (clipS && outS < 0.0) { P[cnt++] = edgeS; P[cnt++] = tipS; }
    else                       P[cnt++] = miterPt(s, n, v, kS, -1.0, tm);

    if (clipS && outS > 0.0) { P[cnt++] = tipS;  P[cnt++] = edgeS; }
    else                       P[cnt++] = miterPt(s, n, v, kS, +1.0, tp);

    if (clipE && outE > 0.0) { P[cnt++] = edgeE; P[cnt++] = tipE; }
    else                       P[cnt++] = miterPt(e, n, v, kE, +1.0, tp);

    if (clipE && outE < 0.0) { P[cnt++] = tipE;  P[cnt++] = edgeE; }
    else                       P[cnt++] = miterPt(e, n, v, kE, -1.0, tm);

    // convex polygon -> triangle strip in zigzag order: P0, P1, P(m-1), P2, P(m-2), ...
    emit(P[0]);
    emit(P[1]);
    int  lo = 2, hi = cnt - 1;
    bool takeHi = true;
    while (lo <= hi)
    {
        if (takeHi) emit(P[hi--]);
        else        emit(P[lo++]);
        takeHi = !takeHi;
    }
    EndPrimitive();
}