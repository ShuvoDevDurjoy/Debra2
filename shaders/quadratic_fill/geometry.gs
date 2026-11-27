#version 330 core

layout (points) in;
layout (triangle_strip, max_vertices = 6) out;

in VS_OUT {
    vec3 start;
    vec3 handle;
    vec3 end;
    vec3 base;
} gs_in[];

out vec2 fillUv;
flat out int fillAll;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform float u_fill_progress;
uniform int u_curve_count;

void emitFillVertex(vec3 point, vec2 uv, int fillsWholeTriangle) {
    gl_Position = projection * view * model * vec4(point, 1.0);
    fillUv = uv;
    fillAll = fillsWholeTriangle;
    EmitVertex();
}

void main() {
    if (u_fill_progress <= 0.0 || gl_PrimitiveIDIn >= int(ceil(u_fill_progress * float(u_curve_count))))
        return;

    // Interior fan triangle: (subpath base, curve start, curve end).
    emitFillVertex(gs_in[0].base, vec2(0.0), 1);
    emitFillVertex(gs_in[0].start, vec2(0.0), 1);
    emitFillVertex(gs_in[0].end, vec2(0.0), 1);
    EndPrimitive();

    // Curved edge patch. In these coordinates the quadratic is y = x^2.
    emitFillVertex(gs_in[0].start, vec2(0.0, 0.0), 0);
    emitFillVertex(gs_in[0].handle, vec2(0.5, 0.0), 0);
    emitFillVertex(gs_in[0].end, vec2(1.0, 1.0), 0);
    EndPrimitive();
}
