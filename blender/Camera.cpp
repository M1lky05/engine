#include <glm/gtc/type_ptr.hpp>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "Camera.h"
#include "Window.h"
#include "Pause.h"

float camX;
float camZ;

glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 3.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);
glm::vec3 cameraRight = glm::vec3(0.0f, 1.0f, 0.0f);
glm::mat4 view;
glm::vec3 mreh;

float yaw = -90.0f;
float pitch = 0.0f;

float lastX = 400, lastY = 300;

glm::vec3 flatFront;

glm::vec3 direction;
bool firstMouse = true;

double lastXMreh;
double lastYMreh;


void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    if (paused) return;
    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;

    if (paused == true) {
        return;
    }

    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    if (pitch > 89.0f)
        pitch = 89.0f;
    if (pitch < -89.0f)
        pitch = -89.0f;

    glm::vec3 direction;
    direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    direction.y = sin(glm::radians(pitch));
    direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));

    flatFront.x = direction.x;
    flatFront.y = 0.0f;
    flatFront.z = direction.z;
    flatFront = glm::normalize(glm::vec3(direction.x, 0.0f, direction.z));

    cameraFront = glm::normalize(direction);
    cameraRight = glm::normalize(glm::cross(cameraFront, cameraUp));


    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

}

void updateCamera() {
    view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
}
void cameraMovement() {
    if (paused == true) {
        return;
    }
    const float speed = 0.05f;
    float x = 1.0f;
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) {
        x = 3.0f;
    }
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {

        cameraPos += speed * flatFront * x;
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) cameraPos -= speed * flatFront * x;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * speed * x;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * speed * x;
    float jump = 5.0f;
    float gravity = 0.15f;
    static bool spaceWasDown = false;  

    bool spaceIsDown = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
    if (spaceIsDown && !spaceWasDown) {
            cameraPos.y += 3.0f;
        }
    spaceWasDown = spaceIsDown;
    if (cameraPos.y >= 1.0f) {
        cameraPos.y -= gravity;
    }
   
}