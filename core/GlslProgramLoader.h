#pragma once
#include <string>
#include <vector>
#include"Config.h"
#include "ShaderIncludes.h"
#include "Shader.h"
#include "Program.h"

// 使用ShaderInclude, Shader, Program来加载.glsl源码、编译与链接，返回OpenGL program对象
GLuint getglslshaderprogram(const std::string& fragPath, const std::string& vertPath); 