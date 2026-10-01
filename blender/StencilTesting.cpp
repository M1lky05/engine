#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "Shader.h"

const char* outlineFrag = "#version 330 core\n"
"out vec4 FragColor;\n"
"uniform vec3 colour;\n"
"void main()\n"
"{\n"
"    FragColor = vec4(colour, 1.0);\n"
"}\0";

unsigned int outlineProgram; 
int outlineVLoc, outlinePLoc, outlineCLoc, outlineMLoc;
void stencilSetup() {
    unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vertSrc, NULL);
    glCompileShader(vs);
    checkShader(vs, "Vertex");

    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &outlineFrag, NULL);
    glCompileShader(fs);
    checkShader(fs, "fragment");


    outlineProgram = glCreateProgram();
    glAttachShader(outlineProgram, vs);
    glAttachShader(outlineProgram, fs);
    glLinkProgram(outlineProgram);

    glDeleteShader(vs);
    glDeleteShader(fs);

    outlineVLoc = glGetUniformLocation(outlineProgram, "view");
    outlineMLoc = glGetUniformLocation(outlineProgram, "model");
    outlinePLoc = glGetUniformLocation(outlineProgram, "projection");
    outlineCLoc = glGetUniformLocation(outlineProgram, "colour");

}