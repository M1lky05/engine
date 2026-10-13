#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/glm.hpp>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "Shader.h"
#include "DepthMap.h"
#include "Camera.h"
#include "Scene.h"
#include "MainScene.h"
#include "Mesh.h"

const char* shadowVS = "#version 330 core\n"
"layout(location = 0) in vec3 aPos;\n"
"uniform mat4 lightSpaceMatrix;\n"
"uniform mat4 model;\n"
"void main()\n"
"{\n"
"    gl_Position = lightSpaceMatrix * model * vec4(aPos, 1.0);\n"
"}\0";

const char* shadowFS = "#version 330 core\n"
"void main()\n"
"{\n"
"}\0";

unsigned int depthFBO, shadowProgram;
int shadowLightSpaceLoc, shadowModelLoc;
const unsigned int SHADOW_WIDTH = 2048*2, SHADOW_HEIGHT = 2048*2;
unsigned int depthMap;

glm::vec3 centre;
glm::mat4 lightView;
glm::mat4 lightProj;
glm::mat4 lightSpaceMatrix;


void shadowSetup() {
	unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vs, 1, &shadowVS, NULL);
	glCompileShader(vs);
	checkShader(vs, "Shadow vertex");

	unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fs, 1, &shadowFS, NULL);
	glCompileShader(fs);
	checkShader(fs, "Shadow fragment");

	shadowProgram = glCreateProgram();
	glAttachShader(shadowProgram, vs);
	glAttachShader(shadowProgram, fs);
	glLinkProgram(shadowProgram);

	glDeleteShader(vs);
	glDeleteShader(fs);

	shadowModelLoc = glGetUniformLocation(shadowProgram, "model");
	shadowLightSpaceLoc = glGetUniformLocation(shadowProgram, "lightSpaceMatrix");

	glGenFramebuffers(1, &depthFBO);

	glGenTextures(1, &depthMap);
	glBindTexture(GL_TEXTURE_2D, depthMap);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
	float border[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);

	glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMap, 0);
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void shadowLoopMoon(const LightObj& moon) {
	centre = cameraPos;
	glm::vec3 moonDir = moon.position;
	glm::vec3 lightEye = centre + moonDir * 30.0f;
	lightView = glm::lookAt(lightEye, centre, glm::vec3(0, 0, 1));   // up axis the moon never lines up with
	lightProj = glm::ortho(-20.0f, 20.0f, -20.0f, 20.0f, 1.0f, 60.0f);
	lightSpaceMatrix = lightProj * lightView;

	glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
	glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
	glEnable(GL_DEPTH_TEST);
	glDepthMask(GL_TRUE);
	glDepthFunc(GL_LESS);
	glClear(GL_DEPTH_BUFFER_BIT);
	glUseProgram(shadowProgram);
	glUniformMatrix4fv(shadowLightSpaceLoc, 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));

	for (SceneObject& obj : scene) {
		if (obj.meshName == "backdrop" || obj.meshName == "moon" ||
			obj.meshName == "mirror" || obj.meshName == "gun") continue;

		auto it = meshCache.find(obj.meshName);
		if (it == meshCache.end()) continue;
		Mesh& mesh = it->second;

		glm::mat4 model = glm::mat4(1.0f);
		model = glm::translate(model, obj.position);
		model = glm::rotate(model, glm::radians(obj.rotationY), glm::vec3(0, 1, 0));
		model = glm::scale(model, obj.scale);
		glUniformMatrix4fv(shadowModelLoc, 1, GL_FALSE, glm::value_ptr(model));

		glBindVertexArray(mesh.vao);
		glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, 0);
	}

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, 800, 600);
}