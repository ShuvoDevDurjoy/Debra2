#version 330 core

layout (location = 0) in vec3 aPoint;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec4 aColor;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec3 objectColor;
uniform vec3 lightPos;
uniform vec3 viewPos;
uniform vec3 u_shading;
uniform float u_fill_opacity;
uniform bool u_has_vertex_colors;

out vec3 vPoint;
out vec4 vColor;

void main() {
    vec4 worldPoint = model * vec4(aPoint, 1.0);
    vPoint = worldPoint.xyz;
    vec3 normal = normalize(transpose(inverse(mat3(model))) * aNormal);
    vec4 color = u_has_vertex_colors ? aColor : vec4(objectColor, 1.0);
    color.a *= u_fill_opacity;

    if (any(notEqual(u_shading, vec3(0.0)))) {
        float lightToNormal = dot(normalize(lightPos - vPoint), normal);
        vec3 toLight = normalize(lightPos - vPoint);
        vec3 toCamera = normalize(viewPos - vPoint);
        float bright = max(lightToNormal, 0.0) * u_shading.x;
        float lightToCamera = dot(reflect(-toLight, normal), toCamera);
        bright += u_shading.y * exp(-3.0 * pow(1.0 - lightToCamera, 2.0));
        color.rgb = mix(color.rgb, vec3(1.0), bright);
        if (lightToNormal < 0.0)
            color.rgb = mix(color.rgb, vec3(0.0), max(-lightToNormal, 0.0) * u_shading.z);
    }

    vColor = color;
    gl_Position = projection * view * worldPoint;
}
