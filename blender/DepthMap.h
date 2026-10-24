#pragma once
#include <glm/glm.hpp>
#include <vector>                       
#include "Scene.h"

struct DepthMap {
	unsigned int depthMap;
	glm::mat4 lightSpaceMatrix;      
	int index;
	std::string attchedBlud;
};
struct DepthMapPoint {
	unsigned int depthMap;
	glm::mat4 lightSpaceMatrix;
	int index;
	std::string attchedBlud;
	float far_plane;
	glm::vec3 lightPointPos;
};

extern std::vector<DepthMap> shadows;
extern std::vector<DepthMapPoint> shadowsPoint;

void shadowSetup();
void shadowPointSetup();
void buildShadowMaps();
void buildPointShadowMaps();
void shadowLoop();
void shadowLoopPoint();