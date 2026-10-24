#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "Lights.h"
#include "client.h"
#include "Scene.h"
#include "DepthMap.h"
#include "Shader.h"
#include "Backdrop.h"
#include "Camera.h"
#include "Input.h"

glm::vec3 yawPitchNotMe;

void lightLoop() {
    int count = (int)lights.size();
    if (count > 10) count = 10;

    glm::vec3 right = glm::normalize(glm::cross(cameraFront, glm::vec3(0, 1, 0)));
    glm::vec3 up = glm::cross(right, cameraFront);
    glm::vec3 torchPos = cameraPos + right * 0.3f - up * 0.2f;
    glm::vec3 heheheha = glm::vec3(0.0, moonY, moonZ);
    float moonUp = std::max(glm::normalize(heheheha).y, 0.0f);

    yawPitchNotMe.x = cos(glm::radians(yawNotMe)) * cos(glm::radians(pitchNotMe));
    yawPitchNotMe.z = sin(glm::radians(yawNotMe)) * cos(glm::radians(pitchNotMe));
    yawPitchNotMe.y = sin(glm::radians(pitchNotMe));
    glm::vec3 otherPlayerNorm = glm::normalize(yawPitchNotMe);

    // FIX: set positions by name/type, and BEFORE the shadow pass
    for (LightObj& light : lights) {
        //if (light.name == "lantern") light.position = cameraPos;
        if (light.lightType == 3) {
            light.position = glm::normalize(heheheha);
            light.strength = sun ? 1.0f * moonUp : 0.0f;
        }
        if (light.name == "torchYou") light.position = torchPos;
        if (light.name == "torchNotYou") {
            light.position = glm::vec3(px, py, pz);
            light.strength = flash;
        }
    }

    shadowLoop();
    shadowLoopPoint();

    glUseProgram(shaderProgram);
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));
    glUniform3fv(viewPos, 1, glm::value_ptr(cameraPos));

    // FIX: one loop, map k -> slot k, capped at the shader's 2 slots
    for (DepthMap& s : shadows) {
        int k = s.index;                                       // light 0 -> slot 0, light 1 -> slot 1, ...
        glUniformMatrix4fv(lightSpaceMatrixLoc[k], 1, GL_FALSE, glm::value_ptr(s.lightSpaceMatrix));
        glUniform1i(shadowMapLoc[k], 3 + k);
        glActiveTexture(GL_TEXTURE3 + k);
        glBindTexture(GL_TEXTURE_2D, s.depthMap);
    }
    glActiveTexture(GL_TEXTURE0);

    glUniform1f(ambient, sun ? 0.1f * moonUp : 0.0f);
    glUniform1i(lightCountLoc, count);

    for (int i = 0; i < count; i++) {
        LightObj& light = lights[i];
        glm::vec3 slimere = glm::vec3(0.0f, 0.0f, 0.0f);

        if (light.name == "torchYou") slimere = cameraFront;
        if (light.name == "torchNotYou") slimere = otherPlayerNorm;
        if (light.hasDirection == true) {
            float y = glm::radians(light.direction.x);   // FIX: x = yaw
            float p = glm::radians(light.direction.y);   // FIX: y = pitch
            slimere = glm::normalize(glm::vec3(cos(y) * cos(p), sin(p), sin(y) * cos(p)));
        }

        glUniform3fv(lightPosLoc[i], 1, glm::value_ptr(light.position));
        glUniform3fv(lightColourLoc[i], 1, glm::value_ptr(light.colour * light.strength));
        glUniform1i(lightTypeLoc[i], light.lightType);
        glUniform3fv(directionT[i], 1, glm::value_ptr(slimere));
        glUniform1f(cutOff[i], glm::cos(glm::radians(10.0f)));
        glUniform1f(outcutOff[i], glm::cos(glm::radians(23.0f)));
    }

    for (DepthMapPoint& s : shadowsPoint) {
        const LightObj& light = lights[s.index];

        glUniform1i(pointCube, 7);
        glActiveTexture(GL_TEXTURE7);
        glBindTexture(GL_TEXTURE_CUBE_MAP, s.depthMap);
        glUniform1f(pointFarPlaneLoc, 10.0f);          // same value as farPlane in shadowLoopPoint
        glUniform1i(pointShadowLightLoc, s.index);
        glUniform3fv(pointPos, 1, glm::value_ptr(light.position));
    }
    glActiveTexture(GL_TEXTURE0);
}