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
#include "MainScene.h"
#include "Input.h"
#include "SkyBox.h"
#include "StencilTesting.h"
#include "Backdrop.h"
#include "Window.h"
#include <iostream>
#include "json.hpp"
#include "Mirror.h"
#include "MainScene.h"
#include "SkyBox.h"
#include "client.h"

void sceneLoop(SceneObject& obj) {
    if (obj.meshName == "playerYou") obj.position = cameraPos;
    if (obj.meshName == "playerNotYou") {
        obj.position.x = px;
        obj.position.y = py;
        obj.position.z = pz;
    }
    if (obj.meshName == "backdrop" || obj.meshName == "moon" || obj.meshName == "mirror") return;

    glm::mat4 model = glm::mat4(1.0f);

    if (obj.meshName == "gun") {
        obj.position = cameraPos + cameraFront * 0.1f;
        obj.rotationY = -yaw;
        model = glm::translate(model, obj.position);
        model = glm::rotate(model, glm::radians(obj.rotationY), glm::vec3(0, 1, 0));
        model = glm::rotate(model, glm::radians(pitch), glm::vec3(0, 0, 1));
        model = glm::scale(model, obj.scale);
    }
    else {
        model = glm::translate(model, obj.position);
        model = glm::rotate(model, glm::radians(obj.rotationY), glm::vec3(0, 1, 0));
        model = glm::scale(model, obj.scale);
    }


        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
        glUniform3fv(tintLoc, 1, glm::value_ptr(obj.tint));
        glUniform3fv(viewPos, 1, glm::value_ptr(cameraPos));
        glUniform1f(specStrength, obj.specularStrength);
        glUniform1f(reflectivity, obj.reflectivity);


        if (obj.outlined) {
            glStencilFunc(GL_ALWAYS, 1, 0xFF);
            glStencilMask(0xFF);
        }
        else {
            glStencilMask(0x00);
        }

        if (obj.meshName == "floor") {
            glUniform1i(meep, 100);

            Mesh& mesh = meshCache[obj.meshName];
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, mesh.textureID);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, mesh.specID);
            glActiveTexture(GL_TEXTURE2);
            glBindTexture(GL_TEXTURE_CUBE_MAP, current);
            glUniform1i(diffuseLoc, 0);
            glUniform1i(specMap, 1);
            glUniform1i(samplerCube, 2);
            glBindVertexArray(mesh.vao);
            glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, 0);
            glUniform1i(meep, 1);
            return;
        }



        Mesh& mesh = meshCache[obj.meshName];
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, mesh.textureID);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, mesh.specID);
        glUniform1i(diffuseLoc, 0);
        glUniform1i(specMap, 1);
        glBindVertexArray(mesh.vao);
        glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, 0);

}