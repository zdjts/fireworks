#ifndef CAMERA_H
#define CAMERA_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// 为摄像机移动定义几个可能的选项
// (用于抽象，使其独立于窗口系统)
enum Camera_Movement : unsigned char {
  FORWARD,
  BACKWARD,
  LEFT,
  RIGHT,
  UP,
  DOWN
};

// 默认摄像机值
const float YAW = -90.0F;       // 偏航角，-90度使摄像机初始朝向 -Z 轴
const float PITCH = 0.0F;       // 俯仰角
const float SPEED = 2.5F;       // 移动速度
const float SENSITIVITY = 0.1F; // 鼠标灵敏度
const float ZOOM = 45.0F;       // 视野 (Field of View)

// 一个抽象的摄像机类，用于处理输入并计算相应的欧拉角、向量和矩阵
class Camera {
public:
  // 摄像机属性
  glm::vec3 Position;
  glm::vec3 Front;
  glm::vec3 Up;
  glm::vec3 Right;
  glm::vec3 WorldUp;
  // 欧拉角
  float Yaw;
  float Pitch;
  // 摄像机选项
  float MovementSpeed;
  float MouseSensitivity;
  float Zoom;

  // 构造函数 (使用向量)
  Camera(glm::vec3 position = glm::vec3(0.0F, 0.0F, 0.0F),
         glm::vec3 up = glm::vec3(0.0F, 1.0F, 0.0F), float yaw = YAW,
         float pitch = PITCH)
      : Front(glm::vec3(0.0F, 0.0F, -1.0F)), MovementSpeed(SPEED),
        MouseSensitivity(SENSITIVITY), Zoom(ZOOM) {
    Position = position;
    WorldUp = up;
    Yaw = yaw;
    Pitch = pitch;
    updateCameraVectors();
  }
  // 构造函数 (使用标量)
  Camera(float posX, float posY, float posZ, float upX, float upY, float upZ,
         float yaw, float pitch)
      : Front(glm::vec3(0.0F, 0.0F, -1.0F)), MovementSpeed(SPEED),
        MouseSensitivity(SENSITIVITY), Zoom(ZOOM) {
    Position = glm::vec3(posX, posY, posZ);
    WorldUp = glm::vec3(upX, upY, upZ);
    Yaw = yaw;
    Pitch = pitch;
    updateCameraVectors();
  }

  // 返回摄像机的“观察矩阵” (View Matrix)
  glm::mat4 GetViewMatrix() {
    return glm::lookAt(Position, Position + Front, Up);
  }

  // 处理从键盘接收的输入
  void ProcessKeyboard(Camera_Movement direction, float deltaTime) {
    float velocity = MovementSpeed * deltaTime;
    if (direction == FORWARD)
      Position += Front * velocity;
    if (direction == BACKWARD)
      Position -= Front * velocity;
    if (direction == LEFT)
      Position -= Right * velocity;
    if (direction == RIGHT)
      Position += Right * velocity;
    if (direction == UP)
      Position += WorldUp * velocity;
    if (direction == DOWN)
      Position -= WorldUp * velocity;
  }

  // 处理从鼠标输入系统接收的偏移量
  void ProcessMouseMovement(float xoffset, float yoffset,
                            GLboolean constrainPitch = true) {
    xoffset *= MouseSensitivity;
    yoffset *= MouseSensitivity;

    Yaw += xoffset;
    Pitch += yoffset;

    // 确保当俯仰角超出范围时，屏幕不会翻转
    if (constrainPitch) {
      if (Pitch > 89.0F)
        Pitch = 89.0F;
      if (Pitch < -89.0F)
        Pitch = -89.0F;
    }

    // 根据更新的欧拉角更新 Front, Right 和 Up 向量
    updateCameraVectors();
  }

  // 处理从鼠标滚轮事件接收的偏移量
  void ProcessMouseScroll(float yoffset) {
    Zoom -= (float)yoffset;
    if (Zoom < 1.0F)
      Zoom = 1.0F;
    if (Zoom > 45.0F) // 你可以按需调整最大 FoV
      Zoom = 45.0F;
  }

private:
  // 根据摄像机的（更新后的）欧拉角计算 Front 向量
  void updateCameraVectors() {
    // 计算新的 Front 向量
    glm::vec3 front;
    front.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
    front.y = sin(glm::radians(Pitch));
    front.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));
    Front = glm::normalize(front);
    // 重新计算 Right 和 Up 向量
    Right = glm::normalize(glm::cross(Front, WorldUp)); // 叉乘
    Up = glm::normalize(glm::cross(Right, Front));
  }
};
#endif
