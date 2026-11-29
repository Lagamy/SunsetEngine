#version 450 core

in vec3 rayDirection;
out vec4 FragColor;

/*
Test sky: near-black dark blue with colored dots at fixed world directions, to check camera rotation.
Each dot is a direction (xyz) with its angular radius in degrees (w), and a color. Colors are linear (the framebuffer is sRGB).
*/
const int DotCount = 12;
const vec4 dotDirections[DotCount] = vec4[](
    vec4( 1.0,  0.0,  0.0, 3.0),
    vec4(-1.0,  0.0,  0.0, 3.0),
    vec4( 0.0,  1.0,  0.0, 3.0),
    vec4( 0.0, -1.0,  0.0, 3.0),
    vec4( 0.0,  0.0,  1.0, 3.0),
    vec4( 0.0,  0.0, -1.0, 3.0),
    vec4( 1.0,  1.0,  1.0, 1.5),
    vec4(-1.0,  1.0,  1.0, 1.5),
    vec4( 1.0,  1.0, -1.0, 1.5),
    vec4(-1.0,  1.0, -1.0, 1.5),
    vec4( 1.0, -1.0,  1.0, 1.5),
    vec4(-1.0, -1.0, -1.0, 1.5)
);
const vec3 dotColors[DotCount] = vec3[](
    vec3(1.0, 0.0, 0.0),
    vec3(1.0, 0.8, 0.0),
    vec3(1.0, 1.0, 1.0),
    vec3(0.4, 0.7, 1.0),
    vec3(1.0, 1.0, 1.0),
    vec3(0.4, 0.7, 1.0),
    vec3(1.0, 1.0, 1.0),
    vec3(1.0, 0.0, 0.0),
    vec3(1.0, 0.8, 0.0),
    vec3(0.4, 0.7, 1.0),
    vec3(1.0, 1.0, 1.0),
    vec3(1.0, 0.8, 0.0)
);

void main() {
    vec3 d = normalize(rayDirection);
    vec3 color = vec3(0.003, 0.005, 0.02);
    for (int i = 0; i < DotCount; i++) {
        float radius = radians(dotDirections[i].w);
        float angle = acos(clamp(dot(d, normalize(dotDirections[i].xyz)), -1.0, 1.0));
        color = mix(color, dotColors[i], 1.0 - smoothstep(radius * 0.7, radius, angle));
    }
    FragColor = vec4(color, 1.0);
}
