#pragma once
#include  "Scene.h"

extern unsigned int lightMeshProgram, colourBufferImage, blurProgram;

void lightLoop();
void buildLightMesh();
void drawLightMesh(LightMesh& obj);
unsigned int BlurProgram();