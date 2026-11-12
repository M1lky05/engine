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
#include "ShaderLoad.h"
#include "hdr.h"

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

    glUniform1i(samplerCube, 2);
    glUniform1i(pointCube, 7);
    glUniform1i(normalMapping, 8);
    glUniform1i(parMap, 9);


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
        glm::vec3 c = glm::pow(light.colour, glm::vec3(2.2f)) * light.strength;
        glUniform3fv(lightColourLoc[i], 1, glm::value_ptr(c));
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
void createLightCube();
unsigned int lightMod, lightView, lightProj, lightCol, colourBufferImage,lightMeshProgram, blurProgram, blurHorizontalLoc,
lightModBlur, lightProjBlur, lightViewBlur;

unsigned int pingpongFBO[2];
unsigned int pingpongBuffer[2];



void buildLightMesh() {
    std::string vertStr = loadFile("lightMesh.vert");
    std::string fragStr = loadFile("lightMesh.frag");
    std::string blurVert1 = loadFile("blurVert.vert");
    std::string blurFrag1 = loadFile("blurFrag.frag");
    const char* lightVert = vertStr.c_str();
    const char* lightFrag = fragStr.c_str();
    const char* blurVert = blurVert1.c_str();
    const char* blurFrag = blurFrag1.c_str();

    unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &lightVert, NULL);
    glCompileShader(vs);
    checkShader(vs, "lightMesh Vertex");

    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &lightFrag, NULL);
    glCompileShader(fs);
    checkShader(fs, "lightMesh Fragment");

    //blur
    unsigned int Blurvs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(Blurvs, 1, &blurVert, NULL);
    glCompileShader(Blurvs);
    checkShader(Blurvs, "blur vertex");

    unsigned int Blurfs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(Blurfs, 1, &blurFrag, NULL);
    glCompileShader(Blurfs);
    checkShader(Blurfs, "blur Fragment");

    lightMeshProgram = glCreateProgram();
    glAttachShader(lightMeshProgram, vs);
    glAttachShader(lightMeshProgram, fs);
    glLinkProgram(lightMeshProgram);
    checkProgram(lightMeshProgram, "lightMesh Program");

    //blur
    blurProgram = glCreateProgram();
    glAttachShader(blurProgram, Blurvs);
    glAttachShader(blurProgram, Blurfs);
    glLinkProgram(blurProgram);
    checkProgram(blurProgram, "blur Program");

    glDeleteShader(vs);
    glDeleteShader(fs);
    glDeleteShader(Blurfs);
    glDeleteShader(Blurvs);


    createLightCube();

    lightMod = glGetUniformLocation(lightMeshProgram, "model");
    lightView = glGetUniformLocation(lightMeshProgram, "view");
    lightProj = glGetUniformLocation(lightMeshProgram, "projection");
    lightCol = glGetUniformLocation(lightMeshProgram, "lightCol");

    //blur
    lightModBlur = glGetUniformLocation(blurProgram, "model");
    lightViewBlur = glGetUniformLocation(blurProgram, "view");
    lightProjBlur = glGetUniformLocation(blurProgram, "projection");
    colourBufferImage = glGetUniformLocation(blurProgram, "image");
    blurHorizontalLoc = glGetUniformLocation(blurProgram, "horizontal");


    glGenFramebuffers(2, pingpongFBO);
    glGenTextures(2, pingpongBuffer);
    for (unsigned int i = 0; i < 2; i++)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, pingpongFBO[i]);
        glBindTexture(GL_TEXTURE_2D, pingpongBuffer[i]);
        glTexImage2D(
            GL_TEXTURE_2D, 0, GL_RGBA16F, 800, 600, 0, GL_RGBA, GL_FLOAT, NULL
        );
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(
            GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, pingpongBuffer[i], 0
        );
    }
}

unsigned int lightCubeVAO = 0, lightCubeVBO = 0;

void createLightCube()
{
    float v[] = {
        // back face (z = -0.5)
        -0.5f,-0.5f,-0.5f,   0.5f, 0.5f,-0.5f,   0.5f,-0.5f,-0.5f,
         0.5f, 0.5f,-0.5f,  -0.5f,-0.5f,-0.5f,  -0.5f, 0.5f,-0.5f,
         // front face (z = 0.5)
         -0.5f,-0.5f, 0.5f,   0.5f,-0.5f, 0.5f,   0.5f, 0.5f, 0.5f,
          0.5f, 0.5f, 0.5f,  -0.5f, 0.5f, 0.5f,  -0.5f,-0.5f, 0.5f,
          // left face (x = -0.5)
          -0.5f, 0.5f, 0.5f,  -0.5f, 0.5f,-0.5f,  -0.5f,-0.5f,-0.5f,
          -0.5f,-0.5f,-0.5f,  -0.5f,-0.5f, 0.5f,  -0.5f, 0.5f, 0.5f,
          // right face (x = 0.5)
           0.5f, 0.5f, 0.5f,   0.5f,-0.5f,-0.5f,   0.5f, 0.5f,-0.5f,
           0.5f,-0.5f,-0.5f,   0.5f, 0.5f, 0.5f,   0.5f,-0.5f, 0.5f,
           // bottom face (y = -0.5)
           -0.5f,-0.5f,-0.5f,   0.5f,-0.5f,-0.5f,   0.5f,-0.5f, 0.5f,
            0.5f,-0.5f, 0.5f,  -0.5f,-0.5f, 0.5f,  -0.5f,-0.5f,-0.5f,
            // top face (y = 0.5)
            -0.5f, 0.5f,-0.5f,   0.5f, 0.5f, 0.5f,   0.5f, 0.5f,-0.5f,
             0.5f, 0.5f, 0.5f,  -0.5f, 0.5f,-0.5f,  -0.5f, 0.5f, 0.5f,
    };

    glGenVertexArrays(1, &lightCubeVAO);
    glGenBuffers(1, &lightCubeVBO);

    glBindVertexArray(lightCubeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, lightCubeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0); 
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);

    glBindVertexArray(0);
}

bool first_iteration = true;
int amount = 10;


void drawLightMesh(LightMesh& obj) {
    if (obj.lightType == 3) return;
    if (obj.name == "torchYou") return;            
    if (obj.name == "torchNotYou") return;

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, obj.position);
    model = glm::scale(model, glm::vec3(0.4f,0.4f,0.4f));


    glBindVertexArray(lightCubeVAO);
    glUniformMatrix4fv(lightView, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(lightProj, 1, GL_FALSE, glm::value_ptr(projection));
    glUniformMatrix4fv(lightMod, 1, GL_FALSE, glm::value_ptr(model));
    glm::vec3 c = glm::pow(obj.colour, glm::vec3(2.2f)) * 4.0f;
    glUniform3fv(lightCol, 1, glm::value_ptr(c));

    glDrawArrays(GL_TRIANGLES, 0, 36);

}
unsigned int BlurProgram() {
    bool horizontal = true, first = true;

    glDisable(GL_DEPTH_TEST);
    glUseProgram(blurProgram);
    glUniform1i(colourBufferImage, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(quadVAO);

    for (int i = 0; i < 10; i++) {
        glBindFramebuffer(GL_FRAMEBUFFER, pingpongFBO[horizontal]);
        glUniform1i(blurHorizontalLoc, horizontal);
        glBindTexture(GL_TEXTURE_2D, first ? colorBuffer[1] : pingpongBuffer[!horizontal]);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        horizontal = !horizontal;
        first = false;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return pingpongBuffer[!horizontal];   // the buffer the last pass wrote to
}