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
#include "client.h"
#include "Lights.h"
#include "hdr.h"

glm::vec3 susblud;
double angleRender;
double gameTime = 0.0;   
double lastReal = 0.0;  

int sus = 0;   // debug view: 0 = final image, 1 = bright pass, 2 = blurred bloom only

void Renderer(GLFWwindow* window) {
    double nowReal = glfwGetTime();

    if (glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    nowReal = glfwGetTime();
    double timeDif = nowReal - lastReal;
    lastReal = nowReal;

    if (!paused) gameTime += timeDif;

    updateCamera();
    double angle = moonR();
    angleRender = mirrorRotation();

    lightLoop();
    hdrStuff();                       // binds hdrFBO and clears it
    glEnable(GL_STENCIL_TEST);        // the final pass turns it off every frame

    // scene -> writes to both attachments (hdrFBO has 2 draw buffers)
    for (SceneObject& obj : scene) {
        sceneLoop(obj);
    }

    // light marker cubes -> also both attachments, so they bloom
    glUseProgram(lightMeshProgram);
    for (LightMesh& obj : lightsMesh) {
        drawLightMesh(obj);
    }
    glUseProgram(shaderProgram);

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

    glDrawBuffers(1, attachments);    // outline/sky/backdrop shaders: attachment 0 only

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

    glDrawBuffers(2, attachments);    // back to both for the mirror object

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

        glBindFramebuffer(GL_FRAMEBUFFER, hdrFBO);
        glUseProgram(shaderProgram);
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));
        glUniform3fv(viewPos, 1, glm::value_ptr(cameraPos));

        glm::mat4 model = glm::mat4(1.0f);
        obj.position = glm::vec3(mirrorX * 15, obj.position.y, mirrorZ * 15);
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

    // ---- bloom: once per frame, not per light ----
    unsigned int bloomTex = BlurProgram();

    // ---- final pass to the screen ----
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

    glUseProgram(hdrProgram);
    glUniform1f(exposure1, exposure);
    glBindVertexArray(quadVAO);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_STENCIL_TEST);

    glUniform1i(glGetUniformLocation(hdrProgram, "screenTexture"), 0);
    glUniform1i(glGetUniformLocation(hdrProgram, "bloomBlur"), 1);

    GLuint base = colorBuffer[0];
    if (sus == 1) base = colorBuffer[1];   // debug: bright pass
    if (sus == 2) base = bloomTex;         // debug: blurred (bloom still added on top)

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, base);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, bloomTex);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glActiveTexture(GL_TEXTURE0);
}