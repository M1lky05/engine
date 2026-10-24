#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "MeshLoader.h"
#include "Pause.h"
#include "Setup.h"
#include "Mesh.h"
#include "Shader.h"
#include "Camera.h"
#include "Window.h"
#include "Texture.h"
#include "Input.h"
#include "SkyBox.h"
#include "StencilTesting.h"
#include <iostream>
#include "Backdrop.h"
#include <fstream>
#include "Scene.h"
#include "Mirror.h"
#include "DepthMap.h"
#include "client.h"



void Setup() {


	//glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_STENCIL_TEST);
	glEnable(GL_CULL_FACE);
	glEnable(GL_FRAMEBUFFER_SRGB);
	glCullFace(GL_BACK);
	glFrontFace(GL_CCW);
	clientSetup();
	stencilSetup();
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	glfwSetCursorPosCallback(window, mouse_callback);
	buildShaderProgram();
	backSetup();
	mirrorSetup();
	buildPauseProgram();
	createWhiteTexture();
	createBlackTexture();

	skySetup();
	loadOBJ("cube", "Amalgamation.obj");
	loadOBJ("floor", "floor.obj", "floor.jpg");
	loadOBJ("person", "person.obj", "brick.jpg");
	loadOBJ("light", "lightThing.obj");
	loadOBJ("blud", "cube.obj", "bludington.jpg");
	loadOBJ("bube", "cube.obj", "container2.png", "container2_specular.png");
	loadOBJ("moon", "moonsus.obj", "moon1.png");
	loadOBJ("backdrop", "mountain.obj", "mountain_PNG16.png");
	loadOBJ("mirror", "mirror.obj", "bludington.jpg");
	loadOBJ("gun", "Untitled.obj");
	loadOBJ("playerYou", "player.obj");
	loadOBJ("playerNotYou", "player.obj");


	loadScene();
	shadowSetup();
	shadowPointSetup();
	buildShadowMaps();
	buildPointShadowMaps();
	shadowLoop();
	shadowLoopPoint();
	std::cout << "shadow maps: " << shadows.size() << std::endl;

	


}