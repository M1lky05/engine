#include "MeshLoader.h"
#include "Mesh.h"
#include "Texture.h"
#include <iostream>
#include <string>
#include <glad/glad.h>
#include <GLFW/glfw3.h>


#define TINYOBJLOADER_IMPLEMENTATION
#include "tiny_obj_loader.h"

std::string s = "items/";

void loadOBJ(const std::string& name, const char* path, const char* texPath, const char* texPath1) {
    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    std::string warn, err;

    std::string fullPath = s + path;

    if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &err, fullPath.c_str())) {
        std::cout << "\033[31m" << "Failed to load " << fullPath.c_str() << ": " << err << "\033[0m" << std::endl;
        return;
    }

    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    for (const auto& shape : shapes) {
        for (const auto& idx : shape.mesh.indices) {
            // position: 3 floats
            vertices.push_back(attrib.vertices[3 * idx.vertex_index + 0]);
            vertices.push_back(attrib.vertices[3 * idx.vertex_index + 1]);
            vertices.push_back(attrib.vertices[3 * idx.vertex_index + 2]);

            if (idx.normal_index >= 0) {
                vertices.push_back(attrib.normals[3 * idx.normal_index + 0]);
                vertices.push_back(attrib.normals[3 * idx.normal_index + 1]);
                vertices.push_back(attrib.normals[3 * idx.normal_index + 2]);
            }
            else {
                vertices.push_back(0.0f);
                vertices.push_back(1.0f);
                vertices.push_back(0.0f);
            }
            if (idx.texcoord_index >= 0) {
                vertices.push_back(attrib.texcoords[2 * idx.texcoord_index + 0]);
                vertices.push_back(attrib.texcoords[2 * idx.texcoord_index + 1]);
            }
            else {
                vertices.push_back(0.0f);
                vertices.push_back(0.0f);
            }

            indices.push_back((unsigned int)indices.size());
        }

    }

    Mesh m = uploadMesh(vertices, indices);
    m.textureID = texPath ? loadTexture((s + texPath).c_str()) : whiteTexture;
    m.specID = texPath1 ? loadTexture((s + texPath1).c_str()) : whiteTexture;
    meshCache[name] = m;

    if (m.indexCount > 0) {
        std::cout << "\033[32m[OK]\033[0m    " << name
            << "  (" << m.indexCount << " indices)" << std::endl;
    }
    else {
        std::cout << "\033[31m[FAIL]\033[0m  " << name
            << "  no geometry from " << fullPath << std::endl;
    }
}