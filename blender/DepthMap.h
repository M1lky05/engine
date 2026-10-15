#pragma once
#include <glm/glm.hpp>
#include <vector>                       
#include "Scene.h"

struct DepthMap {
	unsigned int depthMap;
	glm::mat4 lightSpaceMatrix;
	int lightIndex;                     
	int slot;                          
};

extern std::vector<DepthMap> shadows;

void shadowSetup();
void buildShadowMaps();                
void shadowLoopMoon();