#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>
#include "Camera.h"
#include "Renderer.h"
#include "Shader.h"
#include "SkyBox.h"
#include <glm/glm.hpp>
#include <GLFW/glfw3.h>
#include <iostream>

unsigned int fbo,rbo, mirrorFbo, mirrorRbo;
unsigned int texture, mirrrorTexture;

glm::mat4 projectionMirror;
glm::mat4 mirrorView;
glm::vec3 origin;
double angle1;
double mirrorX, mirrorZ;


void mirrorSetup() {
	glGenFramebuffers(1, &fbo);
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glGenTextures(1, &texture);
	glBindTexture(GL_TEXTURE_2D, texture);
	glGenRenderbuffers(1, &rbo);
	glBindRenderbuffer(GL_RENDERBUFFER, rbo);
	//glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, 800,600);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, 800, 600);


	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);


	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 800, 600, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);


	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);




	glGenFramebuffers(1, &mirrorFbo);
	glBindFramebuffer(GL_FRAMEBUFFER, mirrorFbo);
	glGenTextures(1, &mirrrorTexture);
	glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, mirrrorTexture);
	glGenRenderbuffers(1, &mirrorRbo);
	glBindRenderbuffer(GL_RENDERBUFFER, mirrorRbo);
	glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_DEPTH24_STENCIL8, 800, 600);

	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, mirrorRbo);

	glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, 4, GL_RGB, 800, 600, GL_TRUE);

	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D_MULTISAMPLE, mirrrorTexture, 0);



	origin = glm::vec3(0, 0, 0);
	projectionMirror = glm::perspective(glm::radians(45.0f), 800.0f / 600.0f, 0.1f, 500.0f);

	mirrorView = glm::lookAt(susblud, origin, cameraUp);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		std::cout << "mirror framebuffer incomplete" << std::endl;

	glBindFramebuffer(GL_FRAMEBUFFER, 0);

}
void okayMirror() {
	glBindFramebuffer(GL_FRAMEBUFFER, mirrorFbo);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

}
void mirrorLoop() {
		
		glBindFramebuffer(GL_READ_FRAMEBUFFER, mirrorFbo);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo);
		glBlitFramebuffer(0, 0, 800, 600, 0, 0, 800, 600, GL_COLOR_BUFFER_BIT, GL_NEAREST);
		glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(mirrorView));
		glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projectionMirror));

}
double mirrorRotation() {
	angle1 = gameTime * 0.000000000001;

	mirrorZ = std::sin(angle1);
	mirrorX = -std::cos(angle1);
	return angle1;
}