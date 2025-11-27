#include "ParticleSystem.hpp"
#include <iostream>
#include <cmath>

ParticleSystem::ParticleSystem(unsigned int maxParticles) 
    : maxParticles(maxParticles), activeParticles(0), 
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
    glDeleteVertexArrays(1, &quadVAO);
    glDeleteBuffers(1, &quadVBO);
}

void ParticleSystem::init() {
    // 初始化粒子数据
    for (auto& particle : particles) {
        particle.active = false;
    }
    
    // 初始化渲染数据
    initRenderData();
    
    // 尝试加载粒子着色器
    try {
        particleShader = Shader("res/shader/particle.vs", "res/shader/particle.fs");
    } catch (...) {
        // 如果着色器文件不存在，使用默认的简单着色器代码
        const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;
layout (location = 2) in float aSize;

uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;

out vec3 particleColor;
out float particleSize;

void main()
{
    particleColor = aColor;
    particleSize = aSize;
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    gl_PointSize = aSize * 2.0;
}
)";

        const char* fragmentShaderSource = R"(
#version 330 core
out vec4 FragColor;

in vec3 particleColor;
in float particleSize;

void main()
{
    FragColor = vec4(particleColor, 1.0);
}
)";

        // 编译着色器
        unsigned int vertex, fragment;
        vertex = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertex, 1, &vertexShaderSource, NULL);
        glCompileShader(vertex);
        
        fragment = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragment, 1, &fragmentShaderSource, NULL);
        glCompileShader(fragment);
        
        particleShader.ID = glCreateProgram();
        glAttachShader(particleShader.ID, vertex);
        glAttachShader(particleShader.ID, fragment);
        glLinkProgram(particleShader.ID);
        
        glDeleteShader(vertex);
        glDeleteShader(fragment);
    }
}

void ParticleSystem::initRenderData() {
    // 创建VAO和VBO用于粒子点渲染
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    
    // 绑定VBO
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, maxParticles * sizeof(Particle), NULL, GL_STREAM_DRAW);
    
    // 设置顶点属性指针
    // 位置属性
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Particle), (void*)0);
    
    // 颜色属性
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Particle), (void*)offsetof(Particle, color));
    
    // 大小属性
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Particle), (void*)offsetof(Particle, size));
    
    glBindVertexArray(0);
    
    // 创建用于四边形 billboard 的VAO和VBO
    float quadVertices[] = {
        // 位置      // 纹理坐标
        -0.5f, -0.5f, 0.0f, 0.0f, 0.0f,
         0.5f, -0.5f, 0.0f, 1.0f, 0.0f,
         0.5f,  0.5f, 0.0f, 1.0f, 1.0f,
        -0.5f,  0.5f, 0.0f, 0.0f, 1.0f
    };
    
    glGenVertexArrays(1, &quadVAO);
    glGenBuffers(1, &quadVBO);
    
    glBindVertexArray(quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
    
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    
    glBindVertexArray(0);
}

void ParticleSystem::update(float deltaTime) {
    activeParticles = 0;
    
    for (auto& particle : particles) {
        if (particle.active) {
            updateParticle(particle, deltaTime);
            if (particle.life <= 0.0f) {
                particle.active = false;
            } else {
                activeParticles++;
            }
        }
    }
}

void ParticleSystem::updateParticle(Particle& particle, float deltaTime) {
    // 应用重力
    const float gravity = -9.8f;
    particle.velocity.y += gravity * deltaTime;
    
    // 更新位置
    particle.position += particle.velocity * deltaTime;
    
    // 应用空气阻力（速度衰减）
    const float drag = 0.98f;
    particle.velocity *= drag;
    
    // 减少生命值
    particle.life -= deltaTime;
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
    int index = getFreeParticle();
    if (index == -1) return;

    Particle& particle = particles[index];
    particle.position = startPos;
    particle.color = color;
    particle.life = 3.0f; // 火箭阶段的生命周期
    particle.maxLife = 3.0f;
    particle.size = 0.1f;
    particle.active = true;
    
    // 设置火箭的初始速度（向上）
    particle.velocity = glm::vec3(
        uniDist(rng) * 0.5f,  // X方向小随机
        8.0f + uniDist(rng) * 2.0f,  // Y方向主要向上
        uniDist(rng) * 0.5f   // Z方向小随机
    );
    
    // 标记这是火箭粒子
    particle.maxLife = 3.0f;  // 火箭上升时间
}

void ParticleSystem::createExplosion(const glm::vec3& position, FireworkType type, const glm::vec3& baseColor) {
    int particleCount = 0;
    
    switch (type) {
        case FireworkType::Basic:
            particleCount = 150;
            break;
        case FireworkType::MultiStage:
            particleCount = 200;
            break;
        case FireworkType::Ring:
            particleCount = 180;
            break;
        case FireworkType::Willson:
            particleCount = 250;
            break;
    }
    
    for (int i = 0; i < particleCount; i++) {
        int index = getFreeParticle();
        if (index == -1) break;
        
        Particle& particle = particles[index];
        particle.position = position;
        particle.life = 2.0f + uniDist(rng) * 1.0f;  // 爆炸粒子生命周期
        particle.maxLife = particle.life;
        particle.size = 0.05f + uniDist(rng) * 0.03f;
        particle.active = true;
        
        // 根据烟花类型生成不同的爆炸模式
        glm::vec3 velocity;
        switch (type) {
            case FireworkType::Ring:
                // 环形爆炸模式
                {
                    float angle = (float)i / particleCount * 3.14159f * 2.0f;
                    float radius = 8.0f + uniDist(rng) * 2.0f;
                    velocity = glm::vec3(
                        cos(angle) * radius,
                        sin(angle * 0.5f) * 2.0f,  // 垂直方向速度较小，形成环形
                        sin(angle) * radius
                    );
                }
                break;
            case FireworkType::Willson:
                // Wilson效果（更复杂的模式）
                {
                    float theta = uniDist(rng) * 3.14159f * 2.0f;
                    float phi = uniDist(rng) * 3.14159f;
                    float radius = 6.0f + uniDist(rng) * 3.0f;
                    
                    velocity = glm::vec3(
                        cos(theta) * sin(phi) * radius,
                        cos(phi) * radius,
                        sin(theta) * sin(phi) * radius
                    );
                    
                    // 添加一些特殊的轨迹变化
                    if (i % 5 == 0) {
                        particle.life *= 1.5f;  // 部分粒子持续更长时间
                        particle.size *= 1.5f;
                    }
                }
                break;
            default:
                // 基础球形爆炸
                velocity = glm::vec3(
                    uniDist(rng) * 10.0f,
                    uniDist(rng) * 10.0f,
                    uniDist(rng) * 10.0f
                );
                break;
        }
        
        particle.velocity = velocity;
        
        // 为每个粒子设置颜色（可以有变化）
        if (type == FireworkType::MultiStage) {
            // 多级烟花：不同颜色的粒子
            float r = colorDist(rng);
            float g = colorDist(rng);
            float b = colorDist(rng);
            particle.color = glm::vec3(r, g, b);
        } else {
            // 基于基本颜色，添加一些变化
            glm::vec3 colorVariation = glm::vec3(
                baseColor.r + (uniDist(rng) * 0.3f),
                baseColor.g + (uniDist(rng) * 0.3f),
                baseColor.b + (uniDist(rng) * 0.3f)
            );
            // 确保颜色值在有效范围内
            colorVariation.r = std::max(0.0f, std::min(1.0f, colorVariation.r));
            colorVariation.g = std::max(0.0f, std::min(1.0f, colorVariation.g));
            colorVariation.b = std::max(0.0f, std::min(1.0f, colorVariation.b));
            particle.color = colorVariation;
        }
    }
}

void ParticleSystem::createTrail(const glm::vec3& position, const glm::vec3& color) {
    // 创建火箭尾迹粒子
    for (int i = 0; i < 3; i++) {
        int index = getFreeParticle();
        if (index == -1) break;
        
        Particle& particle = particles[index];
        particle.position = position + glm::vec3(
            uniDist(rng) * 0.1f,
            uniDist(rng) * 0.1f,
            uniDist(rng) * 0.1f
        );
        particle.color = color * 0.7f;  // 尾迹颜色稍暗
        particle.life = 0.5f + uniDist(rng) * 0.3f;
        particle.maxLife = particle.life;
        particle.size = 0.03f + uniDist(rng) * 0.02f;
        particle.active = true;
        particle.velocity = glm::vec3(
            uniDist(rng) * 2.0f,
            uniDist(rng) * 2.0f,
            uniDist(rng) * 2.0f
        ) * 0.5f;  // 尾迹粒子速度较慢
    }
}

void ParticleSystem::render(Shader& shader, const glm::mat4& view, const glm::mat4& projection) {
    // 更新VBO数据
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, maxParticles * sizeof(Particle), NULL, GL_STREAM_DRAW);
    
    // 只上传活跃粒子的数据
    std::vector<Particle> activeParticleData;
    for (const auto& p : particles) {
        if (p.active) {
            activeParticleData.push_back(p);
        }
    }
    
    if (!activeParticleData.empty()) {
        glBufferSubData(GL_ARRAY_BUFFER, 0, activeParticleData.size() * sizeof(Particle), activeParticleData.data());
        
        // 启用点精灵渲染
        glEnable(GL_PROGRAM_POINT_SIZE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        
        // 使用粒子着色器
        particleShader.use();
        particleShader.setMat4("view", view);
        particleShader.setMat4("projection", projection);
        particleShader.setMat4("model", glm::mat4(1.0f));
        
        glBindVertexArray(VAO);
        glDrawArrays(GL_POINTS, 0, activeParticleData.size());
        glBindVertexArray(0);
        
        glDisable(GL_PROGRAM_POINT_SIZE);
        glDisable(GL_BLEND);
    }
}