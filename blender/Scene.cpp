#include "Scene.h"
#include "Camera.h"
#include "Backdrop.h"
#include "Setup.h"
#include <fstream>
#include <iostream>
#include "json.hpp"
#include "DepthMap.h"

using json = nlohmann::json;

//struct SceneObject {
//    std::string meshName;
//    glm::vec3 position;
//    float rotationY;
//    glm::vec3 scale;
//    glm::vec3 tint;b
// reflectivity
// bool outlined;
//};

//struct LightObj {
//    glm::vec3 position;
//    glm::vec3 colour;
//    float strength;
//    int lightType;
//};
std::vector<SceneObject> scene;
std::vector<LightObj> lights;
std::vector<LightMesh> lightsMesh;

float lanternStength, torchStrength;

void loadScene() {

    std::ifstream file("level.json");
    if (!file) {
        std::cout << "Couldn't open level.json" << std::endl;
        return;
    }
    json data = json::parse(file);

    for (const auto& objects : data["objects"]) {
        std::string name = objects["mesh"];
        glm::vec3 position = glm::vec3(objects["position"][0], objects["position"][1], objects["position"][2]);
        float rotation = objects["rotationY"];
        glm::vec3 scale = glm::vec3(objects["scale"][0], objects["scale"][1], objects["scale"][2]);
        glm::vec3 tint = glm::vec3(objects["tint"][0], objects["tint"][1], objects["tint"][2]);
        float reflect = objects["specular"];
        bool outline = objects["outlined"];
        float refelct2 = objects["reflectivity"];
        float heightScale = objects.value("heightScale", 0.0f);

        scene.push_back({ name, position, rotation, scale, tint, reflect, outline, refelct2, heightScale});
    }
    for (const auto& l : data["lights"]) {
        std::string name = l["name"];
        glm::vec3 position = glm::vec3(l["position"][0], l["position"][1], l["position"][2]);
        glm::vec3 colour = glm::vec3(l["colour"][0], l["colour"][1], l["colour"][2]);
        bool hasDirection = l.contains("direction");
        glm::vec2 direction = glm::vec2(0.0f);
        if (hasDirection) direction = glm::vec2(l["direction"][0], l["direction"][1]);
        float strength = l["strength"];
        int lightType = l["type"];

        if (name == "torchYou") torchStrength = strength;
        if (name == "lantern") lanternStength = strength;
        lights.push_back({ name, position, colour, strength, lightType, direction, hasDirection });
        lightsMesh.push_back({ name, position, colour, lightType });
    }

}
//std::vector<SceneObject> scene = {
//
//
//
//    { "cube", glm::vec3(-3, 0, 0),  0.0f, glm::vec3(1.0f), glm::vec3(0.8f, 0.3f, 0.3f), 1.0f, false },
//    { "floor", glm::vec3(0, -1, 0), 30.0f, glm::vec3(1.0f), glm::vec3(1.0f, 1.0f, 1.0f), 0.0f, false },
//    { "cube", glm::vec3(3, 0, 0), 60.0f, glm::vec3(1.0f), glm::vec3(0.3f, 0.3f, 0.8f), 0.00f, false },
//    { "person", glm::vec3(10, -0.85, 13), 60.0f, glm::vec3(0.25f), glm::vec3(1.0f, 1.0f, 1.0f),0.00f, false },
//    { "light", glm::vec3(10, 10, 10), 60.0f, glm::vec3(0.25f), glm::vec3(1.0f, 0.8f, 0.8f),0.0f, false },
//    { "blud", glm::vec3(0,1,-10), 60.0f, glm::vec3(2.0f), glm::vec3(1.0f, 0.8f, 0.8f),0.0f, false },
//    { "bube", glm::vec3(5,1,5), 60.0f, glm::vec3(1.0f), glm::vec3(1.0f, 0.8f, 0.8f),10.0f, false },
//    { "backdrop", glm::vec3(0,0.1,0), 0.0f, glm::vec3(1.0f), glm::vec3(1.0f, 0.8f, 0.8f),0.0f, false },
//    { "moon", glm::vec3(0,0.0,0), 0.0f, glm::vec3(1.0f), glm::vec3(1.0f, 0.8f, 0.8f),0.0f, false },
//
//
//};
//std::vector<LightObj> lights = {
//    {glm::vec3(cameraPos), glm::vec3(1.0f, 0.55f, 0.2f), 10.0f, 1},
//    {glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.6f, 0.7f, 1.0f), 0.1f, 3},
//    {glm::vec3(cameraPos), glm::vec3(1.0f, 1.0f, 1.0f), 0.01f, 2},
//
//};

//struct LightMesh {
//    std::string name;
//    glm::vec3 position;
//    glm::vec3 colour;
//    glm::vec3 scale = glm::vec3(1.0f, 1.0f, 1.0f);
//};

