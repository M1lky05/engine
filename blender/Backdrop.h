#pragma once
#include <glm/glm.hpp>
#include "Scene.h"


extern glm::vec3 positionsBack[3];
extern unsigned int backdropProgram;
extern int backV, backP, backT, backM;
extern double moonZ, moonY;


void backSetup();
double moonR();
void backDropLoop(SceneObject& obj);
void backMirrorDropLoop(SceneObject& obj);

