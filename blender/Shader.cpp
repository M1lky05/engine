#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>
#include <glm/glm.hpp>
#include <GLFW/glfw3.h>
#include <iostream>
#include "Shader.h"
#include "Camera.h"
#include <fstream>
#include <sstream>

const char* vertSrc;

static std::string loadFile(const char* path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cout << "Failed to open shader file: " << path << std::endl;
        return "";
    }
    std::stringstream ss;
    ss << file.rdbuf();
    return ss.str();
}


glm::mat4 projection;
unsigned int shaderProgram;
int modelLoc, viewLoc, projLoc, tintLoc, diffuseLoc, specMap, directionT[10], cutOff[10], outcutOff[10], ambient, samplerCube, reflectivity, shadowMapLoc[4], lightSpaceMatrixLoc[4], pointCube, pointFarPlaneLoc, pointShadowLightLoc, pointPos, normalMapping, heightScale, parMap;
int viewPos;
int specStrength;
int lightPosLoc[10], lightColourLoc[10], lightCountLoc, lightTypeLoc[10], meep;


void checkShader(unsigned int shader, const char* label) {
    int ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, 1024, NULL, log);
        std::cout << label << " compile failed:\n" << log << std::endl;
    }
    else {
        std::cout << label << " is ok\n";
    }
}

void checkProgram(unsigned int program, const char* label) {
    int ok;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(program, 1024, NULL, log);
        std::cout << "Link failed:\n" << log << std::endl;
    }
    else {
        std::string sus = label ? std::string(label) + " is cool" : "some program is cool";
        std::cout << sus << "\n";
    }
}

void buildShaderProgram() {
    std::string vertStr = loadFile("mainVert.vert");
    std::string fragStr = loadFile("mainfrag.frag");
    vertSrc = vertStr.c_str();
    const char* fragSrc = fragStr.c_str();

    unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vertSrc, NULL);
    glCompileShader(vs);
    checkShader(vs, "Vertex");

    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &fragSrc, NULL);
    glCompileShader(fs);
    checkShader(fs, "Fragment");

    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vs);
    glAttachShader(shaderProgram, fs);
    glLinkProgram(shaderProgram);
    checkProgram(shaderProgram);

    glDeleteShader(vs);
    glDeleteShader(fs);

    modelLoc = glGetUniformLocation(shaderProgram, "model");
    viewLoc = glGetUniformLocation(shaderProgram, "view");
    projLoc = glGetUniformLocation(shaderProgram, "projection");
    tintLoc = glGetUniformLocation(shaderProgram, "tint");
    diffuseLoc = glGetUniformLocation(shaderProgram, "diffuseMap");
    viewPos = glGetUniformLocation(shaderProgram, "viewPos");
    specStrength = glGetUniformLocation(shaderProgram, "specStrength");
    meep = glGetUniformLocation(shaderProgram, "meep");
    specMap = glGetUniformLocation(shaderProgram, "specMap");
    ambient = glGetUniformLocation(shaderProgram, "ambient");
    samplerCube = glGetUniformLocation(shaderProgram, "cubemap");
    reflectivity = glGetUniformLocation(shaderProgram, "reflectivity");
    pointCube = glGetUniformLocation(shaderProgram, "pointShadow");
    pointFarPlaneLoc = glGetUniformLocation(shaderProgram, "pointLocFarPlane");
    pointShadowLightLoc = glGetUniformLocation(shaderProgram, "pointLoc");
    pointPos = glGetUniformLocation(shaderProgram, "pointPos");
    normalMapping = glGetUniformLocation(shaderProgram, "mappingStuff");
    heightScale = glGetUniformLocation(shaderProgram, "height_scale");
    parMap = glGetUniformLocation(shaderProgram, "parMap");

    for (int i = 0; i < 10; i++) {
        char name[32];
        sprintf_s(name, "lightPos[%d]", i);
        lightPosLoc[i] = glGetUniformLocation(shaderProgram, name);
        sprintf_s(name, "lightColour[%d]", i);
        lightColourLoc[i] = glGetUniformLocation(shaderProgram, name);
        sprintf_s(name, "lightType[%d]", i);
        lightTypeLoc[i] = glGetUniformLocation(shaderProgram, name);
        sprintf_s(name, "direction[%d]", i);
        directionT[i] = glGetUniformLocation(shaderProgram, name);
        sprintf_s(name, "cutOff[%d]", i);
        cutOff[i] = glGetUniformLocation(shaderProgram, name);
        sprintf_s(name, "outcutOff[%d]", i);
        outcutOff[i] = glGetUniformLocation(shaderProgram, name);
    }
    lightCountLoc = glGetUniformLocation(shaderProgram, "lightCount");

    for (int i = 0; i < 4; i++) {
        char name[32];
        sprintf_s(name, "lightSpaceMatrix[%d]", i);
        lightSpaceMatrixLoc[i] = glGetUniformLocation(shaderProgram, name);
        sprintf_s(name, "shadowMap[%d]", i);
        shadowMapLoc[i] = glGetUniformLocation(shaderProgram, name);
    }

    projection = glm::perspective(glm::radians(45.0f), 800.0f / 600.0f, 0.1f, 500.0f);
}
