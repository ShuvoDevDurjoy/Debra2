// #version 330 core

// out vec4 FragColor;

// uniform vec3 objectColor;

// in float pProgress;
// in float progress;
// in vec3 outColor;

// void main()
// {
//     float edge = pProgress - progress;

//     // screen-space adaptive smoothing
//     float w = fwidth(pProgress);

//     float alpha = 1.0 - smoothstep(-w, w, edge);

//     if (alpha <= 0.001)
//         discard;

//     FragColor = vec4(outColor, alpha);
// }


#version 330 core

out vec4 FragColor;

uniform vec3 objectColor;
uniform float u_stroke_opacity;
uniform float uMiterLimit;

in float pProgress;
in float progress;
in vec3 outColor;

in float stroke_width;


in vec2 perpControl;
in vec2 prepStart;
in vec2 prevEnd;

in vec2 pCurrent;


in vec2 miterCut0;
in vec2 miterCut1;
in vec2 bevelDir0;
in vec2 bevelDir1;
in float isCap0;
in float isCap1;

// Fallback line segment distance for degenerate cases
float sdSegment(vec2 p, vec2 a, vec2 b)
{
    vec2 pa = p - a;
    vec2 ba = b - a;
    float h = clamp(dot(pa, ba) / dot(ba, ba), 0.0, 1.0);
    return length(pa - ba * h);
}

float dot2( in vec2 v ) { return dot(v,v); }

float sdBezier( in vec2 pos, in vec2 A, in vec2 B, in vec2 C )
{
    vec2 a = B - A;
    vec2 b = A - 2.0*B + C;
    vec2 c = a * 2.0;
    vec2 d = A - pos;

    float bb = dot(b,b);
    float dBezier;
    if (bb < 1e-4) {
        dBezier = sdSegment(pos, A, C);
    } else {
        float kk = 1.0/bb;
        float kx = kk * dot(a,b);
        float ky = kk * (2.0*dot(a,a)+dot(d,b)) / 3.0;
        float kz = kk * dot(d,a);
        float res = 0.0;
        float p = ky - kx*kx;
        float p3 = p*p*p;
        float q = kx*(2.0*kx*kx-3.0*ky) + kz;
        float h = q*q + 4.0*p3;
        if( h >= 0.0)
        {
            h = sqrt(h);
            vec2 x = (vec2(h,-h)-q)/2.0;
            vec2 uv = sign(x)*pow(abs(x), vec2(1.0/3.0));
            float t = clamp(uv.x+uv.y-kx, 0.0, 1.0); // Clamped to finite curve
            res = dot2(d + (c + b*t)*t);
        }
        else
        {
            float z = sqrt(-p);
            float v = acos( clamp(q/(p*z*2.0), -1.0, 1.0) ) / 3.0;
            float m = cos(v);
            float n = sin(v)*1.732050808;
            vec3  t = clamp(vec3(m+m,-n-m,n-m)*z-kx, 0.0, 1.0); // Clamped to finite curve
            res = min( dot2(d+(c+b*t.x)*t.x),
                       dot2(d+(c+b*t.y)*t.y) );
            res = min(res,dot2(d+(c+b*t.z)*t.z));
        }

        dBezier = sqrt( res );
    }

    // To support sharp mitered joints without extending the parabola (which diverges),
    // we explicitly calculate distance to the tangent lines extending outwards from endpoints.
    // We strictly apply this ONLY to connected joints (isCap < 0.5), so disconnected paths
    // obtain naturally rounded caps.
    float len0 = length(B - A);
    if (len0 > 1e-6 && isCap0 < 0.5) {
        float cutLen0 = length(miterCut0);
        float mLength0 = (cutLen0 < 1e-5) ? 100.0 : 1.0 / max(cutLen0 * 0.5, 0.01);
        if (mLength0 <= uMiterLimit) {
            vec2 T0 = (B - A) / len0;
            vec2 N0 = vec2(-T0.y, T0.x);
            if (dot(pos - A, T0) < 0.0) 
                dBezier = min(dBezier, abs(dot(pos - A, N0)));
        }
    }

    float len1 = length(C - B);
    if (len1 > 1e-6 && isCap1 < 0.5) {
        float cutLen1 = length(miterCut1);
        float mLength1 = (cutLen1 < 1e-5) ? 100.0 : 1.0 / max(cutLen1 * 0.5, 0.01);
        if (mLength1 <= uMiterLimit) {
            vec2 T1 = (C - B) / len1;
            vec2 N1 = vec2(-T1.y, T1.x);
            if (dot(pos - C, T1) > 0.0) 
                dBezier = min(dBezier, abs(dot(pos - C, N1)));
        }
    }

    return dBezier;
}

void runMain(){
    // Progress clipping for animation
    float pAlpha = 1.0;
    if (progress < 0.999) {
        float edge = pProgress - progress;
        float w = fwidth(pProgress);
        pAlpha = 1.0 - smoothstep(-w, w, edge);
        if (pAlpha <= 0.01) discard;
    }

    // Calculate distance to bezier curve
    float d = sdBezier(pCurrent, prepStart, perpControl, prevEnd);

    float joinAlpha = 1.0;

    if (isCap0 < 0.5) {
        vec2 cutNormal0 = miterCut0;
        float cutLen0 = length(cutNormal0);
        if (cutLen0 > 1e-5) {
            cutNormal0 /= cutLen0;
            float signedStart = dot(pCurrent - prepStart, cutNormal0);
            float aaStart = max(fwidth(signedStart), 1e-5);
            joinAlpha *= smoothstep(-aaStart, aaStart, signedStart);
        }
    }

    if (isCap1 < 0.5) {
        vec2 cutNormal1 = miterCut1;
        float cutLen1 = length(cutNormal1);
        if (cutLen1 > 1e-5) {
            cutNormal1 /= cutLen1;
            float signedEnd = dot(pCurrent - prevEnd, cutNormal1);
            float aaEnd = max(fwidth(signedEnd), 1e-5);
            joinAlpha *= 1.0 - smoothstep(-aaEnd, aaEnd, signedEnd);
        }
    }

    if (joinAlpha <= 0.5) discard;

    // Main stroke rendering with smooth anti-aliasing
    float radius = stroke_width;
    float aa_width = fwidth(d);
    float alpha = smoothstep(radius + aa_width, radius - aa_width, d);

    // if(alpha <= 0.01) discard;

    // Combine all alpha contributions (joinAlpha NOT included — it's only for partitioning)
    alpha = alpha * u_stroke_opacity * pAlpha;

    FragColor = vec4(outColor, alpha);
}

void debugMain(){

    float edge = pProgress - progress;

    // screen-space adaptive smoothing
    float w = fwidth(pProgress);

    float alpha1 = 1.0 - smoothstep(-w, w, edge);

    if (alpha1 <= 0.01)
        discard;



//     float d = sdBezier(pCurrent.xy,
//                    prepStart,
//                    perpControl,
//                    prevEnd);

// float radius = stroke_width * 0.25;
// float alpha = smoothstep(radius + radius * 0.5,
//                          radius - radius * 0.5,
//                          d);
// if(alpha <= 0.01) discard;

FragColor = vec4(outColor, 1);

}

void debugMainWithBezier(){

    float edge = pProgress - progress;

    // screen-space adaptive smoothing
    float w = fwidth(pProgress);

    float alpha1 = 1.0 - smoothstep(-w, w, edge);

    // if (alpha1 <= 0.0001)
    //     discard;



    float d = sdBezier(pCurrent,
                   prepStart,
                   perpControl,
                   prevEnd);

float radius = stroke_width * 0.5;
float alpha = smoothstep(radius + radius * 0.5,
                         radius - radius * 0.5,
                         d);
if(alpha <= 0.0001) discard;

FragColor = vec4(outColor, 1);

}

void main()
{

    runMain();
    // debugMain();
    // debugMainWithBezier();

}
