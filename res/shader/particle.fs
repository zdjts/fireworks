#version 330 core
out vec4 FragColor;

in vec3 particleColor;
in float particleSize;

void main()
{
    // 创建圆形粒子，而不是方形点
    vec2 coord = gl_PointCoord - vec2(0.5, 0.5);
    float distance = length(coord);
    
    // 如果距离中心超过半径，则丢弃这个片段
    if (distance > 0.5) {
        discard;
    }
    
    // 计算透明度，使粒子边缘更柔和
    float alpha = 1.0 - smoothstep(0.4, 0.5, distance);
    
    FragColor = vec4(particleColor, alpha);
}