#include "MeshLoader.h"
#include "Mesh.h"
#include "Texture.h"
#include <iostream>
#include <string>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

void computeTangents(
    glm::vec3 p1,
    glm::vec3 p2,
    glm::vec3 p3,
    glm::vec2 uv1,
    glm::vec2 uv2,
    glm::vec2 uv3,
    glm::vec3& T,
    glm::vec3& B
)
{
    glm::vec3 e1 = p2 - p1;
    glm::vec3 e2 = p3 - p1;
    glm::vec2 d1 = uv2 - uv1;
    glm::vec2 d2 = uv3 - uv1;

    float f = 1.0f / (d1.x * d2.y - d2.x * d1.y);

    T = glm::normalize(f * (d2.y * e1 - d1.y * e2));
    B = glm::normalize(f * (-d2.x * e1 + d1.x * e2));
}


#define TINYOBJLOADER_IMPLEMENTATION
#include "tiny_obj_loader.h"

std::string s = "items/";


void loadOBJ(const std::string& name, const char* path,int check, const char* texPath, const char* texPath1, const char* texPath2, const char* texPath3) {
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
        const auto& ids = shape.mesh.indices;

        for (size_t t = 0; t + 2 < ids.size(); t += 3) {
            glm::vec3 p[3], n[3];
            glm::vec2 uv[3];

            // step 1: read the three corners of this triangle
            for (int k = 0; k < 3; k++) {
                const auto& idx = ids[t + k];

                p[k] = glm::vec3(
                    attrib.vertices[3 * idx.vertex_index + 0],
                    attrib.vertices[3 * idx.vertex_index + 1],
                    attrib.vertices[3 * idx.vertex_index + 2]);

                if (idx.normal_index >= 0)
                    n[k] = glm::vec3(
                        attrib.normals[3 * idx.normal_index + 0],
                        attrib.normals[3 * idx.normal_index + 1],
                        attrib.normals[3 * idx.normal_index + 2]);
                else
                    n[k] = glm::vec3(0.0f, 1.0f, 0.0f);
                float uvScale = (name == "woman2") ? 16.0f : 1.0f;   // use the exact name from level.json

                if (idx.texcoord_index >= 0)
                    uv[k] = glm::vec2(
                    attrib.texcoords[2 * idx.texcoord_index + 0],
                    attrib.texcoords[2 * idx.texcoord_index + 1]) * uvScale;
                else
                    uv[k] = glm::vec2(0.0f, 0.0f);
            }

            // step 2: one tangent and bitangent for the whole triangle
            glm::vec3 T, B;
            computeTangents(p[0], p[1], p[2], uv[0], uv[1], uv[2], T, B);

            // step 3: push the three vertices, each with the same T and B
            for (int k = 0; k < 3; k++) {
                vertices.push_back(p[k].x);  vertices.push_back(p[k].y);  vertices.push_back(p[k].z);
                vertices.push_back(n[k].x);  vertices.push_back(n[k].y);  vertices.push_back(n[k].z);
                vertices.push_back(uv[k].x); vertices.push_back(uv[k].y);
                vertices.push_back(T.x);     vertices.push_back(T.y);     vertices.push_back(T.z);
                vertices.push_back(B.x);     vertices.push_back(B.y);     vertices.push_back(B.z);

                indices.push_back((unsigned int)indices.size());
            }
        }
    }

    Mesh m = uploadMesh(vertices, indices);
    m.textureID = texPath ? loadTexture((s + texPath).c_str()) : whiteTexture;
    m.specID = whiteTexture;
    m.mapID = flatNormalTexture;   
    if (check == 1 || check == 3) m.specID = texPath1 ? loadTexture((s + texPath1).c_str()) : whiteTexture;
    if (check == 2) m.mapID = texPath1 ? loadTexture((s + texPath1).c_str()) : flatNormalTexture;
    if (check == 3) m.mapID = texPath2 ? loadTexture((s + texPath2).c_str()) : flatNormalTexture;
    if (check == 4) { 
        m.mapID = texPath1 ? loadTexture((s + texPath1).c_str()) : flatNormalTexture; 
        m.parMapID = texPath2 ? loadTexture((s + texPath2).c_str()) : flatNormalTexture;
    }
    if (check == 5) { 
        m.specID = texPath1 ? loadTexture((s + texPath1).c_str()) : whiteTexture;
        m.mapID = texPath2 ? loadTexture((s + texPath2).c_str()) : flatNormalTexture;
        m.parMapID = texPath3 ? loadTexture((s + texPath3).c_str()) : blackTexture;
    }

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

//0 = neither
//1 = spec
//2 = mapping
//3=spec map
//4 = map parallax
//5 = all
