#version 450 core

layout(binding = 0) uniform sampler2D picture;
/* Linear colour and alpha. */
layout(location = 2) uniform vec4 tint;

in vec2 uv;
out vec4 FragColor;

void main() {
    FragColor = texture(picture, uv) * tint;
}
