#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "./loader.cpp"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "shader.h"

#include <iostream>

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;
const float SPIN_SPEED = 0.5f; // radians per second (slow rotation)

float deltaTime = 0.0f;
float lastFrame = 0.0f;

glm::vec3 movablePos(0.0f, 0.0f, -2.0f);

void processInput(GLFWwindow *window) {
  // float speed = 10.0f * deltaTime;
  float speed = 500.0f * deltaTime;

  if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
    movablePos.z += speed;
  if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
    movablePos.z -= speed;
}

unsigned int loadTexture(const char *path) {
  unsigned int textureID;
  glGenTextures(1, &textureID);

  int width, height, channels;
  stbi_set_flip_vertically_on_load(true);
  unsigned char *data = stbi_load(path, &width, &height, &channels, 3);

  glBindTexture(GL_TEXTURE_2D, textureID);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB,
               GL_UNSIGNED_BYTE, data);
  glGenerateMipmap(GL_TEXTURE_2D);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                  GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

  stbi_image_free(data);
  return textureID;
}

int main() {
  glfwInit();
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow *window =
      glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "OpenGL Scene", nullptr, nullptr);
  glfwMakeContextCurrent(window);

  glewExperimental = GL_TRUE;
  if (glewInit() != GLEW_OK) {
    std::cerr << "GLEW init failed" << std::endl;
    return -1;
  }

  glEnable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);

  Shader shader("shaders/vertex.glsl", "shaders/fragment.glsl");

  float vertices[] = {
      // positions          // normals           // texcoords
      -0.5f, -0.5f, -0.5f, 0,  0,     -1,    0,     0,  0.5f,  -0.5f, -0.5f, 0,
      0,     -1,    1,     0,  0.5f,  0.5f,  -0.5f, 0,  0,     -1,    1,     1,
      -0.5f, 0.5f,  -0.5f, 0,  0,     -1,    0,     1,

      -0.5f, -0.5f, 0.5f,  0,  0,     1,     0,     0,  0.5f,  -0.5f, 0.5f,  0,
      0,     1,     1,     0,  0.5f,  0.5f,  0.5f,  0,  0,     1,     1,     1,
      -0.5f, 0.5f,  0.5f,  0,  0,     1,     0,     1,

      -0.5f, 0.5f,  0.5f,  -1, 0,     0,     1,     0,  -0.5f, 0.5f,  -0.5f, -1,
      0,     0,     1,     1,  -0.5f, -0.5f, -0.5f, -1, 0,     0,     0,     1,
      -0.5f, -0.5f, 0.5f,  -1, 0,     0,     0,     0,

      0.5f,  0.5f,  0.5f,  1,  0,     0,     1,     0,  0.5f,  0.5f,  -0.5f, 1,
      0,     0,     1,     1,  0.5f,  -0.5f, -0.5f, 1,  0,     0,     0,     1,
      0.5f,  -0.5f, 0.5f,  1,  0,     0,     0,     0,

      -0.5f, -0.5f, -0.5f, 0,  -1,    0,     0,     1,  0.5f,  -0.5f, -0.5f, 0,
      -1,    0,     1,     1,  0.5f,  -0.5f, 0.5f,  0,  -1,    0,     1,     0,
      -0.5f, -0.5f, 0.5f,  0,  -1,    0,     0,     0,

      -0.5f, 0.5f,  -0.5f, 0,  1,     0,     0,     1,  0.5f,  0.5f,  -0.5f, 0,
      1,     0,     1,     1,  0.5f,  0.5f,  0.5f,  0,  1,     0,     1,     0,
      -0.5f, 0.5f,  0.5f,  0,  1,     0,     0,     0};

  unsigned int indices[] = {0,  1,  2,  2,  3,  0,  4,  5,  6,  6,  7,  4,
                            8,  9,  10, 10, 11, 8,  12, 13, 14, 14, 15, 12,
                            16, 17, 18, 18, 19, 16, 20, 21, 22, 22, 23, 20};

  unsigned int VAO, VBO, EBO;
  glGenVertexArrays(1, &VAO);
  glGenBuffers(1, &VBO);
  glGenBuffers(1, &EBO);

  glBindVertexArray(VAO);
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices,
               GL_STATIC_DRAW);

  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                        (void *)(6 * sizeof(float)));
  glEnableVertexAttribArray(2);

  unsigned int texCube = loadTexture("textures/brick.png");
  unsigned int texPrism = loadTexture("textures/brick2.png");
  unsigned int texMovable = loadTexture("textures/sphere.png");

  // --- Load OBJ mesh and diffuse texture ---
  // Mesh catMesh = LoadOBJ("cat/cat.obj");
  // Texture catTex = LoadTexture("cat/cat.jpg");
  // Mesh catMesh = LoadOBJ("car/car.obj");
  // Texture catTex = LoadTexture("car/car.jpg");

  // Model eye = LoadOBJWithMaterials("obj/eyeball.obj");
  Model eye = LoadOBJWithMaterials("models/bed/Bed.obj");

  while (!glfwWindowShouldClose(window)) {
    float currentFrame = glfwGetTime();
    deltaTime = currentFrame - lastFrame;
    lastFrame = currentFrame;

    processInput(window);

    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    shader.use();

    glm::mat4 view =
        glm::lookAt(glm::vec3(0.0f, 2.0f, 6.0f), glm::vec3(0.0f, 0.0f, 0.0f),
                    glm::vec3(0.0f, 1.0f, 0.0f));

    glm::mat4 projection =
        glm::perspective(glm::radians(45.0f),
                         (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);

    shader.setMat4("view", view);
    shader.setMat4("projection", projection);
    shader.setVec3("viewPos", glm::vec3(0.0f, 2.0f, 6.0f));

    glBindVertexArray(VAO);

    // Cube
    glBindTexture(GL_TEXTURE_2D, texCube);

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(-2.0f, 0.0f, 0.0f));
    model = glm::rotate(model, static_cast<float>(glfwGetTime() * SPIN_SPEED),
                        glm::vec3(0.0f, 0.0f, 1.0f));

    shader.setMat4("model", model);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

    // Prism
    glBindTexture(GL_TEXTURE_2D, texPrism);
    model =
        glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(2.0f, 0.0f, 0.0f)),
                   glm::vec3(1.5f, 1.0f, 0.5f));
    shader.setMat4("model", model);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

    // Movable cube
    glBindTexture(GL_TEXTURE_2D, texMovable);
    model = glm::translate(glm::mat4(1.0f), movablePos);
    shader.setMat4("model", model);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

    // eyeball
    model = glm::translate(glm::mat4(0.01f), movablePos);
    shader.setMat4("model", model);
    shader.setInt("texture1", 0);

    for (const auto &sub : eye.submeshes) {
      GLuint tex = eye.materials[sub.materialIndex].diffuseTex;
      glBindTexture(GL_TEXTURE_2D, tex);

      glBindVertexArray(sub.vao);
      glDrawElements(GL_TRIANGLES, sub.indexCount, GL_UNSIGNED_INT, 0);
    }

    glfwSwapBuffers(window);
    glfwPollEvents();

    // model = glm::translate(glm::mat4(1.0f), movablePos);
    // shader.setMat4("model", model);
  }

  glfwTerminate();
  return 0;
}
