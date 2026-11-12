#include "ShaderLoad.h"
#include "hdr.h"
#include "Shader.h"
#include <string>
#include <iostream>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

//const char* hdrVert;
//const char* hdrFrag;

unsigned int hdrProgram, hdrFBO, hdrRBO, colorBuffer[2], exposure1;
GLuint quadVAO = 0, quadVBO = 0;
float exposure;
unsigned int attachments[2] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1 };

void buildHDR() {
    exposure = 1.0;
    std::string vertStr = loadFile("hdrVert.vert");
    std::string fragStr = loadFile("hdrFrag.frag");
    const char*  hdrVert = vertStr.c_str();
    const char*  hdrFrag = fragStr.c_str();

    unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &hdrVert, NULL);
    glCompileShader(vs);
    checkShader(vs, "hdr Vertex");

    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &hdrFrag, NULL);
    glCompileShader(fs);
    checkShader(fs, "hdr Fragment");

    hdrProgram = glCreateProgram();
    glAttachShader(hdrProgram, vs);
    glAttachShader(hdrProgram, fs);
    glLinkProgram(hdrProgram);
    checkProgram(hdrProgram, "hdr Program");

    glDeleteShader(vs);
    glDeleteShader(fs);


    glGenFramebuffers(1, &hdrFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, hdrFBO);

    glGenTextures(2, colorBuffer);
    for (unsigned int i = 0; i < 2; i++) {
        glBindTexture(GL_TEXTURE_2D, colorBuffer[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, 800, 600, 0, GL_RGBA, GL_FLOAT, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i, GL_TEXTURE_2D, colorBuffer[i], 0);
    }
    glDrawBuffers(2, attachments);

    glGenRenderbuffers(1, &hdrRBO);
    glBindRenderbuffer(GL_RENDERBUFFER, hdrRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, 800, 600);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, hdrRBO);

    glBindRenderbuffer(GL_RENDERBUFFER, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cout << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!" << std::endl;

    exposure1 = glGetUniformLocation(hdrProgram, "sus");


    glBindFramebuffer(GL_FRAMEBUFFER, 0);


}
void createQuad()
{
    // x, y, u, v
    float verts[] = {
        -1.0f,  1.0f,  0.0f, 1.0f,
        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 0.0f,

        -1.0f,  1.0f,  0.0f, 1.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f,
    };

    glGenVertexArrays(1, &quadVAO);
    glGenBuffers(1, &quadVBO);

    glBindVertexArray(quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0); //position
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);

    glEnableVertexAttribArray(1); //uv
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));

    glBindVertexArray(0);
}
void hdrStuff() {
    glBindFramebuffer(GL_FRAMEBUFFER, hdrFBO);
    glStencilMask(0xFF);
    float scene[4] = { 0.1f, 0.1f, 0.1f, 1.0f };
    float bright[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glClearBufferfv(GL_COLOR, 0, scene);
    glClearBufferfv(GL_COLOR, 1, bright);
    glClear(GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

}