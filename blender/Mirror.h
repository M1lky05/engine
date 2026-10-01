#pragma once
#include <glm/gtc/type_ptr.hpp>


extern glm::mat4 projectionMirror;
extern glm::mat4 mirrorView;
extern glm::vec3 origin;

extern unsigned int texture;

void mirrorSetup();
void mirrorLoop();