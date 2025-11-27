#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;
layout (location = 2) in float aSize;

uniform mat4 projection;
uniform mat4 view;

out vec3 particleColor;
out float particleSize;

void main()
{
    particleColor = aColor;
    particleSize = aSize;
    gl_Position = projection * view * vec4(aPos, 1.0);
    gl_PointSize = aSize * 10.0; // 根据粒子大小调整点的大小
}