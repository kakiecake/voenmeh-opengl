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

const unsigned int SCR_WIDTH = 1920;
const unsigned int SCR_HEIGHT = 1080;
const float SPIN_SPEED = 0.5f; // radians per second (slow rotation)

float deltaTime = 0.0f;
float lastFrame = 0.0f;

glm::vec3 movablePos(-0.5f, 2.0f, 0.0f);

void processInput(GLFWwindow *window) {
  float speed = 10.0f * deltaTime;
  // float speed = 500.0f * deltaTime;

  if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
    movablePos.z += speed;
  if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
    movablePos.z -= speed;
  if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
    movablePos.y -= speed;
  if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
    movablePos.y += speed;
}

int main() {
  glfwInit();
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow *window =
      glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "OpenGL Scene", nullptr, nullptr);
  glfwMakeContextCurrent(window);
  glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);

  glewExperimental = GL_TRUE;
  if (glewInit() != GLEW_OK) {
    std::cerr << "GLEW init failed" << std::endl;
    return -1;
  }

  glEnable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);

  Shader shader("shaders/vertex.glsl", "shaders/fragment.glsl");

  Model table("models/more/Dining Table/FBX/DiningRoom/DiningTable.fbx");
  Model chair("models/more/Dining Chair/FBX/DiningRoom/DiningChair.fbx");
  Model bottle("models/more/Beer Bottle/FBX/DiningRoom/BeerBottle.fbx");

  Texture glassTexture;
  glassTexture.id = loadTexture("textures/glass.png");
  glassTexture.type = "texture_diffuse";
  glassTexture.path = "textures/glass.png";

  Texture woodTexture;
  woodTexture.id = loadTexture("textures/wood.png");
  woodTexture.type = "texture_diffuse";
  woodTexture.path = "textures/wood.png";

  table.meshes[0].textures.push_back(woodTexture);
  chair.meshes[0].textures.push_back(woodTexture);
  bottle.meshes[0].textures.push_back(glassTexture);

  std::cout << "loaded everything successfully" << std::endl;
  std::cout << woodTexture.id << " " << glassTexture.id << std::endl;

  while (!glfwWindowShouldClose(window)) {
    float currentFrame = glfwGetTime();
    deltaTime = currentFrame - lastFrame;
    lastFrame = currentFrame;

    processInput(window);

    // glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClearColor(0.8f, 0.8f, 0.8f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    shader.use();

    glm::mat4 view =
        glm::lookAt(glm::vec3(0.0f, 3.0f, 6.0f), glm::vec3(0.0f, 0.0f, -2.0f),
                    glm::vec3(0.0f, 1.0f, 0.0f));

    glm::mat4 projection =
        glm::perspective(glm::radians(45.0f),
                         (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);

    shader.setMat4("view", view);
    shader.setMat4("projection", projection);

    // 6. Model transform
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(0.0f, 0.0f, 0.0f));
    model = glm::scale(model, glm::vec3(1.0f));
    model = glm::rotate(model,
                        glm::radians(-90.0f),       // angle
                        glm::vec3(1.0f, 0.0f, 0.0f) // X-axis
    );
    shader.setMat4("model", model);
    table.Draw(shader);

    model = glm::mat4(1.0f);
    model = glm::scale(model, glm::vec3(1.0f));
    model = glm::rotate(model,
                        glm::radians(-90.0f),       // angle
                        glm::vec3(1.0f, 0.0f, 0.0f) // X-axis
    );
    model = glm::rotate(model,
                        glm::radians(-90.0f),       // angle
                        glm::vec3(0.0f, 0.0f, 1.0f) // X-axis
    );
    // model = glm::translate(model, glm::vec3(2.0f, 0.0f, 0.0f));
    model = glm::translate(model, movablePos);

    shader.setMat4("model", model);
    chair.Draw(shader);

    model = glm::mat4(1.0f);
    model = glm::scale(model, glm::vec3(2.5f));
    model = glm::rotate(model,
                        glm::radians(-90.0f),       // angle
                        glm::vec3(1.0f, 0.0f, 0.0f) // X-axis
    );
    model = glm::translate(model, glm::vec3(0.0f, 0.0f, 0.6f));

    shader.setMat4("model", model);
    bottle.Draw(shader);

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  glfwTerminate();
  return 0;
}
