#version 330 core

in vec2 fillUv;
flat in int fillAll;

void main() {
    if (fillAll == 0 && fillUv.y < fillUv.x * fillUv.x)
        discard;
}
