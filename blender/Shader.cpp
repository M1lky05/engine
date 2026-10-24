#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>

#include <glm/glm.hpp>
#include <GLFW/glfw3.h>
#include <iostream>
#include "Shader.h"
#include "Camera.h"

const char* vertSrc = "#version 330 core\n"
"layout(location = 0) in vec3 aPos;\n"
"layout(location = 1) in vec3 aNormal;\n"
"layout(location = 2) in vec2 texCoord;\n"
"out vec3 fragNormal;\n"
"out vec2 texCoords;\n"
"out vec3 FragPos;\n"
"out vec4 FragPosLightSpace[4];\n"
"uniform mat4 model;\n"
"uniform mat4 view;\n"
"uniform mat4 projection;\n"
"uniform mat4 lightSpaceMatrix[4];\n"
"void main()\n"
"{\n"
"    FragPos = vec3(model * vec4(aPos, 1.0));\n"
"    gl_Position = projection * view * vec4(FragPos, 1.0);\n"
"    fragNormal = transpose(inverse(mat3(model))) * aNormal;\n"
"    texCoords = texCoord;\n"
"    FragPosLightSpace[0] = lightSpaceMatrix[0] * vec4(FragPos, 1.0);\n"
"    FragPosLightSpace[1] = lightSpaceMatrix[1] * vec4(FragPos, 1.0);\n"
"    FragPosLightSpace[2] = lightSpaceMatrix[2] * vec4(FragPos, 1.0);\n"
"    FragPosLightSpace[3] = lightSpaceMatrix[3] * vec4(FragPos, 1.0);\n"
"}\0";

const char* fragSrc = "#version 330 core\n"
"in vec3 fragNormal;\n"
"in vec2 texCoords;\n"
"in vec3 FragPos;\n"
"in vec4 FragPosLightSpace[4];\n"
"out vec4 FragColor;\n"
"uniform sampler2D diffuseMap;\n"
"uniform sampler2D specMap;\n"
"uniform vec3 viewPos;\n"
"uniform vec3 lightPos[10];\n"
"uniform vec3 lightColour[10];\n"
"uniform vec3 direction[10];\n"
"uniform vec3 pointPos;\n"
"uniform float cutOff[10];\n"
"uniform float outcutOff[10];\n"
"uniform float reflectivity;\n"
"uniform float pointLocFarPlane;\n"
"uniform int pointLoc;\n"
"uniform samplerCube cubemap;\n"
"uniform sampler2D shadowMap[4];\n"
"uniform samplerCube pointShadow;\n"
"uniform int lightType[10];\n"
"uniform float ambient;\n"
"uniform int lightCount;\n"
"uniform int meep;\n"
"uniform vec3 tint;\n"
"uniform float specStrength;\n"
"float ShadowCalculation(vec4 fragPosLightSpace, sampler2D map)\n"
"{\n"
"    vec3 proj = fragPosLightSpace.xyz / fragPosLightSpace.w;\n"
"    proj = proj * 0.5 + 0.5;\n"
"    if (proj.z > 1.0) return 0.0;\n"
"    float bias = 0.001;\n"
"    float shadow = 0.0;\n"
"    vec2 texelSize = 1.0 / textureSize(map, 0);\n"
"    for (int x = -1; x <= 1; x++)\n"
"        for (int y = -1; y <= 1; y++)\n"
"        {\n"
"            float pcf = texture(map, proj.xy + vec2(x, y) * texelSize).r;\n"
"            shadow += (proj.z - bias > pcf) ? 1.0 : 0.0;\n"
"        }\n"
"    return shadow / 9.0;\n"
"}\n"
"float ShadowCalculationPoint(vec3 fragPos, samplerCube map)\n"
"{\n"
"   vec3 fragToLight = fragPos - pointPos;\n"
"   float closestDepth = texture(map, fragToLight).r;\n"
"closestDepth *= pointLocFarPlane;\n"
"float currentDepth = length(fragToLight);\n"
"float bias = 0.05;\n"
"float shadow = currentDepth -  bias > closestDepth ? 1.0 : 0.0;\n"
"return shadow;\n"
"}\n"
"void main()\n"
"{\n"
"float s0 = ShadowCalculation(FragPosLightSpace[0], shadowMap[0]);\n"
"float s1 = ShadowCalculation(FragPosLightSpace[1], shadowMap[1]);\n"
"float s2 = ShadowCalculation(FragPosLightSpace[2], shadowMap[2]);\n"
"float s3 = ShadowCalculation(FragPosLightSpace[3], shadowMap[3]);\n"
"float sp0 = ShadowCalculationPoint(FragPos, pointShadow);\n"
"    vec3 norm = normalize(fragNormal);\n"
"    vec3 viewDir = normalize(viewPos - FragPos);\n"
"    vec3 R = reflect(-viewDir, normalize(fragNormal));\n"
"    vec3 lighting = vec3(0.0);\n"
"    float specMask = texture(specMap, texCoords * meep).r;\n"
"    for (int i = 0; i < lightCount; i++)\n"
"    {\n"
"        vec3 light = lightPos[i] - FragPos;\n"
"        float lightDist = length(light);\n"
"        vec3 lightDir = light / lightDist;\n"
"        float lightAtten = 1.0;\n"
"        if (lightType[i] == 1)\n"
"        {\n"
"            float range = 10.0;\n"
"            float brightness = 0.045;\n"
"            float window = clamp(1.0 - pow(lightDist / range, 4.0), 0.0, 1.0);\n"
"            lightAtten = brightness * (window * window) / (1.0 + lightDist * lightDist);\n"
//"            float range = 6.0;\n"
//"            float maxBright = 0.2;\n"
//"            float window = clamp(1.0 - pow(lightDist / range, 4.0), 0.0, 1.0);\n"
//"            lightAtten = min(maxBright, (window * window) / (1.0 + lightDist * lightDist));\n"
"        }\n"
"        if (lightType[i] == 3)\n"
"        {\n"
"lightDir = normalize(lightPos[i]);\n"
"        }\n"
"        float intensity = 1.0;\n"
"        if (lightType[i] == 2)\n"
"        {\n"
"            float theta = dot(lightDir, normalize(-direction[i]));\n"
"            float epsilon = cutOff[i] - outcutOff[i];\n"
"             float t = clamp((theta - outcutOff[i]) / epsilon, 0.0, 1.0);\n"
"            intensity = t * t;\n"
"             intensity = max(intensity, 0.007);\n"  
"float range = 30.0;\n"
"float window = clamp(1.0 - pow(lightDist / range, 4.0), 0.0, 1.0);\n"
             "lightAtten = window * window / (1.0 + lightDist * lightDist * 0.01);\n"
"        }\n"
"        vec3 halfway = normalize(lightDir + viewDir);\n"
"        float lit = max(dot(norm, lightDir), 0.0);\n"
"        float spec = pow(max(dot(norm, halfway), 0.0), 32.0);\n"
"vec3 ligcolgam = pow(lightColour[i], vec3(2.2));\n"
"        float shadowFactor = 1.0;\n"                                  // FIX: default = no shadow (lantern, point lights)
"            if (i == 0) shadowFactor = 1.0 - s0;\n"
"            if (i == 1) shadowFactor = 1.0 - s1;\n"
"            if (i == 2) shadowFactor = 1.0 - s2;\n"
"            if (i == 3) shadowFactor = 1.0 - s3;\n"
"            if (i == pointLoc) shadowFactor = 1.0 - sp0;\n"
"        lighting += ligcolgam * (0.7 * lit + specStrength * spec * specMask) * lightAtten * intensity * shadowFactor;\n"
"    }\n"
"       vec3 reflected = texture(cubemap, R).rgb;\n"
"float gamma = 2.2;\n"
"    vec3 texColour = pow(texture(diffuseMap, texCoords * meep).rgb, vec3(gamma));\n"
//"    vec3 texColour = texture(diffuseMap, texCoords * meep).rgb;\n"
"       vec3 surface = mix(texColour, reflected, reflectivity);\n"
"vec3 thing = pow(tint, vec3(2.2));\n"
"    vec3 colour = surface * thing * (ambient + lighting);\n"
"    FragColor = vec4(colour, 1.0);\n"
"}\0";

glm::mat4 projection;
unsigned int shaderProgram;
int modelLoc, viewLoc, projLoc, tintLoc, diffuseLoc, specMap, directionT[10], cutOff[10], outcutOff[10], ambient, samplerCube, reflectivity, shadowMapLoc[4], lightSpaceMatrixLoc[4], pointCube, pointFarPlaneLoc, pointShadowLightLoc, pointPos;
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
}

void checkProgram(unsigned int program) {
    int ok;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(program, 1024, NULL, log);
        std::cout << "Link failed:\n" << log << std::endl;
    }
}

void buildShaderProgram() {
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