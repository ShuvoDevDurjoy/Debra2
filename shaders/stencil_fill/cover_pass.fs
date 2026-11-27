#version 330 core

in vec2 fillUv;
flat in int fillAll;

uniform vec3 u_fill_color;
uniform float u_fill_opacity;

out vec4 FragColor;

void main() {
    if (fillAll == 0 && fillUv.y < fillUv.x * fillUv.x)
        discard;
    FragColor = vec4(u_fill_color, u_fill_opacity);
}
