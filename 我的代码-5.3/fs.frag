#version 330 core
out vec4 frag_color;
in vec2 pix;
#define SIZE_TRIANGLE   12
#define INF 100000.0f
#define SIZE_BVHNODE 4
uniform samplerBuffer triangles;
uniform samplerBuffer nodes;
uniform int nums;
uniform int idx;  // 添加idx uniform变量


// 摄像机变量声明
uniform vec3 cameraPos;    // 摄像机位置
uniform vec3 cameraDir;    // 摄像机方向
uniform vec3 cameraUp;     // 摄像机上方向
uniform float fov;         // 视野角度（度）
uniform float aspectRatio; // 宽高比


// 物体表面材质定义
struct Material {
    vec3 emissive;      // 作为光源时的发光颜色
    vec3 baseColor;
    float subsurface;
    float metallic;
    float specular;
    float specularTint;
    float roughness;
    float anisotropic;
    float sheen;
    float sheenTint;
    float clearcoat;
    float clearcoatGloss;
    float IOR;
    float transmission;
};

// 三角形定义
struct Triangle {
    vec3 p1, p2, p3;    // 顶点坐标
    vec3 n1, n2, n3;    // 顶点法线
    Material material;  // 材质
};

// 获取第 i 下标的三角形
Triangle getTriangle(int i) {
    int offset = i * SIZE_TRIANGLE;
    Triangle t;

    // 顶点坐标
    t.p1 = 1000*texelFetch(triangles, offset + 0).xyz;
    t.p2 = 1000*texelFetch(triangles, offset + 1).xyz;
    t.p3 = 1000*texelFetch(triangles, offset + 2).xyz;
    // 法线
    t.n1 = texelFetch(triangles, offset + 3).xyz;
    t.n2 = texelFetch(triangles, offset + 4).xyz;
    t.n3 = texelFetch(triangles, offset + 5).xyz;

    return t;
}
struct BVHNode {
    int left, right;    // 左右子树索引
    int n, index;       // 叶子节点信息               
    vec3 AA, BB;        // 碰撞盒
};
// 获取第 i 下标的 BVHNode 对象
BVHNode getBVHNode(int i) {
    BVHNode node;

    // 左右子树
    int offset = i * SIZE_BVHNODE;
    ivec3 childs = ivec3(texelFetch(nodes, offset + 0).xyz);
    ivec3 leafInfo = ivec3(texelFetch(nodes, offset + 1).xyz);
    node.left = int(childs.x);
    node.right = int(childs.y);
    node.n = int(leafInfo.x);
    node.index = int(leafInfo.y);

    // 包围盒
    node.AA = texelFetch(nodes, offset + 2).xyz;
    node.BB = texelFetch(nodes, offset + 3).xyz;

    return node;
}
// 获取第 i 下标的三角形的材质
Material getMaterial(int i) {
    Material m;

    int offset = i * SIZE_TRIANGLE;
    vec3 param1 = texelFetch(triangles, offset + 8).xyz;
    vec3 param2 = texelFetch(triangles, offset + 9).xyz;
    vec3 param3 = texelFetch(triangles, offset + 10).xyz;
    vec3 param4 = texelFetch(triangles, offset + 11).xyz;
    
    m.emissive = texelFetch(triangles, offset + 6).xyz;
    m.baseColor = texelFetch(triangles, offset + 7).xyz;
    m.subsurface = param1.x;
    m.metallic = param1.y;
    m.specular = param1.z;
    m.specularTint = param2.x;
    m.roughness = param2.y;
    m.anisotropic = param2.z;
    m.sheen = param3.x;
    m.sheenTint = param3.y;
    m.clearcoat = param3.z;
    m.clearcoatGloss = param4.x;
    m.IOR = param4.y;
    m.transmission = param4.z;

    return m;
}


struct Camera {
    vec3 pos;
    vec3 dir;
    vec3 up;
    float width;
    float height;
};

struct Ray {
    vec3 origin;
    vec3 direction;
};

// 光线求交结果
struct HitResult {
    bool isHit;             // 是否命中
    bool isInside;          // 是否从内部命中
    float distance;         // 与交点的距离
    vec3 hitPoint;          // 光线命中点
    vec3 normal;            // 命中点法线
    vec3 viewDir;           // 击中该点的光线的方向
    Material material;      // 命中点的表面材质
};
// 光线和三角形求交 
HitResult hitTriangle1(Triangle triangle, Ray ray) {
    HitResult res;
    res.distance = INF;
    res.isHit = false;
    res.isInside = false;

    vec3 p1 = triangle.p1;
    vec3 p2 = triangle.p2;
    vec3 p3 = triangle.p3;

    vec3 S = ray.origin;    // 射线起点
    vec3 d = ray.direction;     // 射线方向
    vec3 N = normalize(cross(p2-p1, p3-p1));    // 法向量

    // 从三角形背后（模型内部）击中
    if (dot(N, d) > 0.0f) {
        N = -N;   
        res.isInside = true;
    }

    // 如果视线和三角形平行
    if (abs(dot(N, d)) < 0.00001f) return res;

    // 距离
    float t = (dot(N, p1) - dot(S, N)) / dot(d, N);
    if (t < 0.0005f) return res;    // 如果三角形在光线背面

    // 交点计算
    vec3 P = S + d * t;

    // 判断交点是否在三角形中
    vec3 c1 = cross(p2 - p1, P - p1);
    vec3 c2 = cross(p3 - p2, P - p2);
    vec3 c3 = cross(p1 - p3, P - p3);
    bool r1 = (dot(c1, N) > 0 && dot(c2, N) > 0 && dot(c3, N) > 0);
    bool r2 = (dot(c1, N) < 0 && dot(c2, N) < 0 && dot(c3, N) < 0);

    // 命中，封装返回结果
    if (r1 || r2) {
        res.isHit = true;
        res.hitPoint = P;
        res.distance = t;
        res.normal = N;
        res.viewDir = d;
        // 根据交点位置插值顶点法线
        float alpha = (-(P.x-p2.x)*(p3.y-p2.y) + (P.y-p2.y)*(p3.x-p2.x)) / (-(p1.x-p2.x-0.00005)*(p3.y-p2.y+0.00005) + (p1.y-p2.y+0.00005)*(p3.x-p2.x+0.00005));
        float beta  = (-(P.x-p3.x)*(p1.y-p3.y) + (P.y-p3.y)*(p1.x-p3.x)) / (-(p2.x-p3.x-0.00005)*(p1.y-p3.y+0.00005) + (p2.y-p3.y+0.00005)*(p1.x-p3.x+0.00005));
        float gama  = 1.0 - alpha - beta;
        vec3 Nsmooth = alpha * triangle.n1 + beta * triangle.n2 + gama * triangle.n3;
        Nsmooth = normalize(Nsmooth);
        res.normal = (res.isInside) ? (-Nsmooth) : (Nsmooth);
    }

    return res;
}
HitResult hitTriangle(Triangle t, Ray r) {
    HitResult result;
    result.isHit = false;
    result.isInside = false;
    result.distance = 0.0;
    result.hitPoint = vec3(0.0);
    result.normal = vec3(0.0);
    result.viewDir = r.direction;
    result.material = t.material;

    // Möller-Trumbore 算法
    vec3 e1 = t.p2 - t.p1;  // 边1
    vec3 e2 = t.p3 - t.p1;  // 边2
    vec3 h = cross(r.direction, e2);
    float a = dot(e1, h);

    // 如果 a 接近 0，光线与三角形平面平行
    if (abs(a) < 0.00001) {
        return result;
    }

    float f = 1.0 / a;
    vec3 s = r.origin - t.p1;
    float u = f * dot(s, h);

    // 检查 u 是否在 [0, 1] 范围内
    if (u < 0.0 || u > 1.0) {
        return result;
    }

    vec3 q = cross(s, e1);
    float v = f * dot(r.direction, q);

    // 检查 v 和 u+v 是否在有效范围内
    if (v < 0.0 || u + v > 1.0) {
        return result;
    }

    // 计算交点距离 t
    float dist = f * dot(e2, q);
    if (dist < 0.00001) {  // 距离太近或在光线起点后面
        return result;
    }

    // 光线与三角形相交
    result.isHit = true;
    result.distance = dist;
    result.hitPoint = r.origin + r.direction * dist;

    // 计算法线（使用插值）
    vec3 barycentric = vec3(1.0 - u - v, u, v);
    result.normal = normalize(t.n1 * barycentric.x + t.n2 * barycentric.y + t.n3 * barycentric.z);

    // 判断是否从内部命中（光线方向与法线相反）
    result.isInside = dot(result.normal, r.direction) > 0.0;
    if (result.isInside) {
        result.normal = -result.normal;  // 如果从内部命中，反转法线
    }

    return result;
}
HitResult hitTriangle2(Triangle triangle, Ray ray) {
    HitResult res;
    res.distance = INF;
    res.isHit = false;
    res.isInside = false;

    vec3 p1 = triangle.p1;
    vec3 p2 = triangle.p2;
    vec3 p3 = triangle.p3;

    vec3 S = ray.origin;    // 射线起点
    vec3 d = normalize(ray.direction);     // 射线方向
    vec3 N = normalize(cross(p2-p1, p3-p1));    // 法向量

    // 从三角形背后（模型内部）击中
    if (dot(N, d) > 0.0f) {
        N = -N;   
        res.isInside = true;
    }

    // 如果视线和三角形平行1
    if (abs(dot(N, d)) < 0.00001f)return res;

    // 距离2
    float t = (dot(N, p1) - dot(S, N)) / dot(d, N);
    if (t < 0.0005f)return res;     // 如果三角形在光线背面

    // 交点计算
    vec3 P = S + d * t;

    // 计算重心坐标
    vec3 e1 = p2 - p1;
    vec3 e2 = p3 - p1;
    vec3 e3 = P - p1;
    
    float d00 = dot(e1, e1);
    float d01 = dot(e1, e2);
    float d11 = dot(e2, e2);
    float d20 = dot(e3, e1);
    float d21 = dot(e3, e2);
    //3
    float denom = d00 * d11 - d01 * d01;
    if (abs(denom) < 0.00001f)return res;
    
    float v = (d11 * d20 - d01 * d21) / denom;
    float w = (d00 * d21 - d01 * d20) / denom;
    float u = 1.0f - v - w;
    
    // 检查重心坐标是否在有效范围内3
    if (u < -0.00001f || v < -0.00001f || w < -0.00001f || u > 1.00001f || v > 1.00001f || w > 1.00001f) {
        //return res;
    }
    
    // 命中，封装返回结果
    res.isHit = true;
    res.hitPoint = P;
    res.distance = t;
    res.viewDir = d;
  
    // 使用重心坐标插值法线
    vec3 Nsmooth = normalize(u * triangle.n1 + v * triangle.n2 + w * triangle.n3);
    res.normal = (res.isInside) ? (-Nsmooth) : (Nsmooth);

    return res;
}


HitResult hitArray(Ray ray, int l, int r) {
    HitResult res;
    res.isHit = false;
    res.distance = INF;
    for(int i=l; i<=r; i++) {
        Triangle triangle = getTriangle(i);
        HitResult r = hitTriangle2(triangle, ray);
        if(r.isHit && r.distance<res.distance) {
            res = r;
            res.material = getMaterial(i);
        }
    }
    return res;
}
// 光线和三角形求交 

float hitAABB(Ray r, vec3 AA, vec3 BB) {
    vec3 invdir = 1.0 / r.direction;

    vec3 f = (BB - r.origin) * invdir;
    vec3 n = (AA - r.origin) * invdir;

    vec3 tmax = max(f, n);
    vec3 tmin = min(f, n);

    float t1 = min(tmax.x, min(tmax.y, tmax.z));
    float t0 = max(tmin.x, max(tmin.y, tmin.z));

    return (t1 >= t0) ? ((t0 > 0.0) ? (t0) : (t1)) : (-1);
}
bool hitTopAABB(Ray ray,int i) {
    BVHNode node = getBVHNode(i);
    if(hitAABB(ray, node.AA, node.BB)>0){
        return true;
    }
    return false;
}
HitResult hitBVH(Ray ray) {
    HitResult res;
    res.isHit = false;
    res.distance = INF;

   
    int stack[1024];
    int sp = 0;

    stack[sp++] = 0;
    while(sp>0) {
        int top = stack[--sp];
        BVHNode node = getBVHNode(top);
        
 
        if(node.n>0) {
            int L = node.index;
            int R = node.index + node.n - 1;
            HitResult r = hitArray(ray, L, R);
            if(r.isHit && r.distance<res.distance) res = r;
            continue;
        }
        
       
        float d1 = INF; 
        float d2 = INF; 
        if(node.left>0) {
            BVHNode leftNode = getBVHNode(node.left);
            d1 = hitAABB(ray, leftNode.AA, leftNode.BB);
        }
        if(node.right>0) {
            BVHNode rightNode = getBVHNode(node.right);
            d2 = hitAABB(ray, rightNode.AA, rightNode.BB);
        }

      
        if(d1>0 && d2>0) {
            if(d1<d2) { // d1<d2, 
                stack[sp++] = node.right;
                stack[sp++] = node.left;
            } else {    // d2<d1, 
                stack[sp++] = node.left;
                stack[sp++] = node.right;
            }
        } else if(d1>0) {   // 
            stack[sp++] = node.left;
        } else if(d2>0) {   // 
            stack[sp++] = node.right;
        }
    }

    return res;
}

 

bool pointInTriangle(vec2 p, vec2 a, vec2 b, vec2 c) {
    vec2 v0 = c - a;
    vec2 v1 = b - a;
    vec2 v2 = p - a;
    
    float dot00 = dot(v0, v0);
    float dot01 = dot(v0, v1);
    float dot02 = dot(v0, v2);
    float dot11 = dot(v1, v1);
    float dot12 = dot(v1, v2);
    
    float invDenom = 1.0 / (dot00 * dot11 - dot01 * dot01);
    float u = (dot11 * dot02 - dot01 * dot12) * invDenom;
    float v = (dot00 * dot12 - dot01 * dot02) * invDenom;
    
    return (u >= 0.0) && (v >= 0.0) && (u + v <= 1.0);
}



void main() {
    // 计算近平面的尺寸
    float fovRad = radians(fov);              // 将角度转换为弧度
    float planeHeight = 2.0 * tan(fovRad / 2.0); // 近平面高度
    float planeWidth = planeHeight * aspectRatio; // 近平面宽度

    // 计算摄像机的右向量
    vec3 cameraRight = normalize(cross(cameraDir, cameraUp));
    // 重新计算上向量以确保正交
    vec3 correctedUp = cross(cameraRight, cameraDir);

    // 创建射线
    Ray ray;
    ray.origin = cameraPos;

    // 计算屏幕空间坐标（-1到1范围）
    vec2 screenCoord = gl_FragCoord.xy / vec2(2000.0, 1400.0) * 2.0 - 1.0;
    
    // 计算近平面上的点
    vec3 rayDir = normalize(
        cameraDir + 
        cameraRight * screenCoord.x * planeWidth * 0.5 +
        correctedUp * screenCoord.y * planeHeight * 0.5
    );
    ray.direction = rayDir;

    // 默认背景色
    frag_color = vec4(0.0, 0.0, 0.0, 1.0);

    // 光线求交
    HitResult hit = hitBVH(ray);
    
    if (hit.isHit && hit.distance < INF) {
        frag_color = vec4(1.0, 0.0, 0.0, 1.0);
    }
}