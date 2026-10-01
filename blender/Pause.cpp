#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "Window.h"
const char* pauseV = "#version 330 core\n"
"layout(location = 0) in vec3 aPos;\n"
"layout(location = 1) in vec3 aCol;\n"
"out vec3 fragColour;\n"
"void main()\n"
"{\n"
"    gl_Position = vec4(aPos, 1.0);\n"
"    fragColour = aCol;\n"
"}\0";

const char* pauseF = "#version 330 core\n"
"in vec3 fragColour;\n"
"out vec4 FragColor;\n"
"void main()\n"
"{\n"
"FragColor = vec4(fragColour, 1.0);\n"
"}\0";

float mreh[] = {
	 -0.9f,  0.9f, 0.0f,   1.0f, 0.0f, 0.0f,     
	 -0.9f, 0.8f, 0.0f,   0.0f, 1.0f, 0.0f,      
	-0.6f, 0.8f, 0.0f,   0.0f, 0.0f, 1.0f,      
	-0.6f,  0.9f, 0.0f,   1.0f, 1.0f, 0.0f,     
};
unsigned int mreh2[] = {
	0,1,2,
	0,2,3
};

unsigned int pauseProgram;
unsigned int vao,vbo,ebo;

bool paused = false;

void buildPauseProgram() {
	unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vs, 1, &pauseV, NULL);
	glCompileShader(vs);

	unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fs, 1, &pauseF, NULL);
	glCompileShader(fs);

	pauseProgram = glCreateProgram();
	glAttachShader(pauseProgram, vs);
	glAttachShader(pauseProgram, fs);
	glLinkProgram(pauseProgram);

	glDeleteShader(vs);
	glDeleteShader(fs);



	glUseProgram(pauseProgram);

	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vbo);
	glGenBuffers(1, &ebo);

	glBindVertexArray(vao);

	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(mreh), mreh, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(mreh2), mreh2, GL_STATIC_DRAW);
}
void Pause() {
	if (!paused) return;
	glDisable(GL_DEPTH_TEST);
	glUseProgram(pauseProgram);
	glBindVertexArray(vao);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
	glEnable(GL_DEPTH_TEST);
}