#include "ParticleSystem.hpp"
#include <iostream>
#include <cmath>

ParticleSystem::ParticleSystem(unsigned int maxParticles) 
    : maxParticles(maxParticles), activeParticles(0), 
      particleShaderID(0),  // 初始化为0
      rng(std::random_device{}()), 
      uniDist(-1.0f, 1.0f), 
      colorDist(0.0f, 1.0f), 
      normalDist(0.0f, 1.0f) {
    particles.resize(maxParticles);
    init();
}

ParticleSystem::~ParticleSystem() {
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
}

void ParticleSystem::init() {
    // 初始化所有粒子为非活跃状态
    for (auto& particle : particles) {
        particle.active = false;
        particle.type = ParticleType::Explosion; // 默认类型
    }
    
    // 初始化着色器ID为0，将在initRenderData中创建
    particleShaderID = 0;
}

void ParticleSystem::initRenderData() {
    // 创建VAO和VBO用于粒子点渲染
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    
    // 设置顶点属性指针（每个粒子只需要位置、颜色和生命值）
    glBufferData(GL_ARRAY_BUFFER, maxParticles * sizeof(Particle), NULL, GL_DYNAMIC_DRAW);
    
    // 位置属性
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Particle), (void*)0);
    
    // 颜色属性
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Particle), (void*)offsetof(Particle, color));
    
    // 生命值属性
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Particle), (void*)offsetof(Particle, life));
    
    glBindVertexArray(0);
    
    // 创建着色器 - 现在是在OpenGL上下文存在时
    if (particleShaderID == 0) { // 确保只创建一次
        const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;
layout (location = 2) in float aLife;

uniform mat4 projection;
uniform mat4 view;
uniform float particleSize;

out vec3 particleColor;
out float life;

void main()
{
    particleColor = aColor;
    life = aLife;
    
    gl_Position = projection * view * vec4(aPos, 1.0);
    gl_PointSize = particleSize * 10.0;
}
)";

        const char* fragmentShaderSource = R"(
#version 330 core
in vec3 particleColor;
in float life;

out vec4 FragColor;

void main()
{
    // 创建圆形粒子
    vec2 coord = gl_PointCoord - vec2(0.5, 0.5);
    float distance = length(coord);
    
    if (distance > 0.5) {
        discard;
    }
    
    float alpha = 1.0 - smoothstep(0.4, 0.5, distance);
    FragColor = vec4(particleColor, alpha);
}
)";

        // 编译着色器
        unsigned int vertex, fragment;
        
        // 顶点着色器
        vertex = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertex, 1, &vertexShaderSource, NULL);
        glCompileShader(vertex);
        
        // 检查编译错误
        int success;
        char infoLog[512];
        glGetShaderiv(vertex, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(vertex, 512, NULL, infoLog);
            std::cout << "顶点着色器编译失败: " << infoLog << std::endl;
        }
        
        // 片段着色器
        fragment = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragment, 1, &fragmentShaderSource, NULL);
        glCompileShader(fragment);
        
        // 检查编译错误
        glGetShaderiv(fragment, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(fragment, 512, NULL, infoLog);
            std::cout << "片段着色器编译失败: " << infoLog << std::endl;
        }
        
        // 创建着色器程序
        unsigned int shaderProgram = glCreateProgram();
        glAttachShader(shaderProgram, vertex);
        glAttachShader(shaderProgram, fragment);
        glLinkProgram(shaderProgram);
        
        // 检查链接错误
        glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
            std::cout << "着色器程序链接失败: " << infoLog << std::endl;
        }
        
        // 设置粒子着色器ID
        particleShaderID = shaderProgram;
        
        // 删除着色器对象
        glDeleteShader(vertex);
        glDeleteShader(fragment);
    }
}



void ParticleSystem::update(float deltaTime) {
    activeParticles = 0; // 重新计算活跃粒子数量
    
    for (auto& particle : particles) {
        if (particle.active) {
            // 存储旧位置用于尾迹效果
            glm::vec3 oldPosition = particle.position;
            
            // 根据粒子类型处理不同的行为
            if (particle.type == ParticleType::Rocket) {
                // 检查火箭是否到达最大高度并爆炸
                if (particle.velocity.y <= 0.0f) { // 当上升速度变为0或负值时，认为到达最高点
                    // 创建爆炸效果
                    createExplosion(particle.position, FireworkType::Basic, particle.color);
                    particle.active = false; // 火箭粒子失效
                    continue; // 跳过更新此粒子
                }
                
                // 为火箭粒子创建尾迹 - 每帧都创建一些尾迹粒子
                if (uniDist(rng) > 0.3f) { // 提高尾迹生成频率
                    createTrail(particle.position, particle.color * 0.8f);
                }
            }
            
            updateParticle(particle, deltaTime);
            
            if (particle.active) { // 如果粒子仍然活跃
                activeParticles++;
            }
        }
    }
}

void ParticleSystem::updateParticle(Particle& particle, float deltaTime) {
    // 更新生命值
    particle.life -= deltaTime;
    
    if (particle.life <= 0.0f) {
        particle.active = false;
        return;
    }
    
    // 应用重力
    const float gravity = -9.8f;
    particle.velocity.y += gravity * deltaTime;
    
    // 应用空气阻力
    const float drag = 0.95f;
    particle.velocity *= drag;
    
    // 更新位置
    particle.position += particle.velocity * deltaTime;
    
    // 如果粒子位置太低，移除它
    if (particle.position.y < -10.0f) {
        particle.active = false;
    }
}

void ParticleSystem::render(Shader& shader, const glm::mat4& view, const glm::mat4& projection) {
    // 只有在有活跃粒子时才渲染
    if (activeParticles == 0) return;
    
    // 绑定粒子着色器（使用内部ID）
    glUseProgram(particleShaderID);
    
    // 设置uniforms
    glUniformMatrix4fv(glGetUniformLocation(particleShaderID, "view"), 1, GL_FALSE, &view[0][0]);
    glUniformMatrix4fv(glGetUniformLocation(particleShaderID, "projection"), 1, GL_FALSE, &projection[0][0]);
    glUniform1f(glGetUniformLocation(particleShaderID, "particleSize"), 1.0f);
    
    // 绑定VAO
    glBindVertexArray(VAO);
    
    // 更新VBO数据 - 只更新活跃的粒子
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, maxParticles * sizeof(Particle), particles.data(), GL_DYNAMIC_DRAW);
    
    // 启用点精灵渲染
    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE); // 禁用深度写入，允许粒子正确混合
    
    // 绘制所有粒子
    glDrawArrays(GL_POINTS, 0, maxParticles);
    
    // 恢复状态
    glDepthMask(GL_TRUE); // 重新启用深度写入
    glDisable(GL_PROGRAM_POINT_SIZE);
    glDisable(GL_BLEND);
    
    glBindVertexArray(0);
}

int ParticleSystem::getFreeParticle() {
    for (unsigned int i = 0; i < maxParticles; i++) {
        if (!particles[i].active) {
            return i;
        }
    }
    return -1; // 没有空闲粒子
}

void ParticleSystem::launchFirework(const glm::vec3& startPos, FireworkType type, const glm::vec3& color) {
    int particleIndex = getFreeParticle();
    if (particleIndex == -1) return; // 没有可用粒子
    
    Particle& rocket = particles[particleIndex];
    rocket.position = startPos;
    rocket.velocity = glm::vec3(uniDist(rng) * 0.3f, 15.0f, uniDist(rng) * 0.3f); // 提高向上初速度
    rocket.color = color;
    rocket.life = 8.0f; // 延长生命周期，让火箭飞得更高
    rocket.maxLife = 8.0f;
    rocket.size = 0.3f;
    rocket.active = true;
    rocket.type = ParticleType::Rocket; // 设置为火箭类型
    
    activeParticles++;
}

void ParticleSystem::createExplosion(const glm::vec3& position, FireworkType type, const glm::vec3& color) {
    const int explosionParticleCount = 200; // 每次爆炸的粒子数
    
    for (int i = 0; i < explosionParticleCount; i++) {
        int particleIndex = getFreeParticle();
        if (particleIndex == -1) break; // 没有更多可用粒子
        
        Particle& explosionParticle = particles[particleIndex];
        
        // 生成随机方向
        glm::vec3 direction(
            uniDist(rng),
            uniDist(rng),
            uniDist(rng)
        );
        direction = glm::normalize(direction);
        
        // 根据烟花类型调整特效
        float speed = 0.0f;
        glm::vec3 particleColor = color;
        
        switch (type) {
            case FireworkType::Basic:
                speed = 15.0f + uniDist(rng) * 5.0f;
                break;
            case FireworkType::MultiStage:
                speed = 12.0f + uniDist(rng) * 8.0f;
                // 多级烟花：有一定概率生成新的烟花
                if (uniDist(rng) > 0.7f) {
                    glm::vec3 subPos = position + direction * 2.0f;
                    FireworkType subType = static_cast<FireworkType>(static_cast<int>(uniDist(rng) * 3));
                    glm::vec3 subColor(
                        colorDist(rng),
                        colorDist(rng),
                        colorDist(rng)
                    );
                    createExplosion(subPos, subType, subColor);
                }
                break;
            case FireworkType::Ring:
                // 环形烟花：让粒子更多地沿着水平方向扩散
                direction.y = direction.y * 0.3f; // 减小Y方向分量
                direction = glm::normalize(direction);
                speed = 10.0f + uniDist(rng) * 3.0f;
                break;
            case FireworkType::Willson:
                // Wilson烟花效果：中心密集，边缘稀疏
                speed = 5.0f + uniDist(rng) * 20.0f;
                particleColor *= (0.7f + uniDist(rng) * 0.3f); // 随机调整亮度
                break;
        }
        
        explosionParticle.position = position;
        explosionParticle.velocity = direction * speed;
        explosionParticle.color = particleColor;
        explosionParticle.life = 1.0f;
        explosionParticle.maxLife = 2.0f + uniDist(rng) * 2.0f; // 爆炸粒子生命周期
        explosionParticle.size = 1.0f;
        explosionParticle.active = true;
        
        activeParticles++;
    }
}

void ParticleSystem::createTrail(const glm::vec3& position, const glm::vec3& color) {
    // 创建尾迹粒子
    const int trailParticleCount = 5;
    
    for (int i = 0; i < trailParticleCount; i++) {
        int particleIndex = getFreeParticle();
        if (particleIndex == -1) break; // 没有更多可用粒子
        
        Particle& trailParticle = particles[particleIndex];
        
        // 在当前位置附近随机分布
        glm::vec3 offset(
            uniDist(rng) * 0.2f,
            uniDist(rng) * 0.2f,
            uniDist(rng) * 0.2f
        );
        
        trailParticle.position = position + offset;
        trailParticle.velocity = glm::vec3(uniDist(rng) * 2.0f, uniDist(rng) * 2.0f, uniDist(rng) * 2.0f);
        trailParticle.color = color * 0.7f; // 尾迹颜色较暗
        trailParticle.life = 1.0f;
        trailParticle.maxLife = 0.5f + uniDist(rng) * 0.5f; // 尾迹生命周期较短
        trailParticle.size = 0.5f;
        trailParticle.active = true;
        
        activeParticles++;
    }
}