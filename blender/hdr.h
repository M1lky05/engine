#pragma once
#include <glad/glad.h>

extern GLuint quadVAO, quadVBO;
extern unsigned int hdrProgram, hdrFBO, hdrRBO, colorBuffer[2], exposure1;
extern float exposure;
extern unsigned int attachments[2];

void buildHDR();
void createQuad();
void hdrStuff();
