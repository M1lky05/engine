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

std::vector<DepthMap> shadows;

unsigned int depthFBO, shadowProgram;
int shadowLightSpaceLoc, shadowModelLoc;
const unsigned int SHADOW_WIDTH = 2048*2, SHADOW_HEIGHT = 2048 * 2;   // FIX: 4096² was ~64 MB per map; 2048 is ~16 MB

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
	// FIX: removed the FBO attach here - it only lasted until the next texture replaced it;
	//      each pass now attaches its own texture in shadowLoopMoon
	return TextureID;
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
	checkProgram(shadowProgram);                        // FIX: link failures were silent (gotcha #15)

	glDeleteShader(vs);
	glDeleteShader(fs);

	shadowModelLoc = glGetUniformLocation(shadowProgram, "model");
	shadowLightSpaceLoc = glGetUniformLocation(shadowProgram, "lightSpaceMatrix");

	glGenFramebuffers(1, &depthFBO);
	glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);        // FIX: draw/read buffer settings moved here, set once for the FBO
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void buildShadowMaps() {
	for (DepthMap& s : shadows) glDeleteTextures(1, &s.depthMap);
	shadows.clear();

	for (int i = 0; i < (int)lights.size() && i < 4; i++) {   // only the first 3 lights in the JSON
		if (lights[i].lightType == 1) continue;                // the lantern never gets a map
		DepthMap d;
		d.depthMap = genny();
		d.lightSpaceMatrix = glm::mat4(1.0f);
		d.index = i;                                           // slot = the light's own position
		shadows.push_back(d);
	}
}

void shadowLoopMoon() {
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
				// FIX: work out THIS light's aim, same rules as lightLoop, instead of cameraFront for all
				glm::vec3 dir = cameraFront;                                   // torchYou
				if (light.name == "torchNotYou") {
					float y = glm::radians(yawNotMe);
					float p = glm::radians(pitchNotMe);
					dir = glm::vec3(cos(y) * cos(p), sin(p), sin(y) * cos(p));
				}
				if (light.hasDirection) {
					float y = glm::radians(light.direction.x);                 // FIX: x = yaw
					float p = glm::radians(light.direction.y);                 // FIX: y = pitch
					dir = glm::vec3(cos(y) * cos(p), sin(p), sin(y) * cos(p));
				}
				dir = glm::normalize(dir);

				// FIX: cameraUp breaks for a light pointing straight up/down (NaN) - pick a safe axis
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