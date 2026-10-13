#pragma once
#include <glm/glm.hpp>
#include "Scene.h"

extern unsigned int depthMap;
extern glm::mat4 lightSpaceMatrix;

void shadowSetup();
void shadowLoopMoon(const LightObj& moon);
