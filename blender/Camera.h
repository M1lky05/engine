#pragma once
#include <glm/glm.hpp>
#include <GLFW/glfw3.h>

extern glm::vec3 cameraPos;
extern glm::vec3 cameraFront;
extern glm::vec3 cameraUp;
extern glm::vec3 cameraRight;
extern glm::mat4 view;
extern bool firstMouse;
extern float yaw;
extern float pitch;
extern glm::vec3 direction;


void updateCamera();
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void cameraMovement();

