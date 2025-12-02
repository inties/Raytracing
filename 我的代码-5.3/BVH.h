#pragma once
#include"triangle.h"
#include <vector>
#include <glm/glm.hpp>
using std::vector;
using glm::vec3;

struct BVHNode {
    int left, right;   
    int n, index;                   
    vec3 AA, BB;        
};
struct BVHNode_encoded {
    vec3 childs;       
    vec3 leafInfo;    
    vec3 AA, BB;
};
void encode_bvh(vector<BVHNode>& nodes,vector<BVHNode_encoded>& node_codes) {
    for (int i = 0; i < nodes.size(); i++) {
		node_codes[i].childs = vec3(nodes[i].left, nodes[i].right, 0);
          
        node_codes[i].leafInfo = vec3(nodes[i].n, nodes[i].index, 0);
        node_codes[i].AA = nodes[i].AA;
        node_codes[i].BB = nodes[i].BB;
    }
   
}
void AABB(vec3& min, vec3& max, std::vector<Triangle>& triangles, int l, int r) {
   
    min = vec3(FLT_MAX, FLT_MAX, FLT_MAX);
    max = vec3(FLT_MIN, FLT_MIN, FLT_MIN);

    // È·ï¿½ï¿½lï¿½ï¿½rï¿½ï¿½ï¿½ï¿½Ð§ï¿½ï¿½Î§ï¿½ï¿½
    l = std::max(0, l);
    r = std::min(r, static_cast<int>(triangles.size()) - 1);

    // Ö»ï¿½ï¿½ï¿½ï¿½lï¿½ï¿½rÖ®ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½
    for (int i = l; i <= r; i++) {
        const Triangle& triangle = triangles[i];
        // ï¿½ï¿½ï¿½Ã¿ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½Îµï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½
        min.x = std::min(min.x, std::min(triangle.p1.x, std::min(triangle.p2.x, triangle.p3.x)));
        min.y = std::min(min.y, std::min(triangle.p1.y, std::min(triangle.p2.y, triangle.p3.y)));
        min.z = std::min(min.z, std::min(triangle.p1.z, std::min(triangle.p2.z, triangle.p3.z)));

        max.x = std::max(max.x, std::max(triangle.p1.x, std::max(triangle.p2.x, triangle.p3.x)));
        max.y = std::max(max.y, std::max(triangle.p1.y, std::max(triangle.p2.y, triangle.p3.y)));
        max.z = std::max(max.z, std::max(triangle.p1.z, std::max(triangle.p2.z, triangle.p3.z)));
    }

 
}
// ï¿½ï¿½ï¿½ï¿½ BVH
int buildBVH(std::vector<Triangle>& triangles, std::vector<BVHNode>& nodes, int l, int r, int n) {
    if (l > r) return -1;


    nodes.push_back(BVHNode());
    int id = nodes.size() - 1;   // ×¢ï¿½â£º ï¿½È±ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½
    nodes[id].left = -1;
    nodes[id].right = -1;
    nodes[id].n = 0;
    nodes[id].index = -1;


    vec3 min;
    vec3 max;
    AABB(min, max, triangles, l, r);
	nodes[id].AA = min;
	nodes[id].BB = max;
    

    // ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ n ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ ï¿½ï¿½ï¿½ï¿½Ò¶ï¿½Ó½Úµï¿½
    if ((r - l + 1) <= n) {
        nodes[id].n = r - l + 1;
        nodes[id].index = l;
        return id;
    }
    // ï¿½ï¿½ï¿½ï¿½Ý¹é½¨ï¿½ï¿½
    float lenx = nodes[id].BB.x - nodes[id].AA.x;
    float leny = nodes[id].BB.y - nodes[id].AA.y;
    float lenz = nodes[id].BB.z - nodes[id].AA.z;
    // ï¿½ï¿½ï¿½î³¤ï¿½á»®ï¿½ï¿½
    if (lenx >= leny && lenx >= lenz) {
        // ï¿½ï¿½ x ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½
        std::sort(triangles.begin() + l, triangles.begin() + r + 1,
            [](const Triangle& a, const Triangle& b) {
                float ca = (a.p1.x + a.p2.x + a.p3.x) / 3.0f; // a ï¿½ï¿½ x ï¿½ï¿½ï¿½Äµï¿½
                float cb = (b.p1.x + b.p2.x + b.p3.x) / 3.0f; // b ï¿½ï¿½ x ï¿½ï¿½ï¿½Äµï¿½
                return ca < cb; // ï¿½ï¿½ x ï¿½ï¿½ï¿½Äµï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½
            });
    }
    else if (leny >= lenx && leny >= lenz) {
        // ï¿½ï¿½ y ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½
        std::sort(triangles.begin() + l, triangles.begin() + r + 1,
            [](const Triangle& a, const Triangle& b) {
                float ca = (a.p1.y + a.p2.y + a.p3.y) / 3.0f; // a ï¿½ï¿½ y ï¿½ï¿½ï¿½Äµï¿½
                float cb = (b.p1.y + b.p2.y + b.p3.y) / 3.0f; // b ï¿½ï¿½ y ï¿½ï¿½ï¿½Äµï¿½
                return ca < cb; // ï¿½ï¿½ y ï¿½ï¿½ï¿½Äµï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½
            });
    }
    else if (lenz >= lenx && lenz >= leny) {
        // ï¿½ï¿½ z ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½
        std::sort(triangles.begin() + l, triangles.begin() + r + 1,
            [](const Triangle& a, const Triangle& b) {
                float ca = (a.p1.z + a.p2.z + a.p3.z) / 3.0f; // a ï¿½ï¿½ z ï¿½ï¿½ï¿½Äµï¿½
                float cb = (b.p1.z + b.p2.z + b.p3.z) / 3.0f; // b ï¿½ï¿½ z ï¿½ï¿½ï¿½Äµï¿½
                return ca < cb; // ï¿½ï¿½ z ï¿½ï¿½ï¿½Äµï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½ï¿½
            });
    }

        // ï¿½Ý¹ï¿½
    int mid = (l + r) / 2;
    int left = buildBVH(triangles, nodes, l, mid, n);
    int right = buildBVH(triangles, nodes, mid + 1, r, n);

    nodes[id].left = left;
    nodes[id].right = right;

    return id;
}
