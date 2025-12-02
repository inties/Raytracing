#ifndef DISNEY_BRDF_GLSL
#define DISNEY_BRDF_GLSL
// Fresnel-Schlick 近似
vec3 fresnelSchlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
}

// 微表面分布函数 D (GGX)
float D_GGX(float NdotH, float roughness) {
    float a2 = roughness * roughness;
    float denom = (NdotH * NdotH) * (a2 - 1.0) + 1.0;
    return a2 / (PI * denom * denom);
}

// Smith 阻挡-几何函数 G
float G_Smith(float NdotV, float NdotL, float roughness) {
    float k = (roughness + 1.0);
    k = (k * k) / 8.0;
    float gv = NdotV / (NdotV * (1.0 - k) + k);
    float gl = NdotL / (NdotL * (1.0 - k) + k);
    return gv * gl;
}

// 评估迪士尼 Principled BRDF
vec3 evalDisneyBRDF(vec3 N, vec3 V, vec3 L, Material m) {
    return m.baseColor/PI;
    vec3 H = normalize(V + L);
    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 0.0);
    float NdotH = max(dot(N, H), 0.0);
    float VdotH = max(dot(V, H), 0.0);

    // 基础 F、D、G
    vec3 F0 = mix(vec3(0.04), m.baseColor, m.metallic);
    vec3 F = fresnelSchlick(VdotH, F0);
    float D = D_GGX(NdotH, m.roughness);
    float G = G_Smith(NdotV, NdotL, m.roughness);
    vec3 spec = (D * G * F) / (4.0 * NdotV * NdotL + 1e-5);

    // 漫反射项
    vec3 diff = (1.0 - F) * (1.0 - m.metallic) * m.baseColor / PI;

    return spec + diff;
}

// 迪士尼 BRDF 重要性采样接口：输出方向 wi 和 pdf
void sampleDisneyBRDF(vec3 N, vec3 V, Material m, out vec3 wi, out float pdf) {
    // 镜面 vs 漫反射权重
    float pm = mix(0.08, 1.0, m.metallic);
    if (rand() < pm) {
        // GGX 分布采样 H，再反射得到 wi
        vec3 R = reflect(-V, N);
        vec3 X = normalize(cross(N, vec3(0.0, 1.0, 0.0)));
        vec3 Y = cross(X, N);
        float a = m.roughness;
        float phi = 2.0 * PI * rand();
        float cosTheta = sqrt((1.0 - rand()) / (1.0 + (a*a - 1.0) * rand()));
        float sinTheta = sqrt(max(0.0, 1.0 - cosTheta * cosTheta));
        vec3 H = normalize(
            X * (cos(phi) * sinTheta) +
            Y * (sin(phi) * sinTheta) +
            N * cosTheta
        );
        wi = normalize(reflect(-V, H));
        pdf = D_GGX(max(dot(N, H), 0.0), m.roughness) * max(dot(N, H), 0.0) / (4.0 * max(dot(V, H), 0.0));
    } else {
        // 半球余弦采样
        vec3 sample = SampleHemisphere();
        wi = toNormalHemisphere(sample, N);
        pdf = max(dot(N, wi), 0.0) / PI;
    }
}

#endif // DISNEY_BRDF_GLSL 