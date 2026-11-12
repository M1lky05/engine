#pragma once
#include <glm/glm.hpp>

extern const char* vertSrc;

extern glm::mat4 projection;
extern unsigned int shaderProgram;
extern int modelLoc, viewLoc, projLoc, tintLoc, diffuseLoc, specMap, directionT[10], cutOff[10], outcutOff[10], ambient, samplerCube, reflectivity, lightSpaceMatrixLoc[4], shadowMapLoc[4], pointCube, pointFarPlaneLoc, pointShadowLightLoc, pointPos, normalMapping, heightScale, parMap;
extern int viewPos, specStrength;
extern int lightPosLoc[10], lightColourLoc[10], lightCountLoc, lightTypeLoc[10], meep;



void buildShaderProgram();
void checkShader(unsigned int shader, const char* label);
void checkProgram(unsigned int program, const char* label = nullptr);
