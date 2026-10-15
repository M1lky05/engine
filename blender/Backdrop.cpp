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


const char* backVer = "#version 330 core\n"
"layout(location = 0) in vec3 aPos;\n"
"layout(location = 2) in vec2 texCoord;\n"
"out vec2 texCoords;\n"
"uniform mat4 view;\n"
"uniform mat4 model;\n"
"uniform mat4 projection;\n"
"void main()\n"
"{\n"
"    vec4 pos = projection * mat4(mat3(view))*model * vec4(aPos, 1.0);\n"
"    gl_Position = pos.xyww;\n"
"    texCoords = texCoord;\n"
"}\0";

const char* backF = "#version 330 core\n"
"in vec2 texCoords;\n"
"out vec4 FragColor;\n"
"uniform sampler2D texture1;\n"
"void main()\n"
"{\n"
"vec4 texColor = texture(texture1, texCoords);\n"
"if (texColor.a < 0.1)\n"
    "discard;\n"
"    FragColor = texColor;\n"
"}\0";

double angle;


unsigned int backdropProgram;
int backV, backP, backT, backM, backTint;
double moonZ, moonY;
void backSetup() {
    unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &backVer, NULL);
    glCompileShader(vs);

    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &backF, NULL);
    glCompileShader(fs);

    backdropProgram = glCreateProgram();
    glAttachShader(backdropProgram, vs);
    glAttachShader(backdropProgram, fs);
    glLinkProgram(backdropProgram);

    glDeleteShader(vs);
    glDeleteShader(fs);

    backV = glGetUniformLocation(backdropProgram, "view");
    backP = glGetUniformLocation(backdropProgram, "projection");
    backT = glGetUniformLocation(backdropProgram, "texture1");
    backM = glGetUniformLocation(backdropProgram, "model");
    backTint = glGetUniformLocation(backdropProgram, "tintBack");

}

double moonR() {
    float startAngle = glm::radians(45.0f);
    angle = startAngle + gameTime*0.000005;

    moonY = std::sin(angle);
    moonZ = -std::cos(angle);
    return angle;
}
void backDropLoop(SceneObject& obj) {
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);



    glm::mat4 model = glm::mat4(1.0f);
    if (obj.meshName == "moon") {
        obj.position = glm::vec3(0.0f, moonY, moonZ) * 5.0f;
        model = glm::translate(model, obj.position);
        model = glm::rotate(model, static_cast<float>(angle), glm::vec3(1, 0, 0));
        model = glm::scale(model, obj.scale);
    }
    else {
        model = glm::translate(model, obj.position);
        model = glm::rotate(model, glm::radians(obj.rotationY), glm::vec3(0, 1, 0));
        model = glm::scale(model, obj.scale);
    }

    glUniformMatrix4fv(backM, 1, GL_FALSE, glm::value_ptr(model));

    Mesh& mesh = meshCache[obj.meshName];
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mesh.textureID);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, mesh.specID);
    glUniform1i(backT, 0);

    glBindVertexArray(mesh.vao);
    glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, 0);

    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
}
void backMirrorDropLoop(SceneObject& obj) {
    glUseProgram(backdropProgram);
    glUniformMatrix4fv(backV, 1, GL_FALSE, glm::value_ptr(mirrorView));
    glUniformMatrix4fv(backP, 1, GL_FALSE, glm::value_ptr(projectionMirror));


    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);



    glm::mat4 model = glm::mat4(1.0f);
    if (obj.meshName == "moon") {
        obj.position = glm::vec3(0.0f, moonY, moonZ) * 5.0f;
        model = glm::translate(model, obj.position);
        model = glm::rotate(model, static_cast<float>(angle), glm::vec3(1, 0, 0));
        model = glm::scale(model, obj.scale);
    }
    else {
        model = glm::translate(model, obj.position);
        model = glm::rotate(model, glm::radians(obj.rotationY), glm::vec3(0, 1, 0));
        model = glm::scale(model, obj.scale);
    }

    glUniformMatrix4fv(backM, 1, GL_FALSE, glm::value_ptr(model));

    Mesh& mesh = meshCache[obj.meshName];
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mesh.textureID);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, mesh.specID);
    glUniform1i(backT, 0);

    glBindVertexArray(mesh.vao);
    glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, 0);

    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
}

