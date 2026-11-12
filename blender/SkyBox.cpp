#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "Window.h"
#include "stb_image.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include "Camera.h"
#include "Shader.h"
#include "Mirror.h"
#include <vector>
#include "Input.h"

const char* skyV1 = "#version 330 core\n"
"layout(location = 0) in vec3 aPos;\n"
"out vec3 textureDir;\n"
"uniform mat4 view;\n"
"uniform mat4 projection;\n"
"void main()\n"
"{\n"
"    vec4 pos = projection * mat4(mat3(view)) * vec4(aPos, 1.0);\n"
"    gl_Position = pos.xyww;\n"
"    textureDir = aPos;\n"
"}\0";

const char* skyF1 = "#version 330 core\n"
"in vec3 textureDir;\n"
"out vec4 FragColor;\n"
"uniform samplerCube cubemap;\n"
"void main()\n"
"{\n"
" vec4 thing = texture(cubemap, textureDir);\n"
"    FragColor = vec4(pow(thing.rgb, vec3(1.0)), 1.0);\n"
"}\0";

unsigned int skybox, skytexture, skyvao, skyvbo;
int skyViewLoc, skyProjLoc;



float textureVert[] = {
    -0.5f, -0.5f, -0.5f,
     0.5f, -0.5f, -0.5f,
     0.5f,  0.5f, -0.5f,
     0.5f,  0.5f, -0.5f,
    -0.5f,  0.5f, -0.5f,
    -0.5f, -0.5f, -0.5f,

    -0.5f, -0.5f,  0.5f,
     0.5f, -0.5f,  0.5f,
     0.5f,  0.5f,  0.5f,
     0.5f,  0.5f,  0.5f,
    -0.5f,  0.5f,  0.5f,
    -0.5f, -0.5f,  0.5f,

    -0.5f,  0.5f,  0.5f,
    -0.5f,  0.5f, -0.5f,
    -0.5f, -0.5f, -0.5f,
    -0.5f, -0.5f, -0.5f,
    -0.5f, -0.5f,  0.5f,
    -0.5f,  0.5f,  0.5f,

     0.5f,  0.5f,  0.5f,
     0.5f,  0.5f, -0.5f,
     0.5f, -0.5f, -0.5f,
     0.5f, -0.5f, -0.5f,
     0.5f, -0.5f,  0.5f, 
     0.5f,  0.5f,  0.5f,

    -0.5f, -0.5f, -0.5f,
     0.5f, -0.5f, -0.5f,
     0.5f, -0.5f,  0.5f,
     0.5f, -0.5f,  0.5f,
    -0.5f, -0.5f,  0.5f,
    -0.5f, -0.5f, -0.5f,

    -0.5f,  0.5f, -0.5f,
     0.5f,  0.5f, -0.5f,
     0.5f,  0.5f,  0.5f,
     0.5f,  0.5f,  0.5f,
    -0.5f,  0.5f,  0.5f,
    -0.5f,  0.5f, -0.5f
};

static void checkSky(unsigned int shader, const char* label) {
    int ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, 1024, NULL, log);
        std::cout << label << " failed:\n" << log << std::endl;
    }
}

unsigned int currentSkyBox;
int width, height, nrChannels;

unsigned int daySky, nightSky, trueNightSky;

static unsigned int loadCubemap(const std::string& folder) {
    unsigned int id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_CUBE_MAP, id);

    std::vector<std::string> faces = {
        "right.jpg", "left.jpg", "top.jpg",
        "bottom.jpg", "front.jpg", "back.jpg"
    };

    stbi_set_flip_vertically_on_load(false);

    for (unsigned int i = 0; i < 6; i++) {
        std::string path = folder + faces[i];
        unsigned char* data = stbi_load(path.c_str(), &width, &height, &nrChannels, 0);
        std::cout << path << " -> " << (data ? "ok" : "FAILED")
            << " " << width << "x" << height << " ch=" << nrChannels << std::endl;
        if (data) {
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_SRGB,
                width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);

        }
        else {
            std::cout << "Cubemap face failed: " << path << std::endl;
        }
        stbi_image_free(data);
    }

    stbi_set_flip_vertically_on_load(true);

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    return id;
}
void mmdecisions();
unsigned int current;

void skySetup() {
    unsigned int skyV = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(skyV, 1, &skyV1, NULL);
    glCompileShader(skyV);
    checkSky(skyV, "Sky vertex");

    unsigned int skyF = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(skyF, 1, &skyF1, NULL);
    glCompileShader(skyF);
    checkSky(skyF, "Sky fragment");

    skybox = glCreateProgram();
    glAttachShader(skybox, skyV);
    glAttachShader(skybox, skyF);
    glLinkProgram(skybox);

    glDeleteShader(skyV);
    glDeleteShader(skyF);

    glUseProgram(skybox);
    glUniform1i(glGetUniformLocation(skybox, "cubemap"), 0);

    skyViewLoc = glGetUniformLocation(skybox, "view");
    skyProjLoc = glGetUniformLocation(skybox, "projection");

    glGenVertexArrays(1, &skyvao);
    glGenBuffers(1, &skyvbo);

    glBindVertexArray(skyvao);
    glBindBuffer(GL_ARRAY_BUFFER, skyvbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(textureVert), textureVert, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);


    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    daySky = loadCubemap("items/backdrop/day/");
    nightSky = loadCubemap("items/backdrop/night/"); 
    trueNightSky = loadCubemap("items/backdrop/trueNight/");

    current = daySky;
}

void mmdecisions() {
    current = currentSkyBox == 0 ? daySky : currentSkyBox == 1 ? nightSky : trueNightSky;
}

void skyLoop() {
    glDisable(GL_CULL_FACE);

    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);

    glUseProgram(skybox);
    glUniformMatrix4fv(skyViewLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(skyProjLoc, 1, GL_FALSE, glm::value_ptr(projection));
    

    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, current);

    glBindVertexArray(skyvao);
    glDrawArrays(GL_TRIANGLES, 0, 36);



    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);

}

void skyMirrorLoop() {
    glDisable(GL_CULL_FACE);

    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);

    glUseProgram(skybox);
    glUniformMatrix4fv(skyViewLoc, 1, GL_FALSE, glm::value_ptr(mirrorView));
    glUniformMatrix4fv(skyProjLoc, 1, GL_FALSE, glm::value_ptr(projectionMirror));
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, current);
    glBindVertexArray(skyvao);
    glDrawArrays(GL_TRIANGLES, 0, 36);

    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
}