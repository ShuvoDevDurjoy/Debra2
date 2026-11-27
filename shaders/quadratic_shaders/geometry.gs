#version 330 core

// GLSL 330 port of Manim's quadratic stroke sampling from stroke.wgsl.

layout(triangles) in;
layout(triangle_strip, max_vertices = 130) out;

in VS_OUT {
    vec3 pP;
    vec3 cP;
    vec3 nP;
    vec3 color;
    int vid;
} gs_in[];

out float fSide;
out vec3 fColor;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec2 u_screen_size;
uniform float u_line_width;
uniform vec3 u_camera_position;
uniform vec3 u_unit_normal;
uniform float u_flat_stroke;
uniform float u_joint_roundness;

vec3 pointOnQuadratic(float t, vec3 a, vec3 h, vec3 b) {
    float omt = 1.0 - t;
    return omt * omt * a + 2.0 * omt * t * h + t * t * b;
}

vec4 projectPoint(vec3 point) {
    return projection * view * model * vec4(point, 1.0);
}

float jointShift(vec3 tangentIn, vec3 tangentOut, vec3 normal) {
    vec3 a = tangentIn - dot(tangentIn, normal) * normal;
    vec3 b = tangentOut - dot(tangentOut, normal) * normal;
    if (length(a) < 1e-6 || length(b) < 1e-6) return 0.0;
    a = normalize(a);
    b = normalize(b);
    float sine = dot(cross(a, b), normal);
    if (abs(sine) < 1e-6) return 0.0;
    float cosine = dot(a, b);
    float keep = smoothstep(-0.95, -0.5, cosine) * (1.0 - clamp(u_joint_roundness, 0.0, 1.0));
    return keep * (cosine - 1.0) / sine;
}

vec3 cornerStep(vec3 tangent, vec3 normal, float shift) {
    vec3 flattened = tangent - dot(tangent, normal) * normal;
    vec3 unitTangent = normalize(flattened);
    return normalize(cross(normal, unitTangent)) + shift * unitTangent;
}

void emitStrokeVertex(vec3 point, vec3 tangent, float side, vec3 color,
                      vec3 jointMiter, bool atJoint) {
    vec4 worldPoint = model * vec4(point, 1.0);
    vec3 worldTangent = normalize(mat3(model) * tangent);
    vec3 viewDirection = normalize(u_camera_position - worldPoint.xyz);
    vec3 worldNormal = normalize(transpose(inverse(mat3(model))) * u_unit_normal);
    vec3 strokeNormal = mix(viewDirection, worldNormal, u_flat_stroke);
    vec3 sideDirection = cross(strokeNormal, worldTangent);
    if (length(sideDirection) < 1e-7)
        sideDirection = cross(viewDirection, worldTangent);
    sideDirection = normalize(sideDirection);
    if (atJoint)
        sideDirection = jointMiter;

    float viewDepth = max(-(view * worldPoint).z, 1e-6);
    float worldPerPixel = 2.0 * viewDepth /
        (u_screen_size.y * max(abs(projection[1][1]), 1e-6));
    float halfWidthWorld = 0.5 * u_line_width * worldPerPixel;
    vec3 expandedWorldPoint = worldPoint.xyz + sideDirection * side * halfWidthWorld;
    gl_Position = projection * view * vec4(expandedWorldPoint, 1.0);
    fSide = side;
    fColor = color;
    EmitVertex();
}

void emitFanVertex(vec3 point, vec3 radial, float radiusScale, float side, vec3 color) {
    vec4 worldPoint = model * vec4(point, 1.0);
    float viewDepth = max(-(view * worldPoint).z, 1e-6);
    float worldPerPixel = 2.0 * viewDepth /
        (u_screen_size.y * max(abs(projection[1][1]), 1e-6));
    float halfWidthWorld = 0.5 * u_line_width * worldPerPixel;
    const float fanAAWidthPixels = 1.5;
    float fanAAWidthWorld = fanAAWidthPixels * worldPerPixel;
    vec3 expandedWorldPoint = worldPoint.xyz + radial *
        (radiusScale * halfWidthWorld + (side > 0.0 ? fanAAWidthWorld : 0.0));
    gl_Position = projection * view * vec4(expandedWorldPoint, 1.0);
    fSide = side > 0.0
        ? 1.0 + fanAAWidthWorld / (radiusScale * halfWidthWorld)
        : 0.0;
    fColor = color;
    EmitVertex();
}

void main() {
    vec3 a = gs_in[0].cP;
    vec3 h = gs_in[1].cP;
    vec3 b = gs_in[2].cP;
    vec3 previousHandle = gs_in[0].pP;
    vec3 nextHandle = gs_in[2].nP;
    vec3 startColor = gs_in[0].color;
    vec3 endColor = gs_in[2].color;

    // Manim reserves three of its 31 curve segments for the joint fan.
    const int maxSegments = 28;
    vec4 aClip = projectPoint(a);
    vec4 hClip = projectPoint(h);
    vec4 bClip = projectPoint(b);
    vec2 aScreen = (aClip.xy / aClip.w) * (u_screen_size * 0.5);
    vec2 hScreen = (hClip.xy / hClip.w) * (u_screen_size * 0.5);
    vec2 bScreen = (bClip.xy / bClip.w) * (u_screen_size * 0.5);
    float curvaturePixels = length(hScreen - 0.5 * (aScreen + bScreen));
    int segments = clamp(2 + int(ceil(sqrt(curvaturePixels) * 2.0)), 2, maxSegments);

    vec3 startTangent = h - a;
    vec3 endTangent = b - h;
    if (length(startTangent) < 1e-7) startTangent = b - a;
    if (length(endTangent) < 1e-7) endTangent = b - a;
    vec3 incomingTangent = a - previousHandle;
    vec3 outgoingTangent = nextHandle - b;
    bool hasEndNeighbor = length(outgoingTangent) >= 1e-7;
    if (length(incomingTangent) < 1e-7) incomingTangent = startTangent;
    if (length(outgoingTangent) < 1e-7) outgoingTangent = endTangent;
    vec3 worldNormal = normalize(transpose(inverse(mat3(model))) * u_unit_normal);
    vec3 worldIncoming = mat3(model) * incomingTangent;
    vec3 worldStart = mat3(model) * startTangent;
    vec3 worldEnd = mat3(model) * endTangent;
    vec3 worldOutgoing = mat3(model) * outgoingTangent;
    float startShift = -jointShift(worldIncoming, worldStart, worldNormal);
    float endShift = jointShift(worldEnd, worldOutgoing, worldNormal);
    vec3 startMiter = cornerStep(worldStart, worldNormal, startShift);
    vec3 endMiter = cornerStep(worldEnd, worldNormal, endShift);

    for (int i = 0; i < maxSegments; ++i) {
        if (i >= segments) break;
        float t0 = float(i) / float(segments);
        float t1 = float(i + 1) / float(segments);
        vec3 p0 = pointOnQuadratic(t0, a, h, b);
        vec3 p1 = pointOnQuadratic(t1, a, h, b);
        vec3 tangent0 = 2.0 * (1.0 - t0) * startTangent + 2.0 * t0 * endTangent;
        vec3 tangent1 = 2.0 * (1.0 - t1) * startTangent + 2.0 * t1 * endTangent;

        vec3 color0 = mix(startColor, endColor, t0);
        vec3 color1 = mix(startColor, endColor, t1);
        bool atStart = i == 0;
        bool atEnd = i == segments - 1;
        emitStrokeVertex(p0, tangent0, -1.0, color0, startMiter, atStart);
        emitStrokeVertex(p0, tangent0, 1.0, color0, startMiter, atStart);
        emitStrokeVertex(p1, tangent1, -1.0, color1, endMiter, atEnd);
        emitStrokeVertex(p1, tangent1, 1.0, color1, endMiter, atEnd);
        EndPrimitive();
    }

    // Manim reserves six fan triangles at the end of every curve for its joint.
    if (hasEndNeighbor) {
        vec3 tanIn = worldEnd - dot(worldEnd, worldNormal) * worldNormal;
        vec3 tanOut = worldOutgoing - dot(worldOutgoing, worldNormal) * worldNormal;
        if (length(tanIn) >= 1e-6 && length(tanOut) >= 1e-6) {
            tanIn = normalize(tanIn);
            tanOut = normalize(tanOut);
            float turn = dot(cross(tanIn, tanOut), worldNormal);
            float outward = turn < 0.0 ? 1.0 : -1.0;
            vec3 edgeIn = outward * normalize(cross(worldNormal, tanIn) + endShift * tanIn);
            vec3 edgeOut = outward * normalize(cross(worldNormal, tanOut) - endShift * tanOut);
            float sweep = atan(dot(cross(edgeIn, edgeOut), worldNormal), dot(edgeIn, edgeOut));
            float radiusScale = sqrt(1.0 + endShift * endShift);
            for (int i = 0; i < 6; ++i) {
                float angle0 = sweep * float(i) / 6.0;
                float angle1 = sweep * float(i + 1) / 6.0;
                vec3 radial0 = edgeIn * cos(angle0) + cross(worldNormal, edgeIn) * sin(angle0);
                vec3 radial1 = edgeIn * cos(angle1) + cross(worldNormal, edgeIn) * sin(angle1);
                emitFanVertex(b, vec3(0.0), radiusScale, 0.0, endColor);
                emitFanVertex(b, radial0, radiusScale, 1.0, endColor);
                emitFanVertex(b, radial1, radiusScale, 1.0, endColor);
                EndPrimitive();
            }
        }
    }
}
