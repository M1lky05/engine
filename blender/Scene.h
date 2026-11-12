#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include "Setup.h"
extern float lanternStength, torchStrength;

struct SceneObject {
    std::string meshName;
    glm::vec3 position;
    float rotationY;
    glm::vec3 scale;
    glm::vec3 tint;
    float specularStrength;
    bool outlined;
    float reflectivity = 0.0f;
    float heightScale = 0.0f;
};
struct LightObj {
    std::string name;
    glm::vec3 position;
    glm::vec3 colour;
    float strength;
    int lightType;
    glm::vec2 direction;
    bool hasDirection;
};
struct LightMesh {
    std::string name;
    glm::vec3 position;
    glm::vec3 colour;
    int lightType;
};

extern std::vector<SceneObject> scene;
extern std::vector<LightObj> lights;
extern std::vector<LightMesh> lightsMesh;


void loadScene();
void sceneLoop();