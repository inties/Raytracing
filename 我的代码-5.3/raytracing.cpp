#define GLEW_STATIC
#include <glew/glew.h>
#include <GLFW/glfw3.h>
#define STB_IMAGE_IMPLEMENTATION

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <Shader.h>
#include <camera.h>
#include <Utils.h>

#include <iostream>
#include <Model.h>
#include <Mesh.h>
#include <textureloader.h>
#include <vertexAtriLoader.h>
#include <GeometryData.h>
#include <fstream>  
#include <sstream>  
#include"triangle.h"
#include"BVH.h"
#include<Utils.h>
#include<Camera.h>
using glm::vec3;

void APIENTRY glDebugOutput(GLenum source,
    GLenum type,
    unsigned int id,
    GLenum severity,
    GLsizei length,
    const char* message,
    const void* userParam);
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow* window);

unsigned int loadTexture(const char* path);
unsigned int loadCubemap(vector<std::string> faces);


const unsigned int SCR_WIDTH = 2000;
const unsigned int SCR_HEIGHT = 1400;



Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;


float deltaTime = 0.0f;
float lastFrame = 0.0f;
int idx = 1;  // 添加idx变量，初始值为1

void readObj_1(const std::string& filepath, std::vector<Triangle>& triangles) {
    std::ifstream fin(filepath);
    std::string line;
    if (!fin.is_open()) {
        std::cout << "文件 " << filepath << " 无法打开" << std::endl;
        return;
    }
    std::vector<vec3> vertices;
    while (std::getline(fin, line)) {
        std::istringstream sin(line);
        std::string type;
        sin >> type;
        if (type == "v") {
            float x, y, z;
             // 添加读取检查
            if (!(sin >> x >> y >> z)) {
                std::cerr << "警告：无法解析顶点行: " << line << std::endl;
                continue; // 跳过无效的顶点行
            }
            vertices.push_back(vec3(x, y, z));
        }
        else if (type == "f") {
            std::string chunk1, chunk2, chunk3;
            // 读取以空格分隔的三个数据块 (例如 "10871/10871/7024")
            if (!(sin >> chunk1 >> chunk2 >> chunk3)) {
                 std::cerr << "错误：无法从面定义行读取三个数据块: " << line << std::endl;
                 continue;
            }

            try {
                // 提取每个块中第一个 '/' 前面的部分作为顶点索引
                // std::string::npos 表示 find 未找到字符
                size_t slash_pos1 = chunk1.find('/');
                size_t slash_pos2 = chunk2.find('/');
                size_t slash_pos3 = chunk3.find('/');

                int v0 = std::stoi(chunk1.substr(0, slash_pos1)) - 1;
                int v1 = std::stoi(chunk2.substr(0, slash_pos2)) - 1;
                int v2 = std::stoi(chunk3.substr(0, slash_pos3)) - 1;

                // --- 【极其重要】边界检查 ---
                // 即使解析成功，也要检查索引是否在合法范围内
                if (v0 < 0 || v0 >= vertices.size() ||
                    v1 < 0 || v1 >= vertices.size() ||
                    v2 < 0 || v2 >= vertices.size()) {
                     std::cerr << "错误：面定义行中顶点索引越界: " << line << std::endl;
                     std::cerr << "解析出的 0-based 索引: v0=" << v0 << ", v1=" << v1 << ", v2=" << v2 << std::endl;
                     std::cerr << "当前顶点总数: " << vertices.size() << std::endl;
                     continue; // 跳过这个无效的面
                }
                // --- 检查通过 ---

                Triangle tri;
                tri.p1 = vertices[v0];
                tri.p2 = vertices[v1];
                tri.p3 = vertices[v2];

                // --- 检查退化三角形（边长接近0）---
                vec3 edge1 = tri.p2 - tri.p1;
                vec3 edge2 = tri.p3 - tri.p1;
                if (glm::length(edge1) < 1e-6 || glm::length(edge2) < 1e-6 || glm::length(glm::cross(edge1, edge2)) < 1e-6) {
                    // std::cerr << "警告：检测到退化三角形，跳过: " << line << std::endl; // 可以取消注释以查看警告
                    continue; // 跳过退化三角形，它们无法计算有效法线
                }

                // --- 计算法线 ---
                vec3 normal = glm::normalize(glm::cross(edge1, edge2));
                tri.n1 = normal;
                tri.n2 = normal;
                tri.n3 = normal;
                tri.material = Material(); // 假设 Material 有默认构造函数
                triangles.push_back(tri);

            } catch (const std::invalid_argument& ia) {
                std::cerr << "错误：解析面索引时发生无效参数错误 (stoi无法转换): " << line << " - " << ia.what() << std::endl;
                continue;
            } catch (const std::out_of_range& oor) {
                std::cerr << "错误：解析面索引时发生越界错误 (stoi转换的值过大): " << line << " - " << oor.what() << std::endl;
                continue;
            } catch (const std::exception& e) {
                // 捕获其他可能的 std::stoi 或 string 操作异常 (例如 substr 越界)
                 std::cerr << "错误：解析面定义行时发生未知异常: " << line << " - " << e.what() << std::endl;
                 continue;
            }
        }
        // 可以选择性地处理其他类型，如 'vt', 'vn', 's', 'o', 'g', 'usemtl' 等
        // else if (type == "vt") { /* ... */ }
        // else if (type == "vn") { /* ... */ }
    }
    fin.close(); // 好习惯：关闭文件流
    std::cout << "成功读取 " << triangles.size() << " 个三角形, 总顶点数: " << vertices.size() << std::endl;
}


void readObj(const std::string& filepath, std::vector<Triangle>& triangles) {
    std::ifstream fin(filepath);
    std::string line;
    if (!fin.is_open()) {
        std::cout << "文件" << filepath << " 无法打开" << std::endl;
        return;
    }
    std::vector<vec3> vertices;  
    while (std::getline(fin, line)) {
        std::istringstream sin(line);
        std::string type;
        sin >> type;
        if (type == "v") {
            float x, y, z;
            sin >> x >> y >> z;
            vertices.push_back(vec3(x, y, z));
        }
        else if (type == "f") {
            int v0, v1, v2;
            sin >> v0 >> v1 >> v2;

            v0 -= 1;
            v1 -= 1;
            v2 -= 1;
            Triangle tri;
            tri.p1 = vertices[v0];
            tri.p2 = vertices[v1];
            tri.p3 = vertices[v2];
            vec3 edge1 = tri.p2 - tri.p1;
            vec3 edge2 = tri.p3 - tri.p1;
            vec3 normal = glm::normalize(glm::cross(edge1, edge2));
            tri.n1 = normal;
            tri.n2 = normal;
            tri.n3 = normal;
            tri.material = Material();
            triangles.push_back(tri);
        }
    }

    fin.close();
    std::cout <<triangles.size()<< std::endl;
}

int main()
{
   
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, true); // comment this line in a release build! 

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif


    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "LearnOpenGL", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    
    if (glewInit() != GLEW_OK)
    {
        std::cout << "Failed to initialize GLEW" << std::endl;
        return -1;
    }
    int flags; glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
    if (flags & GL_CONTEXT_FLAG_DEBUG_BIT)
    {
        glEnable(GL_DEBUG_OUTPUT);
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS); // makes sure errors are displayed synchronously
        glDebugMessageCallback(glDebugOutput, nullptr);
        glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr, GL_TRUE);
    }
 
    std::vector<vec3> square = {
        vec3(-1, -1, 0), vec3(1, -1, 0), vec3(-1, 1, 0),
        vec3(1, 1, 0), vec3(-1, 1, 0), vec3(1, -1, 0)
    };
    Shader myshader("./vs.vs", "./fs.frag");
    

    unsigned int VBO, VAO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, square.size() * sizeof(vec3), &square[0], GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(vec3), (void*)0);
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // 读取 OBJ 文件
    std::vector<Triangle> triangles_vec;
    
     //手动创建三角形并添加到数组
    //Triangle tri1;
    //tri1.p1 = vec3(-0.5f, -0.5f, 0.0f);
    //tri1.p2 = vec3(0.5f, -0.5f, 0.0f);
    //tri1.p3 = vec3(0.0f, 0.5f, 0.0f);
    //tri1.n1 = tri1.n2 = tri1.n3 = vec3(0.0f, 0.0f, 1.0f);
    //triangles_vec.push_back(tri1);
    //
    //Triangle tri2;
    //tri2.p1 = vec3(-0.5f, 0.0f, 0.5f);
    //tri2.p2 = vec3(0.5f, 0.0f, 0.5f);
    //tri2.p3 = vec3(0.0f, 1.0f, 0.5f);
    //tri2.n1 = tri2.n2 = tri2.n3 = vec3(0.0f, 1.0f, 0.0f);
    //triangles_vec.push_back(tri2);
     
    // 在原点生成一个边长为1正方体，给出所有三角形顶点，放入triangles_vec数组中
     readObj("./rabit.obj", triangles_vec);  // 加载 OBJ 文件，名为 "model.obj"
	 glm::mat4 model = glm::mat4(1.0f);
     glm::vec3 scale(10.0f, 10.0f, 10.0f);
     //model = glm::scale(model, scale);

     //transform(model, triangles_vec);
    // 将三角形数据编码为 Triangle_encoded
    std::vector<Triangle_encoded> triangles_encoded;
    
    triangles_encoded.resize(triangles_vec.size());
    encode(triangles_encoded, triangles_vec);
	// 打印输出编码后的三角形数据
    //for (int i = 0; i < triangles_encoded.size(); i++) {
    //    cout << "triangle" << i << ":\n";
    //    cout << "p1:" << triangles_encoded[i].p1.x << " " << triangles_encoded[i].p1.y << " " << triangles_encoded[i].p1.z << endl;
    //    cout << "p2:" << triangles_encoded[i].p2.x << " " << triangles_encoded[i].p2.y << " " << triangles_encoded[i].p2.z << endl;
    //    cout << "p3:" << triangles_encoded[i].p3.x << " " << triangles_encoded[i].p3.y << " " << triangles_encoded[i].p3.z << endl;
    //    cout << "n1:" << triangles_encoded[i].n1.x << " " << triangles_encoded[i].n1.y << " " << triangles_encoded[i].n1.z << endl;
    //    cout << "n2:" << triangles_encoded[i].n2.x << " " << triangles_encoded[i].n2.y << " " << triangles_encoded[i].n2.z << endl;
    //    cout << "n3:" << triangles_encoded[i].n3.x << " " << triangles_encoded[i].n3.y << " " << triangles_encoded[i].n3.z << endl;
    //    cout << "emissive:" << triangles_encoded[i].emissive.x << " " << triangles_encoded[i].emissive.y << " " << triangles_encoded[i].emissive.z << endl;
    //    cout << "baseColor:" << triangles_encoded[i].baseColor.x << " " << triangles_encoded[i].baseColor.y << " " << triangles_encoded[i].baseColor.z << endl;
    //    cout << "param1:" << triangles_encoded[i].param1.x << " " << triangles_encoded[i].param1.y << " " << triangles_encoded[i].param1.z << endl;
    //    cout << "param2:" << triangles_encoded[i].param2.x << " " << triangles_encoded[i].param2.y << " " << triangles_encoded[i].param2.z << endl;
    //    cout << "param3:" << triangles_encoded[i].param3.x << " " << triangles_encoded[i].param3.y << " " << triangles_encoded[i].param3.z << endl;
    //}



    //Texture Buffer Object
    GLuint tbo;
    glGenBuffers(1, &tbo);
    glBindBuffer(GL_TEXTURE_BUFFER, tbo);
    glBufferData(GL_TEXTURE_BUFFER, triangles_encoded.size() * sizeof(Triangle_encoded), triangles_encoded.data(), GL_STATIC_DRAW);

    // 
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_BUFFER, tex);
    glTexBuffer(GL_TEXTURE_BUFFER, GL_RGB32F, tbo);
    myshader.use();
    myshader.setInt("triangles", 0);
    


    std::vector<BVHNode>bvh;
   
    buildBVH(triangles_vec, bvh, 0, triangles_vec.size()-1, 5);
    cout << bvh.size() << endl;

  /*  std::vector<BVHNode_encoded>bvh_code;
    bvh_code.resize(bvh.size());*/


    std::vector<BVHNode_encoded> bvh_code(bvh.size());
    for (int i = 0; i < bvh.size(); i++) {
        bvh_code[i].childs = vec3(bvh[i].left, bvh[i].right, 0);
        bvh_code[i].leafInfo = vec3(bvh[i].n, bvh[i].index, 0);
        bvh_code[i].AA = bvh[i].AA;
        bvh_code[i].BB = bvh[i].BB;
    }
	//打印输出BVH树
 /*   for (int i = 0; i < bvh_code.size(); i++) {
     
		cout << "node" << i << ":\n";
		cout << "childs:" << bvh_code[i].childs.x << " " << bvh_code[i].childs.y << " " << bvh_code[i].childs.z << endl;
		cout << "leafInfo:" << bvh_code[i].leafInfo.x << " " << bvh_code[i].leafInfo.y << " " << bvh_code[i].leafInfo.z << endl;
		cout << "AA:" << bvh_code[i].AA.x << " " << bvh_code[i].AA.y << " " << bvh_code[i].AA.z << endl;
		cout << "BB:" << bvh_code[i].BB.x << " " << bvh_code[i].BB.y << " " << bvh_code[i].BB.z << endl;
    }*/
	encode_bvh(bvh, bvh_code);
    GLuint tbo_bvh;
    glGenBuffers(1, &tbo_bvh);
    glBindBuffer(GL_TEXTURE_BUFFER, tbo_bvh);
    glBufferData(GL_TEXTURE_BUFFER, bvh_code.size() * sizeof(BVHNode_encoded), bvh_code.data(), GL_STATIC_DRAW);
    GLuint tex_bvh;
    glGenTextures(1, &tex_bvh);
    glBindTexture(GL_TEXTURE_BUFFER, tex_bvh);
    glTexBuffer(GL_TEXTURE_BUFFER, GL_RGB32F, tbo_bvh);
    
	
    myshader.setInt("nodes", 1);
    
	cout << "nodes:" << bvh.size() << endl;
    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        myshader.use();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_BUFFER, tex);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_BUFFER, tex_bvh);
        myshader.setInt("nums", triangles_encoded.size());
        myshader.setVec3("cameraDir", camera.Front);
		myshader.setVec3("cameraUp", camera.Up);
		myshader.setVec3("cameraPos", camera.Position);
        myshader.setFloat("fov", camera.Zoom);
        myshader.setFloat("aspectRatio", 2000.0 / 1400.0);
        myshader.setInt("idx", idx);
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
void APIENTRY glDebugOutput(GLenum source,
    GLenum type,
    unsigned int id,
    GLenum severity,
    GLsizei length,
    const char* message,
    const void* userParam)
{
    if (id == 131169 || id == 131185 || id == 131218 || id == 131204) return; // ignore these non-significant error codes

    std::cout << "---------------" << std::endl;
    std::cout << "Debug message (" << id << "): " << message << std::endl;

    switch (source)
    {
    case GL_DEBUG_SOURCE_API:             std::cout << "Source: API"; break;
    case GL_DEBUG_SOURCE_WINDOW_SYSTEM:   std::cout << "Source: Window System"; break;
    case GL_DEBUG_SOURCE_SHADER_COMPILER: std::cout << "Source: Shader Compiler"; break;
    case GL_DEBUG_SOURCE_THIRD_PARTY:     std::cout << "Source: Third Party"; break;
    case GL_DEBUG_SOURCE_APPLICATION:     std::cout << "Source: Application"; break;
    case GL_DEBUG_SOURCE_OTHER:           std::cout << "Source: Other"; break;
    } std::cout << std::endl;

    switch (type)
    {
    case GL_DEBUG_TYPE_ERROR:               std::cout << "Type: Error"; break;
    case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: std::cout << "Type: Deprecated Behaviour"; break;
    case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR:  std::cout << "Type: Undefined Behaviour"; break;
    case GL_DEBUG_TYPE_PORTABILITY:         std::cout << "Type: Portability"; break;
    case GL_DEBUG_TYPE_PERFORMANCE:         std::cout << "Type: Performance"; break;
    case GL_DEBUG_TYPE_MARKER:              std::cout << "Type: Marker"; break;
    case GL_DEBUG_TYPE_PUSH_GROUP:          std::cout << "Type: Push Group"; break;
    case GL_DEBUG_TYPE_POP_GROUP:           std::cout << "Type: Pop Group"; break;
    case GL_DEBUG_TYPE_OTHER:               std::cout << "Type: Other"; break;
    } std::cout << std::endl;

    switch (severity)
    {
    case GL_DEBUG_SEVERITY_HIGH:         std::cout << "Severity: high"; break;
    case GL_DEBUG_SEVERITY_MEDIUM:       std::cout << "Severity: medium"; break;
    case GL_DEBUG_SEVERITY_LOW:          std::cout << "Severity: low"; break;
    case GL_DEBUG_SEVERITY_NOTIFICATION: std::cout << "Severity: notification"; break;
    } std::cout << std::endl;
    std::cout << std::endl;
}


