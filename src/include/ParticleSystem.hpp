#ifndef PARTICLE_SYSTEM_H
#define PARTICLE_SYSTEM_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <random>
#include <algorithm>

#include "Shader.hpp"

// 粒子类型枚举
enum class ParticleType {
    Rocket,      // 火箭上升阶段
    Explosion,   // 爆炸阶段
    Trail        // 尾迹粒子
};

// 粒子结构体
struct Particle {
    glm::vec3 position;
    glm::vec3 velocity;
    glm::vec3 color;
    float life;
    float maxLife;
    float size;
    bool active;
    ParticleType type;

    Particle() : position(0.0f), velocity(0.0f), color(1.0f), life(0.0f), maxLife(1.0f), size(1.0f), active(false), type(ParticleType::Explosion) {}
};

// 烟花类型枚举
enum class FireworkType {
    Basic,
    MultiStage,
    Ring,
    Willson
};

// 粒子系统类
class ParticleSystem {
public:
    // 构造函数
    ParticleSystem(unsigned int maxParticles = 10000);
    
    // 析构函数
    ~ParticleSystem();
    
    // 初始化粒子系统
    void init();
    
    // 初始化渲染数据（必须在OpenGL上下文创建后调用）
    void initRenderData();
    
    // 更新粒子系统
    void update(float deltaTime);
    
    // 渲染粒子系统
    void render(const glm::mat4& view, const glm::mat4& projection);
    
    // 发射烟花
    void launchFirework(const glm::vec3& startPos, FireworkType type = FireworkType::Basic, const glm::vec3& color = glm::vec3(1.0f, 1.0f, 0.0f));
    
    // 获取活跃粒子数量
    unsigned int getActiveParticleCount() const { return activeParticles; }

private:
    // 粒子数组
    std::vector<Particle> particles;
    unsigned int maxParticles;
    unsigned int activeParticles;
    
    // OpenGL资源
    unsigned int VAO, VBO;
    unsigned int quadVAO, quadVBO;
    unsigned int particleTexture; // 粒子纹理
    
    // 随机数生成器
    std::mt19937 rng;
    std::uniform_real_distribution<float> uniDist;
    std::uniform_real_distribution<float> colorDist;
    std::normal_distribution<float> normalDist;
    
    // 着色器ID
    unsigned int particleShaderID;
    
    // 初始化粒子纹理
    void initParticleTexture();
    
    // 更新单个粒子
    void updateParticle(Particle& particle, float deltaTime);
    
    // 获取一个空闲粒子
    int getFreeParticle();
    
    // 创建爆炸效果
    void createExplosion(const glm::vec3& position, FireworkType type, const glm::vec3& color);
    
    // 创建尾迹粒子
    void createTrail(const glm::vec3& position, const glm::vec3& color);
};

#endif // PARTICLE_SYSTEM_H