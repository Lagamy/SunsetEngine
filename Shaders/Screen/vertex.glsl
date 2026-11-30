#version 450 core

/* In clip space: the quad's lower left corner (xy) and its size (zw). */
layout(location = 0) uniform vec4 rect;
/* The texture coordinates of the lower left (xy) and upper right (zw) corners. */
layout(location = 1) uniform vec4 uvRect;

out vec2 uv;

/* A strip of four corners from gl_VertexID, no buffers: (0, 0), (1, 0), (0, 1), (1, 1), whose first triangle is counter-clockwise. */
void main() {
    vec2 corner = vec2(gl_VertexID & 1, gl_VertexID >> 1);
    uv = mix(uvRect.xy, uvRect.zw, corner);
    gl_Position = vec4(rect.xy + corner * rect.zw, 0.0, 1.0);
}
