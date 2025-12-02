#pragma once
#include <glm/glm.hpp>
#include<vector>
using std::vector;
using glm::vec3;
struct Material {
    vec3 emissive = vec3(0, 0, 0);  
    vec3 baseColor = vec3(1, 0, 0);
    float subsurface = 0.0;
    float metallic = 0.0;
    float specular = 0.0;
    float specularTint = 0.0;
    float roughness = 0.0;
    float anisotropic = 0.0;
    float sheen = 0.0;
    float sheenTint = 0.0;
    float clearcoat = 0.0;
    float clearcoatGloss = 0.0;
    float IOR = 1.0;
    float transmission = 0.0;
};


struct Triangle {
    vec3 p1, p2, p3;    
    vec3 n1, n2, n3;    
    Material material;  
};
struct Triangle_encoded {
    vec3 p1, p2, p3;    
    vec3 n1, n2, n3;    
    vec3 emissive;    
    vec3 baseColor;    
    vec3 param1;        // (subsurface, metallic, specular)
    vec3 param2;        // (specularTint, roughness, anisotropic)
    vec3 param3;        // (sheen, sheenTint, clearcoat)
    vec3 param4;        // (clearcoatGloss, IOR, transmission)
};


void encode(vector<Triangle_encoded>& triangles_encoded, vector<Triangle>& triangles) {
    for (int i = 0; i < triangles.size(); i++) {
        Triangle t = triangles[i];
        Material& m = t.material;
        triangles_encoded[i].p1 = t.p1;
        triangles_encoded[i].p2 = t.p2;
        triangles_encoded[i].p3 = t.p3;
        triangles_encoded[i].n1 = t.n1;
        triangles_encoded[i].n2 = t.n2;
        triangles_encoded[i].n3 = t.n3;
        triangles_encoded[i].emissive = m.emissive;
        triangles_encoded[i].baseColor = m.baseColor;
        triangles_encoded[i].param1 = vec3(m.subsurface, m.metallic, m.specular);
        triangles_encoded[i].param2 = vec3(m.specularTint, m.roughness, m.anisotropic);
        triangles_encoded[i].param3 = vec3(m.sheen, m.sheenTint, m.clearcoat);
        triangles_encoded[i].param4 = vec3(m.clearcoatGloss, m.IOR, m.transmission);
    }
}
void transform(glm::mat4& m, vector<Triangle>& triangle) {
    // Calculate inverse transpose for normal transformation
    glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(m)));

    for (int i = 0; i < triangle.size(); i++) {
        // Transform positions
        glm::vec4 p1 = m * glm::vec4(triangle[i].p1, 1.0f);
        glm::vec4 p2 = m * glm::vec4(triangle[i].p2, 1.0f);
        glm::vec4 p3 = m * glm::vec4(triangle[i].p3, 1.0f);

        triangle[i].p1 = glm::vec3(p1);
        triangle[i].p2 = glm::vec3(p2);
        triangle[i].p3 = glm::vec3(p3);

        // Transform normals
        triangle[i].n1 = normalMatrix * triangle[i].n1;
        triangle[i].n2 = normalMatrix * triangle[i].n2;
        triangle[i].n3 = normalMatrix * triangle[i].n3;

        // Optional: normalize the normals if needed
        triangle[i].n1 = glm::normalize(triangle[i].n1);
        triangle[i].n2 = glm::normalize(triangle[i].n2);
        triangle[i].n3 = glm::normalize(triangle[i].n3);
    }
}