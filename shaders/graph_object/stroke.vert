#version 330 core

// Current segment point (P0 / C0 / P1 depending on gl_VertexID % 3)
layout(location = 0) in vec3 a_current;
// Same point index, but from the previous segment's triplet
layout(location = 1) in vec3 a_prev;
// Same point index, but from the next segment's triplet
layout(location = 2) in vec3 a_next;

out vec3 v_current;
out vec3 v_prev;
out vec3 v_next;

void main()
{
    v_current = a_current;
    v_prev    = a_prev;
    v_next    = a_next;

    // gl_Position is unused by the geometry shader (it re-derives clip-space
    // positions itself from the per-vertex attributes above), but it must be
    // set to something for pipeline validity.
    gl_Position = vec4(a_current, 1.0);
}