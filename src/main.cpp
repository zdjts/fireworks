// clang-format off
#include <cstddef>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <random>
#include <algorithm>

// GLM 数学库
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

// 包含我们自定的类
#include "Shader.hpp"
#include "Camera.hpp" // 使用 .hpp 保持一致 (或 .h，取决于你的命名)
#include "ParticleSystem.hpp" // 包含粒子系统类

// ---------------------------------------------------
// [重要] 把它放在所有 include 的最前面
// 这会告诉 stb_image.h 在这里实现它的函数
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
// ---------------------------------------------------
// clang-format on

// 函数声明
void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void mouse_callback(GLFWwindow *window, double xposIn, double yposIn);
void scroll_callback(GLFWwindow *window, double xoffset, double yoffset);
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);
void processInput(GLFWwindow *window);
void renderGround();
void setupGround();
void setupSpawnPointMarker();
void renderSpawnPoints();
void addSpawnPoint(float x, float z);
void removeLastSpawnPoint();
void setupSkybox();
void renderSkybox();

// 全局变量
unsigned int SCR_WIDTH = 800;
unsigned int SCR_HEIGHT = 600;
Camera camera(glm::vec3(0.0f, 3.0f, 10.0f)); // 设置更合适的摄像机高度
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// [新增] 粒子系统
ParticleSystem particleSystem(5000); // 最多5000个粒子



// 烟花位置标记相关
std::vector<glm::vec3> fireworkSpawnPoints;
unsigned int spawnPointVAO, spawnPointVBO;
unsigned int spawnPointShaderProgram;
bool spawnPointsInitialized = false;

// 地面渲染相关
unsigned int groundVAO, groundVBO;
unsigned int groundShaderProgram; // 地面着色器程序ID
bool groundInitialized = false;

// 天空盒渲染相关
unsigned int skyboxVAO, skyboxVBO;
unsigned int skyboxTextureID;
unsigned int skyboxShaderProgram; // 天空盒着色器程序ID
bool skyboxInitialized = false;

int main() {
  // ----------------------------------------------
  // 1. & 2. & 3. (GLFW, GLAD, Callbacks, GL State)
  // ----------------------------------------------
  if (!glfwInit())
    return -1;
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  GLFWwindow *window =
      glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Firework Simulation", NULL, NULL);
  if (!window) {
    glfwTerminate();
    return -1;
  }
  glfwMakeContextCurrent(window);
  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
    return -1;
  }

  glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
  glfwSetCursorPosCallback(window, mouse_callback);
  glfwSetScrollCallback(window, scroll_callback);
  glfwSetMouseButtonCallback(window, mouse_button_callback);
  glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

  glEnable(GL_DEPTH_TEST);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  // [初始化代码结束]
  
  // [初始化粒子系统渲染数据]
  particleSystem.initRenderData();
  
  // [初始化地面]
  setupGround();
  
  // [初始化烟花生成点标记]
  setupSpawnPointMarker();
  
  // [初始化天空盒]
  setupSkybox();
  
  // 添加默认的烟花生成点在原点
  addSpawnPoint(0.0f, 0.0f);

  // 烟花发射计时器
  float lastFireworkTime = 0.0f;
  float fireworkInterval = 2.0f; // 每2秒发射一次烟花

  while (!glfwWindowShouldClose(window)) {
    // ----- DeltaTime 计算 -----
    float currentFrame = static_cast<float>(glfwGetTime());
    deltaTime = currentFrame - lastFrame;
    lastFrame = currentFrame;

    // ----- 输入处理 -----
    processInput(window);

    // -----------------------------------------------------------------
    // 渲染循环
    // -----------------------------------------------------------------

    // 清除缓冲区 - 不再需要设置背景色，因为有天空盒
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // 设置投影和视图矩阵
    glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom),
                         (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
    glm::mat4 view = camera.GetViewMatrix();

    // 渲染天空盒（在其他物体之前，这样它总是显示在后面）
    renderSkybox();
    
    // 渲染地面
    renderGround();
    
    // 渲染烟花生成点标记
    renderSpawnPoints();

    // 更新粒子系统
    particleSystem.update(deltaTime);
    
    // 发射烟花（如果时间到了，并且有设置的生成点）
    if (currentFrame - lastFireworkTime >= fireworkInterval && !fireworkSpawnPoints.empty()) {
        // 随机生成烟花颜色
        float r = ((float)rand() / RAND_MAX);
        float g = ((float)rand() / RAND_MAX);
        float b = ((float)rand() / RAND_MAX);
        glm::vec3 color(r, g, b);
        
        // 从烟花生成点列表中随机选择一个点
        int randomIndex = rand() % fireworkSpawnPoints.size();
        glm::vec3 startPos = fireworkSpawnPoints[randomIndex];
        
        // 随机选择烟花类型
        FireworkType type = static_cast<FireworkType>(rand() % 4);
        particleSystem.launchFirework(startPos, type, color);
        
        lastFireworkTime = currentFrame;
    }
    
    // 渲染粒子系统
    particleSystem.render(view, projection);  // 使用ParticleSystem内部的着色器

    // ----- 交换缓冲区 -----
    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  // 7. 清理
  glfwTerminate();
  return 0;
}

// ---------------------------------------------------
// [函数实现]
// ---------------------------------------------------

void processInput(GLFWwindow *window) {
  if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    glfwSetWindowShouldClose(window, true);
  if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    camera.ProcessKeyboard(FORWARD, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    camera.ProcessKeyboard(BACKWARD, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    camera.ProcessKeyboard(LEFT, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    camera.ProcessKeyboard(RIGHT, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
    camera.ProcessKeyboard(UP, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
    camera.ProcessKeyboard(DOWN, deltaTime);
    
  // 添加烟花发射功能（在最近的生成点发射）
  if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS && !fireworkSpawnPoints.empty()) {
      // 随机生成烟花颜色
      float r = ((float)rand() / RAND_MAX);
      float g = ((float)rand() / RAND_MAX);
      float b = ((float)rand() / RAND_MAX);
      glm::vec3 color(r, g, b);
      
      // 从烟花生成点列表中随机选择一个点
      int randomIndex = rand() % fireworkSpawnPoints.size();
      glm::vec3 startPos = fireworkSpawnPoints[randomIndex];
      
      particleSystem.launchFirework(startPos, FireworkType::Basic, color);
  }
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height) {
  glViewport(0, 0, width, height);
  SCR_WIDTH = width;
  SCR_HEIGHT = height;
}

void mouse_callback(GLFWwindow *window, double xposIn, double yposIn) {
  float xpos = static_cast<float>(xposIn);
  float ypos = static_cast<float>(yposIn);
  if (firstMouse) {
    lastX = xpos;
    lastY = ypos;
    firstMouse = false;
  }
  float xoffset = xpos - lastX;
  float yoffset = lastY - ypos;
  lastX = xpos;
  lastY = ypos;
  camera.ProcessMouseMovement(xoffset, yoffset);
}

void scroll_callback(GLFWwindow *window, double xoffset, double yoffset) {
  camera.ProcessMouseScroll(static_cast<float>(yoffset));
}

// 设置地面网格
void setupGround() {
    if (groundInitialized) return;
    
    // 编译地面着色器
    const char* groundVertexShaderSource = R"(
        #version 330 core
        layout (location = 0) in vec3 aPos;

        uniform mat4 projection;
        uniform mat4 view;
        uniform mat4 model;

        void main()
        {
            gl_Position = projection * view * model * vec4(aPos, 1.0);
        }
    )";

    const char* groundFragmentShaderSource = R"(
        #version 330 core
        out vec4 FragColor;

        void main()
        {
            // 使用深灰色表示地面，更符合夜空场景
            FragColor = vec4(0.1f, 0.1f, 0.1f, 1.0f);
        }
    )";

    // 编译着色器
    unsigned int vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &groundVertexShaderSource, NULL);
    glCompileShader(vertex);
    
    unsigned int fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &groundFragmentShaderSource, NULL);
    glCompileShader(fragment);
    
    groundShaderProgram = glCreateProgram();
    glAttachShader(groundShaderProgram, vertex);
    glAttachShader(groundShaderProgram, fragment);
    glLinkProgram(groundShaderProgram);
    
    // 清除着色器对象
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    
    // 定义地面的顶点数据（一个大的平面）
    float groundVertices[] = {
        // 位置X      位置Z      位置Y (Y=0表示地面)
        -50.0f,  0.0f, -50.0f,
         50.0f,  0.0f, -50.0f,
         50.0f,  0.0f,  50.0f,
        -50.0f,  0.0f,  50.0f
    };
    
    unsigned int indices[] = {
        0, 1, 2,
        2, 3, 0
    };
    
    glGenVertexArrays(1, &groundVAO);
    glGenBuffers(1, &groundVBO);
    
    glBindVertexArray(groundVAO);
    
    glBindBuffer(GL_ARRAY_BUFFER, groundVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(groundVertices), groundVertices, GL_STATIC_DRAW);
    
    // 位置属性
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    glBindVertexArray(0);
    
    groundInitialized = true;
}

// 渲染地面
void renderGround() {
    if (!groundInitialized) return;
    
    // 使用地面着色器
    glUseProgram(groundShaderProgram);
    
    // 设置变换矩阵
    glm::mat4 model = glm::mat4(1.0f);
    glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom),
                         (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
    glm::mat4 view = camera.GetViewMatrix();
    
    unsigned int modelLoc = glGetUniformLocation(groundShaderProgram, "model");
    unsigned int viewLoc = glGetUniformLocation(groundShaderProgram, "view");
    unsigned int projLoc = glGetUniformLocation(groundShaderProgram, "projection");
    
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &model[0][0]);
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, &view[0][0]);
    glUniformMatrix4fv(projLoc, 1, GL_FALSE, &projection[0][0]);
    
    // 绘制地面
    glBindVertexArray(groundVAO);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);  // 使用_TRIANGLE_FAN绘制四边形
    glBindVertexArray(0);
}

// 设置烟花生成点标记
void setupSpawnPointMarker() {
    if (spawnPointsInitialized) return;
    
    // 编译烟花生成点标记着色器
    const char* spawnPointVertexShaderSource = R"(
        #version 330 core
        layout (location = 0) in vec3 aPos;

        uniform mat4 projection;
        uniform mat4 view;
        uniform mat4 model;

        void main()
        {
            gl_Position = projection * view * model * vec4(aPos, 1.0);
        }
    )";

    const char* spawnPointFragmentShaderSource = R"(
        #version 330 core
        out vec4 FragColor;

        void main()
        {
            // 使用红色表示烟花生成点
            FragColor = vec4(1.0f, 0.0f, 0.0f, 0.6f);  // 半透明红色
        }
    )";

    // 编译着色器
    unsigned int vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &spawnPointVertexShaderSource, NULL);
    glCompileShader(vertex);
    
    unsigned int fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &spawnPointFragmentShaderSource, NULL);
    glCompileShader(fragment);
    
    spawnPointShaderProgram = glCreateProgram();
    glAttachShader(spawnPointShaderProgram, vertex);
    glAttachShader(spawnPointShaderProgram, fragment);
    glLinkProgram(spawnPointShaderProgram);
    
    // 清除着色器对象
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    
    // 创建立方体顶点数据（简化为一个平面标记）
    float vertices[] = {
        // 底面
        -0.3f, 0.01f, -0.3f,
         0.3f, 0.01f, -0.3f,
         0.3f, 0.01f,  0.3f,
        -0.3f, 0.01f,  0.3f,
    };
    
    glGenVertexArrays(1, &spawnPointVAO);
    glGenBuffers(1, &spawnPointVBO);
    
    glBindVertexArray(spawnPointVAO);
    
    glBindBuffer(GL_ARRAY_BUFFER, spawnPointVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    
    // 位置属性
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    glBindVertexArray(0);
    
    spawnPointsInitialized = true;
}

// 渲染烟花生成点
void renderSpawnPoints() {
    if (!spawnPointsInitialized || fireworkSpawnPoints.empty()) return;
    
    glUseProgram(spawnPointShaderProgram);
    
    glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom),
                         (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
    glm::mat4 view = camera.GetViewMatrix();
    
    unsigned int viewLoc = glGetUniformLocation(spawnPointShaderProgram, "view");
    unsigned int projLoc = glGetUniformLocation(spawnPointShaderProgram, "projection");
    
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, &view[0][0]);
    glUniformMatrix4fv(projLoc, 1, GL_FALSE, &projection[0][0]);
    
    glBindVertexArray(spawnPointVAO);
    
    // 为每个烟花生成点绘制标记
    for (const auto& pos : fireworkSpawnPoints) {
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, pos);
        unsigned int modelLoc = glGetUniformLocation(spawnPointShaderProgram, "model");
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &model[0][0]);
        
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    }
    
    glBindVertexArray(0);
}

// 添加烟花生成点
void addSpawnPoint(float x, float z) {
    glm::vec3 newPoint(x, 0.0f, z); // Y坐标为0（地面）
    fireworkSpawnPoints.push_back(newPoint);
}

// 删除最后一个烟花生成点
void removeLastSpawnPoint() {
    if (!fireworkSpawnPoints.empty()) {
        fireworkSpawnPoints.pop_back();
    }
}

// 鼠标按钮回调函数
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (action == GLFW_PRESS) {
        if (button == GLFW_MOUSE_BUTTON_LEFT) {
            // 左键：添加烟花生成点（在一定范围内随机位置）
            float randX = ((float)rand() / RAND_MAX * 12.0f - 6.0f);  // 限制在-6到+6之间
            float randZ = ((float)rand() / RAND_MAX * 12.0f - 6.0f);  // 限制在-6到+6之间
            addSpawnPoint(randX, randZ);
        }
        else if (button == GLFW_MOUSE_BUTTON_RIGHT) {
            // 右键：删除最后一个烟花生成点
            removeLastSpawnPoint();
        }
    }
}

// 设置天空盒
void setupSkybox() {
    if (skyboxInitialized) return;
    
    // 编译天空盒着色器
    const char* skyboxVertexShaderSource = R"(
        #version 330 core
        layout (location = 0) in vec3 aPos;

        out vec3 TexCoords;

        uniform mat4 projection;
        uniform mat4 view;

        void main()
        {
            TexCoords = aPos;
            vec4 pos = projection * view * vec4(aPos, 1.0);
            gl_Position = pos.xyww;  // 将w分量复制到z分量，使天空盒始终在远平面上
        }
    )";

    const char* skyboxFragmentShaderSource = R"(
        #version 330 core
        out vec4 FragColor;
        
        in vec3 TexCoords;
        
        uniform samplerCube skybox;

        void main()
        {    
            FragColor = texture(skybox, TexCoords);
        }
    )";

    // 编译着色器
    unsigned int vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &skyboxVertexShaderSource, NULL);
    glCompileShader(vertex);
    
    unsigned int fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &skyboxFragmentShaderSource, NULL);
    glCompileShader(fragment);
    
    skyboxShaderProgram = glCreateProgram();
    glAttachShader(skyboxShaderProgram, vertex);
    glAttachShader(skyboxShaderProgram, fragment);
    glLinkProgram(skyboxShaderProgram);
    
    // 清除着色器对象
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    
    // 创建天空盒顶点数据（单位立方体）
    float skyboxVertices[] = {
        // 坐标
        -1.0f,  1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,

         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,

        -1.0f,  1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,
         1.0f, -1.0f,  1.0f
    };
    
    glGenVertexArrays(1, &skyboxVAO);
    glGenBuffers(1, &skyboxVBO);
    
    glBindVertexArray(skyboxVAO);
    glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glBindVertexArray(0);
    
    // 加载天空盒纹理
    std::vector<std::string> faces = {
        "/home/zeng/Public/OpenGL/test/vendor/Powerlines/posx.jpg", // right
        "/home/zeng/Public/OpenGL/test/vendor/Powerlines/negx.jpg", // left
        "/home/zeng/Public/OpenGL/test/vendor/Powerlines/posy.jpg", // top
        "/home/zeng/Public/OpenGL/test/vendor/Powerlines/negy.jpg", // bottom
        "/home/zeng/Public/OpenGL/test/vendor/Powerlines/posz.jpg", // back
        "/home/zeng/Public/OpenGL/test/vendor/Powerlines/negz.jpg"  // front
    };
    
    glGenTextures(1, &skyboxTextureID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, skyboxTextureID);

    int width, height, nrChannels;
    for (unsigned int i = 0; i < faces.size(); i++) {
        unsigned char *data = stbi_load(faces[i].c_str(), &width, &height, &nrChannels, 0);
        if (data) {
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
            stbi_image_free(data);
        }
        else {
            std::cout << "天空盒纹理加载失败: " << faces[i] << std::endl;
        }
    }
    
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    
    skyboxInitialized = true;
}

// 渲染天空盒
void renderSkybox() {
    if (!skyboxInitialized) return;
    
    // 保存当前深度测试状态
    GLboolean depthEnabled;
    glGetBooleanv(GL_DEPTH_TEST, &depthEnabled);
    
    // 禁用深度写入，但保持深度测试
    glDepthMask(GL_FALSE);
    
    // 使用天空盒着色器
    glUseProgram(skyboxShaderProgram);
    
    // 设置视角矩阵（移除平移，只保留旋转）
    glm::mat4 view = glm::mat4(glm::mat3(camera.GetViewMatrix()));
    glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom),
                         (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
    
    unsigned int viewLoc = glGetUniformLocation(skyboxShaderProgram, "view");
    unsigned int projLoc = glGetUniformLocation(skyboxShaderProgram, "projection");
    
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, &view[0][0]);
    glUniformMatrix4fv(projLoc, 1, GL_FALSE, &projection[0][0]);
    
    // 绑定天空盒纹理
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, skyboxTextureID);
    unsigned int textureLoc = glGetUniformLocation(skyboxShaderProgram, "skybox");
    glUniform1i(textureLoc, 0);
    
    // 绘制天空盒
    glBindVertexArray(skyboxVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);
    
    // 恢复深度写入
    glDepthMask(GL_TRUE);
}