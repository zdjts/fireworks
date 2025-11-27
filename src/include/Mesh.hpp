#ifndef MESH_H
#define MESH_H

#include "Shader.hpp"
#include "fwd.hpp"
#include <algorithm>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_access.hpp>
#include <iostream>
#include <string>
#include <vector>

struct Vertex {
  glm::vec3 Position;
  glm::vec3 Normal;
  glm::vec2 TexCoords;
};

struct Texture {
  unsigned int id;
  std::string type;
  std::string path;
};

class Mesh {
public:
  std::vector<Vertex> vertices;
  std::vector<unsigned int> indices;
  std::vector<Texture> textures;
  unsigned int VAO;

  /**
   * 构造函数，创建一个网格对象
   *
   * @param vertices 网格的顶点数据向量
   * @param indices 网格的索引数据向量，用于定义三角形面
   * @param textures 网格使用的纹理数据向量
   *
   * @throws std::bad_alloc 如果内存分配失败
   *
   * @note 调用setupMesh()来初始化网格的OpenGL缓冲区
   */
  Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices,
       std::vector<Texture> textures) {
    this->vertices = std::move(vertices);
    this->indices = std::move(indices);
    this->textures = std::move(textures);
    setupMesh();
  }

  /**
   * 渲染模型对象
   *
   * 将模型的纹理和材质属性绑定到着色器，并使用顶点数组对象绘制模型。
   * 此函数会遍历所有纹理贴图，根据纹理类型（漫反射或镜面反射）设置相应的着色器uniform变量，
   * 然后使用索引缓冲区绘制模型的三角形网格。
   *
   * @param shader 用于渲染的着色器对象引用
   *
   * @throws std::runtime_error 如果OpenGL操作失败或纹理绑定失败
   *
   * @note 此函数会激活纹理单元并绑定相应的纹理，最后将纹理单元重置为GL_TEXTURE0
   * @note 必须在调用此函数前确保VAO、VBO、EBO等缓冲区已正确初始化
   *
   * @see Shader::setInt()
   * @see glBindVertexArray()
   * @see glDrawElements()
   * @see glActiveTexture()
   * @see glBindTexture()
   */
  void Draw(Shader &shader) {
    unsigned int diffuseNr = 1;
    unsigned int specularNr = 1;
    for (int i = 0; i < textures.size(); ++i) {
      glActiveTexture(GL_TEXTURE0 + 1);
      std::string name = textures[i].type;

      std::string number;
      if (name == "texture_diffuse") {
        number = std::to_string(diffuseNr++);
      } else if (name == "texture_specular") {
        number = std::to_string(specularNr++);
      }
      shader.setInt(("material." + name + number).c_str(), i);
      glBindTexture(GL_TEXTURE_2D, textures[i].id);
    }

    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, static_cast<unsigned int>(indices.size()),
                   GL_UNSIGNED_INT, 0);
    glActiveTexture(GL_TEXTURE0);
  }

private:
  unsigned int VBO, EBO;
  void setupMesh() {
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    // VBO
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex),
                 &vertices[0], GL_STATIC_DRAW);

    // EBO
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int),
                 &indices[0], GL_STATIC_DRAW);

    // 顶点属性
    // 1. 位置
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)0);
    // 2. 法线
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void *)offsetof(Vertex, Normal));
    // 3. 纹理坐标
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void *)offsetof(Vertex, TexCoords));

    glBindVertexArray(0);
  }
};

#endif // !MESH_H
