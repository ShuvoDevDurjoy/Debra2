#version 330 core

in float fSide;
in vec3 fColor;

uniform float u_stroke_opacity;

out vec4 FragColor;

void main() {
    float aa = max(fwidth(fSide), 1e-4);
    float alpha = 1.0 - smoothstep(1.0 - aa, 1.0 + aa, abs(fSide));
    if (alpha <= 0.0) discard;
    FragColor = vec4(fColor, alpha * u_stroke_opacity);
}
