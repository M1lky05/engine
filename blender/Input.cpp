#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "Input.h"
#include <iostream>
#include "Window.h"
#include "Pause.h"
#include "Scene.h"
#include "Camera.h"
#include "Renderer.h"
#include "Skybox.h"
#include "DepthMap.h"
#include "hdr.h"

bool sun = false;
bool lantern = true;
bool flash = false;
float flashSend = 0.0f;
int thing = 0;
void Input() {

    static bool spaceWasDown = false;

    bool spaceIsDown = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
    if (spaceIsDown && !spaceWasDown) {
        paused = !paused;
        if (paused) {
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        }
        else {
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            firstMouse = true;
        }
    }
    spaceWasDown = spaceIsDown;

    static bool eWasDown = false;

    bool eIsDown = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
    if (eIsDown && !eWasDown) {
        sun = !sun;
    }
    eWasDown = eIsDown;


    static bool tWasDown = false;
    bool tIsDown = glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS;
    if (tIsDown && !tWasDown) {
        lantern = !lantern;
    }
    tWasDown = tIsDown;
    lantern == false ? lights[4].strength = lanternStength : lights[4].strength = 0.0f;


    static bool fWasDown = false;
    bool fIsDown = glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS;
    if (fIsDown && !fWasDown) {
        flash = !flash;

    }
    fWasDown = fIsDown;
    flash == false ? flashSend = 0.0f : flashSend = 1.0f;
    flash == false ? lights[1].strength = 0.0f : lights[1].strength = torchStrength;

    static bool lWasDown = false;
    bool lIsDown = glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS;
    if (lIsDown && !lWasDown) {
        scene.clear();
        lights.clear();
        loadScene();
        shadows.clear();
        buildShadowMaps();
        buildPointShadowMaps();

    }
    lWasDown = lIsDown;

    static bool nWasDown = false;
    bool nIsDown = glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS;
    if (nIsDown && !nWasDown) {
        currentSkyBox = (currentSkyBox + 1) % 3;
        mmdecisions();
    }
    nWasDown = nIsDown;


    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) {
        exposure = exposure + 0.005;
        std::cout << exposure<<"\n";
    }
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) {
        exposure = exposure - 0.005;
        std::cout << exposure<<"\n";
    }

    static bool kWasDown = false;
    bool kIsDown = glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS;
    if (kIsDown && !kWasDown) {
        thing++;
        int breh = thing % 2;
        sus = breh;
        std::cout<<"colourBuffer: " << sus <<"\n";
    }
    kWasDown = kIsDown;
}
