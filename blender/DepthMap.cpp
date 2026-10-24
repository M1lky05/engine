#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/glm.hpp>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <vector>
#include "Shader.h"
#include "DepthMap.h"
#include "Camera.h"
#include "Scene.h"
#include "MainScene.h"
#include "Mesh.h"
#include <cmath>
#include "client.h"
#include <iostream>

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

const char* shadowVSPoint = "#version 330 core\n"
"layout(location = 0) in vec3 aPos;\n"
"uniform mat4 lightSpaceMatrix;\n"
"uniform mat4 model;\n"
"void main()\n"
"{\n"
"    gl_Position = model * vec4(aPos, 1.0);\n"
"}\0";

const char* idek = "#version 330 core\n"
"layout (triangles) in;\n"
"layout(triangle_strip, max_vertices = 18) out;\n"
"uniform mat4 shadowMatrices[6];\n"
"out vec4 FragPos;\n"
"void main()\n"
"{\n"
"    for(int face = 0; face < 6; ++face){\n"
"		gl_Layer = face;\n"
"		for(int i = 0; i < 3; ++i){\n"
"		FragPos = gl_in[i].gl_Position;\n"
"		gl_Position = shadowMatrices[face] * FragPos;\n"
"		EmitVertex();\n"
"}\n"
"        EndPrimitive();\n"
"}\n"
"}\0";

const char* shadowFSPoint = "#version 330 core\n"
"in vec4 FragPos;\n"
"uniform vec3 lightPos;\n"
"uniform float far_plane;\n"
"void main()\n"
"{\n"
"float lightDistance = length(FragPos.xyz - lightPos);\n"
"lightDistance = lightDistance / 10;\n"
"gl_FragDepth = lightDistance;\n"
"}\0";

std::vector<DepthMap> shadows;
std::vector<DepthMapPoint> shadowsPoint;

unsigned int depthFBO, shadowProgram, shadowProgram2;
int shadowLightSpaceLoc, shadowModelLoc, shadowModelLocPoint, pointLoc;
int shadowMatricesLoc[6], farPlaneLoc;   // FIX: real names of the point uniforms ("lightSpaceMatrixPoint" didn't exist)
const unsigned int SHADOW_WIDTH = 2048 * 2, SHADOW_HEIGHT = 2048 * 2;

unsigned int genny() {
	unsigned int TextureID;
	glGenTextures(1, &TextureID);
	glBindTexture(GL_TEXTURE_2D, TextureID);

	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
	float border[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
	return TextureID;
}

DepthMapPoint gennyPoint(int i, std::string mreh) {
	DepthMapPoint d;

	unsigned int TextureID;
	glGenTextures(1, &TextureID);
	glBindTexture(GL_TEXTURE_CUBE_MAP, TextureID);

	for (unsigned int face = 0; face < 6; ++face)   // FIX: was "i", which hid the light index parameter i
		glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);

	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
	// FIX: removed the GL_TEXTURE_2D border line - it changed whatever 2D texture was bound, not this cubemap

	d.depthMap = TextureID;
	d.lightSpaceMatrix = glm::mat4(1.0f);
	d.index = i;
	d.attchedBlud = mreh;
	return d;
}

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
	checkProgram(shadowProgram);

	glDeleteShader(vs);
	glDeleteShader(fs);

	shadowModelLoc = glGetUniformLocation(shadowProgram, "model");
	shadowLightSpaceLoc = glGetUniformLocation(shadowProgram, "lightSpaceMatrix");

	glGenFramebuffers(1, &depthFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void shadowPointSetup() {
	unsigned int vs2 = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vs2, 1, &shadowVSPoint, NULL);
	glCompileShader(vs2);
	checkShader(vs2, "Point shadow vertex");                 // FIX: own label so errors say which shader

	unsigned int gs2 = glCreateShader(GL_GEOMETRY_SHADER);   // FIX: idek was written but never compiled
	glShaderSource(gs2, 1, &idek, NULL);
	glCompileShader(gs2);
	checkShader(gs2, "Point shadow geometry");

	unsigned int fs2 = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fs2, 1, &shadowFSPoint, NULL);
	glCompileShader(fs2);
	checkShader(fs2, "Point shadow fragment");

	shadowProgram2 = glCreateProgram();
	glAttachShader(shadowProgram2, vs2);
	glAttachShader(shadowProgram2, gs2);                     // FIX: ...or attached
	glAttachShader(shadowProgram2, fs2);
	glLinkProgram(shadowProgram2);
	checkProgram(shadowProgram2);

	glDeleteShader(vs2);
	glDeleteShader(gs2);
	glDeleteShader(fs2);

	shadowModelLocPoint = glGetUniformLocation(shadowProgram2, "model");
	pointLoc = glGetUniformLocation(shadowProgram2, "lightPos");
	farPlaneLoc = glGetUniformLocation(shadowProgram2, "far_plane");          // FIX: was never looked up
	for (int f = 0; f < 6; f++) {                                              // FIX: the geometry shader's real uniform name
		char name[32];
		sprintf_s(name, "shadowMatrices[%d]", f);
		shadowMatricesLoc[f] = glGetUniformLocation(shadowProgram2, name);
	}
}

void buildShadowMaps() {
	for (DepthMap& s : shadows) glDeleteTextures(1, &s.depthMap);
	shadows.clear();

	for (int i = 0; i < (int)lights.size() && i < 4; i++) {
		if (lights[i].lightType == 1) continue;
		DepthMap d;
		d.depthMap = genny();
		d.lightSpaceMatrix = glm::mat4(1.0f);
		d.index = i;
		d.attchedBlud = lights[i].name;
		shadows.push_back(d);
	}

	for (DepthMap& sus : shadows) std::cout << sus.index << ": " << sus.attchedBlud << "\n";
}

void buildPointShadowMaps() {
	for (DepthMapPoint& sP : shadowsPoint) glDeleteTextures(1, &sP.depthMap);
	shadowsPoint.clear();

	for (int i = 0; i < (int)lights.size(); i++) {
		if (lights[i].lightType == 2 || lights[i].lightType == 3) continue;
		DepthMapPoint d = gennyPoint(i, lights[i].name);
		shadowsPoint.push_back(d);
	}
	for (DepthMapPoint& susPoint : shadowsPoint) std::cout << susPoint.index << ": " << susPoint.attchedBlud << "\n";
}

void shadowLoop() {
	glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
	glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
	glEnable(GL_DEPTH_TEST);
	glDepthMask(GL_TRUE);
	glDepthFunc(GL_LESS);
	glUseProgram(shadowProgram);

	for (DepthMap& s : shadows) {
		const LightObj& light = lights[s.index];

		if (light.lightType == 3) {
			glm::vec3 dir = light.position;
			glm::vec3 eye = cameraPos + dir * 30.0f;
			glm::mat4 v = glm::lookAt(eye, cameraPos, glm::vec3(0, 0, 1));
			glm::mat4 p = glm::ortho(-20.0f, 20.0f, -20.0f, 20.0f, 1.0f, 60.0f);
			s.lightSpaceMatrix = p * v;
		}
		else {
			glm::vec3 dir = cameraFront;
			if (light.name == "torchNotYou") {
				float y = glm::radians(yawNotMe);
				float p = glm::radians(pitchNotMe);
				dir = glm::vec3(cos(y) * cos(p), sin(p), sin(y) * cos(p));
			}
			if (light.hasDirection) {
				float y = glm::radians(light.direction.x);
				float p = glm::radians(light.direction.y);
				dir = glm::vec3(cos(y) * cos(p), sin(p), sin(y) * cos(p));
			}
			dir = glm::normalize(dir);

			glm::vec3 upAxis = (std::abs(dir.y) > 0.99f) ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0);

			glm::vec3 pos = light.position;
			glm::mat4 v = glm::lookAt(pos, pos + dir, upAxis);
			glm::mat4 p = glm::perspective(glm::radians(50.0f), 1.0f, 0.1f, 30.0f);
			s.lightSpaceMatrix = p * v;
		}

		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, s.depthMap, 0);
		glClear(GL_DEPTH_BUFFER_BIT);
		glUniformMatrix4fv(shadowLightSpaceLoc, 1, GL_FALSE, glm::value_ptr(s.lightSpaceMatrix));

		for (SceneObject& obj : scene) {
			if (obj.meshName == "backdrop" || obj.meshName == "moon" || obj.meshName == "mirror" || obj.meshName == "gun") continue;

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
	}

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, 800, 600);
}

void shadowLoopPoint() {
	glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
	glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
	glEnable(GL_DEPTH_TEST);
	glDepthMask(GL_TRUE);
	glDepthFunc(GL_LESS);
	glUseProgram(shadowProgram2);                       // FIX: was shadowProgram (the 2D one)

	for (DepthMapPoint& s : shadowsPoint) {
		const LightObj& light = lights[s.index];

		float aspect = (float)SHADOW_WIDTH / (float)SHADOW_HEIGHT;
		float nearPlane = 1.0f;                         // FIX: "near"/"far" are macros in Windows headers - can break the build
		float farPlane = 10.0f;
		s.lightSpaceMatrix = glm::perspective(glm::radians(90.0f), aspect, nearPlane, farPlane);
		std::vector<glm::mat4> shadowTransforms;
		// FIX: light.position instead of the hard-coded lights[5]
		shadowTransforms.push_back(s.lightSpaceMatrix * glm::lookAt(light.position, light.position + glm::vec3(1.0, 0.0, 0.0), glm::vec3(0.0, -1.0, 0.0)));
		shadowTransforms.push_back(s.lightSpaceMatrix * glm::lookAt(light.position, light.position + glm::vec3(-1.0, 0.0, 0.0), glm::vec3(0.0, -1.0, 0.0)));
		shadowTransforms.push_back(s.lightSpaceMatrix * glm::lookAt(light.position, light.position + glm::vec3(0.0, 1.0, 0.0), glm::vec3(0.0, 0.0, 1.0)));
		shadowTransforms.push_back(s.lightSpaceMatrix * glm::lookAt(light.position, light.position + glm::vec3(0.0, -1.0, 0.0), glm::vec3(0.0, 0.0, -1.0)));
		shadowTransforms.push_back(s.lightSpaceMatrix * glm::lookAt(light.position, light.position + glm::vec3(0.0, 0.0, 1.0), glm::vec3(0.0, -1.0, 0.0)));
		shadowTransforms.push_back(s.lightSpaceMatrix * glm::lookAt(light.position, light.position + glm::vec3(0.0, 0.0, -1.0), glm::vec3(0.0, -1.0, 0.0)));

		glUniform3fv(pointLoc, 1, glm::value_ptr(light.position)); 
		for (int i = 0; i < 6; i++) {
			glUniformMatrix4fv(shadowMatricesLoc[i], 1, GL_FALSE, glm::value_ptr(shadowTransforms[i]));
		}
		s.lightPointPos = light.position;

		glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, s.depthMap, 0);
		glClear(GL_DEPTH_BUFFER_BIT);
		// FIX: removed the upload to shadowLightSpaceLoc - that location belongs to shadowProgram, not this one

		for (SceneObject& obj : scene) {
			if (obj.meshName == "backdrop" || obj.meshName == "moon" || obj.meshName == "mirror" || obj.meshName == "gun") continue;

			auto it = meshCache.find(obj.meshName);
			if (it == meshCache.end()) continue;
			Mesh& mesh = it->second;

			glm::mat4 model = glm::mat4(1.0f);
			model = glm::translate(model, obj.position);
			model = glm::rotate(model, glm::radians(obj.rotationY), glm::vec3(0, 1, 0));
			model = glm::scale(model, obj.scale);
			glUniformMatrix4fv(shadowModelLocPoint, 1, GL_FALSE, glm::value_ptr(model));   // FIX: point program's location

			glBindVertexArray(mesh.vao);
			glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, 0);
		}
	}

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, 800, 600);
}