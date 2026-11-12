#pragma once

extern unsigned int whiteTexture, blackTexture, flatNormalTexture;

unsigned int loadTexture(const char* texPath);
void createWhiteTexture();
void createBlackTexture();
void createFlatNormal();
