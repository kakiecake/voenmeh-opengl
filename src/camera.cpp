#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Camera {
public:
  glm::vec3 Position;
  glm::vec3 Front;
  glm::vec3 Up;
  glm::vec3 Right;
  glm::vec3 WorldUp;

  float Yaw;
  float Pitch;

  float MovementSpeed;
  float MouseSensitivity;

  Camera(glm::vec3 position = glm::vec3(0.0f, 3.0f, 7.0f),
         glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f), float yaw = -90.0f,
         float pitch = -15.0f);

  glm::mat4 GetViewMatrix() const;

  void ProcessKeyboard(bool forward, bool backward, bool left, bool right,
                       bool up, bool down, float deltaTime);

  void ProcessMouseMovement(float xoffset, float yoffset);

private:
  void updateCameraVectors();
};

Camera::Camera(glm::vec3 position, glm::vec3 up, float yaw, float pitch)
    : Position(position), WorldUp(up), Yaw(yaw), Pitch(pitch),
      MovementSpeed(6.0f), MouseSensitivity(0.1f) {
  updateCameraVectors();
}

glm::mat4 Camera::GetViewMatrix() const {
  return glm::lookAt(Position, Position + Front, Up);
}

void Camera::ProcessKeyboard(bool forward, bool backward, bool left, bool right,
                             bool up, bool down, float deltaTime) {
  float velocity = MovementSpeed * deltaTime;

  if (forward)
    Position += Front * velocity;
  if (backward)
    Position -= Front * velocity;
  if (left)
    Position -= Right * velocity;
  if (right)
    Position += Right * velocity;
  if (up)
    Position += WorldUp * velocity;
  if (down)
    Position -= WorldUp * velocity;
}

void Camera::ProcessMouseMovement(float xoffset, float yoffset) {
  xoffset *= MouseSensitivity;
  yoffset *= MouseSensitivity;

  Yaw += xoffset;
  Pitch += yoffset;

  // Clamp pitch
  if (Pitch > 89.0f)
    Pitch = 89.0f;
  if (Pitch < -89.0f)
    Pitch = -89.0f;

  updateCameraVectors();
}

void Camera::updateCameraVectors() {
  glm::vec3 front;
  front.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
  front.y = sin(glm::radians(Pitch));
  front.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));
  Front = glm::normalize(front);

  Right = glm::normalize(glm::cross(Front, WorldUp));
  Up = glm::normalize(glm::cross(Right, Front));
}
