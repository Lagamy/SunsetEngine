#version 450 core

layout(std140, binding = 0) uniform CameraData {
    mat4 view;
    mat4 projection;
};

out vec3 rayDirection;

/*
Giant triangle: three vertices from gl_VertexID, no buffers. It covers the whole screen (the part outside
[-1, 1] is clipped). Its depth is the far plane. The world-space ray of each corner is the clip position
unprojected, then rotated by the transposed (inverse) rotation of the view, so camera movement is ignored.
*/
void main() {
    vec2 p = vec2((gl_VertexID == 1) ? 3.0 : -1.0, (gl_VertexID == 2) ? 3.0 : -1.0);
    gl_Position = vec4(p, 1.0, 1.0);
    vec3 viewRay = (inverse(projection) * vec4(p, 1.0, 1.0)).xyz;
    rayDirection = transpose(mat3(view)) * viewRay;
}
