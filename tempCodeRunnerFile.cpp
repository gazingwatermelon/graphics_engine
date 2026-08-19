#include<iostream>
#include<array>
#include<cstdint>

class Vertex{
    public:
        float x, y;
        std::array<uint8_t, 3> color;
        Vertex(float x_, float y_, uint8_t r, uint8_t g, uint8_t b) : x(x_), y(y_), color({r, g, b}){}
};

class Vector4{
    public:
        float x, y, z, w;
        uint8_t r, g, b;
};

class Matrix4{
    public:
        float m[16] = {0.0f};

        static Matrix4 identity() {
            Matrix4 mat;
            mat.m[0] = 1.0f; mat.m[5] = 1.0f; mat.m[10] = 1.0f; mat.m[15] = 1.0f;
            return mat;
        }
};

Vector4 multiply(const Matrix4 &mat, const Vector4 &v){
    return {
        mat.m[0]*v.x + mat.m[1]*v.y + mat.m[2]*v.z + mat.m[3]*v.w,
        mat.m[4]*v.x + mat.m[5]*v.y + mat.m[6]*v.z + mat.m[7]*v.w,
        mat.m[8]*v.x + mat.m[9]*v.y + mat.m[10]*v.z + mat.m[11]*v.w,
        mat.m[12]*v.x + mat.m[13]*v.y + mat.m[14]*v.z + mat.m[15]*v.w,
        v.r, v.g, v.b
    };
}

int main(){
    
}