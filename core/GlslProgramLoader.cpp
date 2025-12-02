#include "GlslProgramLoader.h"


using namespace GLSLPT;

GLuint getglslshaderprogram(const std::string& fragPath, const std::string& vertPath) {
    // 1. 加载并展开 GLSL 源码
    auto vertSrc = ShaderInclude::load(vertPath);
    auto fragSrc = ShaderInclude::load(fragPath);

    // 2. 编译顶点和片段着色器
    Shader vertShader(vertSrc, GL_VERTEX_SHADER);
    Shader fragShader(fragSrc, GL_FRAGMENT_SHADER);

    // 3. 链接为程序
    std::vector<Shader> shaders = { vertShader, fragShader };
    Program* program = new Program(shaders);

    // 返回 OpenGL 程序对象 ID
    return program->getObject();
} 