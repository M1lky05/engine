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
#include "hdr.h"
#include "Lights.h"


void Setup() {


	//glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_STENCIL_TEST);
	glEnable(GL_CULL_FACE);
	glEnable(GL_FRAMEBUFFER_SRGB);
	glCullFace(GL_BACK);
	glFrontFace(GL_CCW);
	clientSetup();
	buildShaderProgram();
	stencilSetup();
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	glfwSetCursorPosCallback(window, mouse_callback);
	backSetup();
	mirrorSetup();
	buildPauseProgram();
	buildLightMesh();
	buildHDR();
	createQuad();
	createWhiteTexture();
	createBlackTexture();
	createFlatNormal();

	skySetup();
	loadOBJ("cube", "Amalgamation.obj", 0);
	loadOBJ("floor", "floor.obj",0,  "floor.jpg");
	loadOBJ("person", "person.obj",0, "brick.jpg");
	loadOBJ("light", "lightThing.obj",0);
	loadOBJ("blud", "cube.obj",0, "bludington.jpg");
	loadOBJ("bube", "cube.obj",1, "container2.png", "container2_specular.png");
	loadOBJ("moon", "moonsus.obj",0, "moon1.png");
	loadOBJ("backdrop", "mountain.obj",0, "mountain_PNG16.png");
	loadOBJ("mirror", "mirror.obj",0, "bludington.jpg");
	loadOBJ("gun", "Untitled.obj",2, "Material_44_baseColor.png", "Material_44_normal.png");
	loadOBJ("playerYou", "player.obj",0);
	loadOBJ("playerNotYou", "player.obj",0);
	loadOBJ("brickWall", "mirror.obj", 2, "brickwall.jpg", "normalMapping.jpg");
	//loadOBJ("gunStill", "Untitled.obj", 2, "Material_44_baseColor.png", "Material_44_normal.png");
	//loadOBJ("woman1", "womanLessTriangles.obj", 0, "material_0_baseColor.png");
	//loadOBJ("woman2", "womanMuchTriangles.obj", 0, "tripo_mat_5f1c46cf_baseColor.jpeg");
	//loadOBJ("woman2", "womanAvgTriangles.obj", 0, "womrehen.png");
	loadOBJ("mapTest", "norMapTest.obj", 2, "None_baseColor.png", "None_normal.png");
	loadOBJ("mapTest2", "norMapTest.obj", 2, "bricks2.jpg", "None_normal.png");
	loadOBJ("mapTest3", "mirror.obj", 4, "bricks2.jpg", "bricks2_normal.jpg", "bricks2_disp.jpg");
	loadOBJ("mapTest4", "mirror.obj", 4, "wood.png", "toy_box_normal.png", "toy_box_disp.png");
	loadOBJ("tunnel", "tunnel.obj", 2, "wood.png", "Wall_Inside_co_normal.png");




	loadScene();
	shadowSetup();
	shadowPointSetup();
	buildShadowMaps();
	buildPointShadowMaps();
	shadowLoop();
	shadowLoopPoint();
	std::cout << "shadow maps: " << shadows.size() << std::endl;

	


}

//0 = neither
//1 = spec
//2 = mapping
//3=spec map
//4 = map parallax
//5 = all