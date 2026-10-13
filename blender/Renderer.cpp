#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "Renderer.h"
#include "Shader.h"
#include "Scene.h"
#include "Mesh.h"
#include "Camera.h"
#include "Pause.h"
#include <algorithm>
#include "Input.h"
#include "SkyBox.h"
#include "StencilTesting.h"
#include "Backdrop.h"
#include "Window.h"
#include <iostream>
#include "json.hpp"
#include "Mirror.h"
#include "MainScene.h"
#include "DepthMap.h"
#include "Shader.h"

glm::vec3 susblud;
double angleRender;
double gameTime = 0.0;   
double lastReal = 0.0;  
void Renderer(GLFWwindow* window) {
    double nowReal = glfwGetTime();

    if (glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

    nowReal = glfwGetTime();
    double timeDif = nowReal - lastReal;
    lastReal = nowReal;

    if (!paused) gameTime += timeDif;


        updateCamera();
        double angle = moonR();
        angleRender = mirrorRotation();


    int count = (int)lights.size();
    lights[0].position = cameraPos;
    lights[2].position = cameraPos;
    glm::vec3 heheheha = glm::vec3(0.0, moonY, moonZ);
    lights[1].position = glm::normalize(heheheha);

    shadowLoopMoon(lights[1]);

    glUseProgram(shaderProgram);

    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));
    glUniform3fv(viewPos, 1, glm::value_ptr(cameraPos));

    glUniformMatrix4fv(lightSpaceMatrixLoc, 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));
    glUniform1i(shadowMapLoc, 3);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, depthMap);
    glActiveTexture(GL_TEXTURE0);

    if (count > 10) count = 10;
    float moonUp = std::max(lights[1].position.y, 0.0f);
    lights[1].strength = sun ? 1.0f * moonUp : 0.0f;
    glUniform1f(ambient, sun ? 0.1f * moonUp : 0.0f);

    glUniform1i(lightCountLoc, count);

    for (int i = 0; i < count; i++) {
        LightObj& light = lights[i];
        glUniform3fv(lightPosLoc[i], 1, glm::value_ptr(light.position));
        glUniform3fv(lightColourLoc[i], 1, glm::value_ptr(light.colour * light.strength));
        glUniform1i(lightTypeLoc[i], light.lightType);
        glUniform3fv(directionT[i], 1, glm::value_ptr(cameraFront));
        glUniform1f(cutOff[i], glm::cos(glm::radians(10.0f)));
        glUniform1f(outcutOff[i], glm::cos(glm::radians(23.0f)));
    }

    for (SceneObject& obj : scene) {
        sceneLoop(obj);
    }






    glStencilFunc(GL_NOTEQUAL, 1, 0xFF);
    glStencilMask(0x00);
    glDepthFunc(GL_ALWAYS);

    glUseProgram(outlineProgram);
    glUniformMatrix4fv(outlineVLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(outlinePLoc, 1, GL_FALSE, glm::value_ptr(projection));
    glUniform3f(outlineCLoc, 0.0f, 1.0f, 0.0f);

    for (SceneObject& obj : scene) {

        if (!obj.outlined) continue;

        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, obj.position);
        model = glm::rotate(model, glm::radians(obj.rotationY), glm::vec3(0, 1, 0));
        model = glm::scale(model, obj.scale * 1.05f);

        glUniformMatrix4fv(outlineMLoc, 1, GL_FALSE, glm::value_ptr(model));

        Mesh& mesh = meshCache[obj.meshName];
        glBindVertexArray(mesh.vao);
        glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, 0);


    }

    glStencilMask(0xFF);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glDepthFunc(GL_LESS);


    skyLoop();

    glUseProgram(backdropProgram);
    glUniformMatrix4fv(backV, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(backP, 1, GL_FALSE, glm::value_ptr(projection));

    for (SceneObject& obj : scene) {
        if (obj.meshName == "backdrop" || obj.meshName == "moon") { backDropLoop(obj); continue; }
        continue;
    }



    for (SceneObject& obj : scene) {
        if (obj.meshName != "mirror") continue;

        susblud = obj.position;
        mirrorView = glm::lookAt(susblud, origin, cameraUp);

        okayMirror();
        glUseProgram(shaderProgram);
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(mirrorView));
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projectionMirror));
        glUniform3fv(viewPos, 1, glm::value_ptr(obj.position));


        for (SceneObject& inner : scene) {
            if (inner.meshName == "mirror") continue;
            sceneLoop(inner);
        }

        skyMirrorLoop();

        for (SceneObject& inner : scene) {
            if (inner.meshName != "backdrop" && inner.meshName != "moon") continue;
            backMirrorDropLoop(inner);
        }

        mirrorLoop();

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glUseProgram(shaderProgram);
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));
        glUniform3fv(viewPos, 1, glm::value_ptr(cameraPos));

        glm::mat4 model = glm::mat4(1.0f);
        obj.position = glm::vec3(mirrorX * 15,obj.position.y, mirrorZ* 15);
        model = glm::translate(model, obj.position);
        model = glm::rotate(model, static_cast<float>(angleRender), glm::vec3(0, 1, 0));
        model = glm::scale(model, obj.scale);
        Mesh& mesh = meshCache[obj.meshName];


        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
        glUniform3fv(tintLoc, 1, glm::value_ptr(obj.tint));
        glUniform1f(specStrength, obj.specularStrength);
        glUniform1f(reflectivity, obj.reflectivity);
        glUniform1i(diffuseLoc, 0);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);

        glBindVertexArray(mesh.vao);
        glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, 0);
    }

}