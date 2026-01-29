#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "./camera.cpp"
#include "./loader.cpp"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "shader.h"

#include <iostream>
#include <stdexcept>

constexpr unsigned int SCR_WIDTH = 1920;
constexpr unsigned int SCR_HEIGHT = 1080;

constexpr float MOVE_SPEED = 10.0f;
constexpr float ORBIT_PERIOD = 2.0f;

constexpr float ORBIT_RADIUS_X = 0.25f * 1.2f;
constexpr float ORBIT_RADIUS_Y = 0.25f * 0.45f;

float deltaTime = 0.0f;
float lastFrame = 0.0f;

float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;
Camera camera;

glm::vec3 chairOffset(0.0f);

void processInput(GLFWwindow *window) {
  chairOffset = glm::vec3(0.0f);
  const float speed = MOVE_SPEED * deltaTime;

  if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
    chairOffset.y = speed;
  if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
    chairOffset.y = -speed;
  if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
    chairOffset.x = -speed;
  if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
    chairOffset.x = speed;

  camera.ProcessKeyboard(glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS,
                         glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS,
                         glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS,
                         glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS,
                         glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS,
                         glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS,
                         deltaTime);
}

void mouseCallback(GLFWwindow *window, double xpos, double ypos) {
  if (firstMouse) {
    lastX = xpos;
    lastY = ypos;
    firstMouse = false;
  }

  float xoffset = xpos - lastX;
  float yoffset = lastY - ypos; // reversed

  lastX = xpos;
  lastY = ypos;

  camera.ProcessMouseMovement(xoffset, yoffset);
}

GLFWwindow *initWindow() {
  glfwInit();
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glEnable(GL_FRAMEBUFFER_SRGB);

  GLFWwindow *window =
      glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "OpenGL Scene", nullptr, nullptr);

  if (!window)
    throw std::runtime_error("Failed to create GLFW window");

  glfwSetCursorPosCallback(window, mouseCallback);
  glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

  glfwMakeContextCurrent(window);
  glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);

  return window;
}

void initOpenGL() {
  glewExperimental = GL_TRUE;
  if (glewInit() != GLEW_OK)
    throw std::runtime_error("GLEW init failed");

  glEnable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);
}

glm::mat4 fbxRotation() {
  return glm::rotate(glm::mat4(1.0f), glm::radians(-90.0f),
                     glm::vec3(1.0f, 0.0f, 0.0f));
}

void setupTable(Model &table) { table.modelMatrix = fbxRotation(); }

void setupChair(Model &chair) {
  chair.modelMatrix = fbxRotation();
  chair.modelMatrix = glm::rotate(chair.modelMatrix, glm::radians(-90.0f),
                                  glm::vec3(0.0f, 0.0f, 1.0f));
  chair.modelMatrix =
      glm::translate(chair.modelMatrix, glm::vec3(-0.5f, 2.0f, 0.0f));
}

void setupBottle(Model &bottle) {
  bottle.modelMatrix = fbxRotation();
  bottle.modelMatrix = glm::scale(bottle.modelMatrix, glm::vec3(2.5f));
  bottle.modelMatrix =
      glm::translate(bottle.modelMatrix, glm::vec3(0.0f, 0.0f, 0.6f));
}

glm::mat4 createViewMatrix() {
  return glm::lookAt(glm::vec3(0.0f, 3.0f, 6.0f), glm::vec3(0.0f, 0.0f, -2.0f),
                     glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 createProjectionMatrix() {
  return glm::perspective(glm::radians(45.0f),
                          static_cast<float>(SCR_WIDTH) / SCR_HEIGHT, 0.1f,
                          100.0f);
}

glm::mat4 animateBottle(const glm::mat4 &baseTransform, float time) {
  const float omega = glm::two_pi<float>() / ORBIT_PERIOD;

  float x = ORBIT_RADIUS_X * std::cos(omega * time);
  float y = ORBIT_RADIUS_Y * std::sin(omega * time);

  return baseTransform * glm::translate(glm::mat4(1.0f), glm::vec3(x, y, 0.0f));
}

int main() {
  try {
    GLFWwindow *window = initWindow();
    initOpenGL();

    Shader shader("shaders/vertex.glsl", "shaders/fragment.glsl");

    Material woodMaterial;
    woodMaterial.diffuseTexture = loadTexture("textures/wood.png");
    woodMaterial.diffuseStrength = 0.8f;
    woodMaterial.specularStrength = 0.05f;
    woodMaterial.shininess = 8.0f;

    Material glassMaterial;
    glassMaterial.diffuseTexture = loadTexture("textures/glass.png");
    glassMaterial.diffuseStrength = 0.8f;
    glassMaterial.specularStrength = 1.0f;
    glassMaterial.shininess = 32.0f;

    Model table("models/DiningTable.fbx", woodMaterial);
    Model chair("models/DiningChair.fbx", woodMaterial);
    Model bottle("models/BeerBottle.fbx", glassMaterial);

    setupTable(table);
    setupChair(chair);
    setupBottle(bottle);

    glm::mat4 bottleBaseTransform = bottle.modelMatrix;

    shader.use();
    shader.setFloat("ambientStrength", 0.3f);

    while (!glfwWindowShouldClose(window)) {
      float currentFrame = glfwGetTime();
      deltaTime = currentFrame - lastFrame;
      lastFrame = currentFrame;

      processInput(window);

      glClearColor(0.8f, 0.8f, 0.8f, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

      shader.setMat4("view", camera.GetViewMatrix());
      shader.setMat4("projection", createProjectionMatrix());

      table.Draw(shader);

      glm::mat4 chairTransform =
          glm::translate(glm::mat4(1.0f), chairOffset) * chair.modelMatrix;
      chair.modelMatrix = chairTransform;
      chair.Draw(shader);

      bottle.modelMatrix = animateBottle(bottleBaseTransform, currentFrame);
      bottle.Draw(shader);

      glfwSwapBuffers(window);
      glfwPollEvents();
    }

    glfwTerminate();
  } catch (const std::exception &e) {
    std::cerr << "[Fatal Error] " << e.what() << std::endl;
    return -1;
  }

  return 0;
}
