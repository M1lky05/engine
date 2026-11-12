#pragma once
#include <string>
#include <vector>
#include <map>

struct Mesh {
    unsigned int vao = 0;
    unsigned int vbo = 0;
    unsigned int ebo = 0;
    int indexCount = 0;
    unsigned int textureID = 0;
    unsigned int specID = 0;
    unsigned int mapID = 0;
    unsigned int parMapID = 0;

};

extern std::map<std::string, Mesh> meshCache;

Mesh uploadMesh(const std::vector<float>& vertices, const std::vector<unsigned int>& indices);