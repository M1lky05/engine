#include "ShaderLoad.h"
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

std::string loadFile(const char* path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cout << "Failed to open shader file: " << path << std::endl;
        return "";
    }
    std::stringstream ss;
    ss << file.rdbuf();
    return ss.str();
}
