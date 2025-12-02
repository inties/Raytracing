//根据入射光和法线，计算折射光线
vec3 refract(vec3 I, vec3 N, float eta) {
    N=normalize(N);
    I=normalize(I);
    float cos_theta=-dot(I,N);
    float sin_theta=sqrt(max(0.0,1.0-cos_theta*cos_theta));
    if(eta*sin_theta>0.99)return normalize(I+N*cos_theta);
    vec3 R_vertical=eta*(I+N*cos_theta);
    vec3 R_parelle=sqrt(1-dot(R_vertical,R_vertical))*N;
    return R_vertical+R_parelle;
}