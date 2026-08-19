#pragma once 
#include <algorithm>
#include <stdexcept>
#include <cstdint>
#include <array>
#include <cmath>
#include <vector>

struct Vector3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;



    // Default constructor
    Vector3() = default;

    // Parameterized constructor
    Vector3(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}

    // Overload the subtraction operator (Vector3 - Vector3)
    Vector3 operator-(const Vector3& other) const {
        return Vector3(x - other.x, y - other.y, z - other.z);
    }

    // Overload the addition operator (Vector3 + Vector3)
    Vector3 operator+(const Vector3& other) const {
        return Vector3(x + other.x, y + other.y, z + other.z);
    }

    Vector3 operator*(const float& f) const {
        return Vector3(x*f, y*f, z*f);
    }
};

class Vertex {
    public:
        float x, y, z;
        uint32_t color;
        Vector3 normal;
        Vector3 position = {x, y, z};

        Vertex() : x(0), y(0), z(0), color(0), normal(0, 0, 0) {}
        Vertex(float x_, float y_, float z_, uint32_t color_) : x(x_), y(y_), z(z_), color(color_) {}
};

std::pair<std::vector<Vertex>, std::vector<int>> cube_assignment(std::array<float, 3> &pos, float length, uint32_t color){
    float s = length/2;
    std::vector<Vertex> v = {
        Vertex(pos[0]-s, pos[1]-s, pos[2]-s, color), Vertex(pos[0]+s, pos[1]-s, pos[2]-s, color),
        Vertex(pos[0]-s, pos[1]+s, pos[2]-s, color), Vertex(pos[0]-s, pos[1]-s, pos[2]+s, color),
        Vertex(pos[0]+s, pos[1]+s, pos[2]-s, color), Vertex(pos[0]+s, pos[1]-s, pos[2]+s, color),
        Vertex(pos[0]-s, pos[1]+s, pos[2]+s, color), Vertex(pos[0]+s, pos[1]+s, pos[2]+s, color)
    };

    std::vector<int> i = {
        0, 2, 1,
        2, 4, 1,
        0, 3, 2,
        3, 6, 2,
        0, 1, 3,
        1, 5, 3,
        2, 7, 4,
        2, 6, 7,
        6, 3, 5,
        5, 7, 6,
        5, 4, 7,
        4, 5, 1
    };
        
    return {v, i};
}

inline Vector3 cross_product(const Vector3& a, const Vector3& b) {
    return Vector3(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    );
}

inline float dot_product(const Vector3& a, const Vector3& b){
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vector3 normalize(const Vector3& v) {
    float length = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (length > 0.0001f) {
        float inv_len = 1.0f / length;
        return Vector3(v.x * inv_len, v.y * inv_len, v.z * inv_len);
    }
    return Vector3(0.0f, 0.0f, 0.0f);
}

class Matrix4{
    public:
        std::array<float, 16> mat;
        Matrix4() : mat({
                        1.0f, 0.0f, 0.0f, 0.0f,
                        0.0f, 1.0f, 0.0f, 0.0f,
                        0.0f, 0.0f, 1.0f, 0.0f,
                        0.0f, 0.0f, 0.0f, 1.0f
                        }){}
        Matrix4(std::array<float, 16> mat_) : mat(mat_){}
};

inline Matrix4 create_scaling(float sx, float sy, float sz) {
    Matrix4 M;
    M.mat = {
        sx,   0.0f, 0.0f, 0.0f,
        0.0f, sy,   0.0f, 0.0f,
        0.0f, 0.0f, sz,   0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };
    return M;
}

inline Matrix4 multiply(const Matrix4& A, const Matrix4& B) {
    Matrix4 C;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            float sum = 0.0f;
            for (int k = 0; k < 4; ++k) {
                sum += A.mat[i * 4 + k] * B.mat[k * 4 + j];
            }
            C.mat[i * 4 + j] = sum;
        }
    }
    return C;
}

inline Vertex transform(const Matrix4& M, const Vertex& v) {
    // Treat incoming 3D vertex as homogeneous vector (x, y, z, w=1.0f)
    float x = v.x * M.mat[0] + v.y * M.mat[1] + v.z * M.mat[2] + 1.0f * M.mat[3];
    float y = v.x * M.mat[4] + v.y * M.mat[5] + v.z * M.mat[6] + 1.0f * M.mat[7];
    float z = v.x * M.mat[8] + v.y * M.mat[9] + v.z * M.mat[10] + 1.0f * M.mat[11];
    float w = v.x * M.mat[12] + v.y * M.mat[13] + v.z * M.mat[14] + 1.0f * M.mat[15];

    // Perform perspective divide if w is altered by a projection matrix
    if (w != 1.0f && w != 0.0f) {
        float inv_w = 1.0f / w;
        x *= inv_w;
        y *= inv_w;
        z *= inv_w;
    }

    float nx = v.normal.x * M.mat[0] + v.normal.y * M.mat[1] + v.normal.z * M.mat[2];
    float ny = v.normal.x * M.mat[4] + v.normal.y * M.mat[5] + v.normal.z * M.mat[6];
    float nz = v.normal.x * M.mat[8] + v.normal.y * M.mat[9] + v.normal.z * M.mat[10];

    Vertex out_v(x, y, z, v.color);
    out_v.normal = normalize(Vector3(nx, ny, nz));
    return out_v;
}

inline Vertex ndc_to_viewport(const Vertex& v_ndc, int width, int height) {
    // Map X from [-1, 1] to [0, width]
    float screen_x = (v_ndc.x + 1.0f) * 0.5f * static_cast<float>(width);
    
    // Map Y from [-1, 1] to [0, height] 
    // Note: We invert Y (1.0f - v_ndc.y) because 3D math usually treats UP as positive,
    // but window screens treat DOWN as positive.
    float screen_y = (1.0f - v_ndc.y) * 0.5f * static_cast<float>(height);
    
    return Vertex(screen_x, screen_y, v_ndc.z, v_ndc.color);
}

// Generates a projection matrix that maps Z depth cleanly to the [0.0, 1.0] range
inline Matrix4 create_projection(float fov_degrees, float aspect, float near_plane, float far_plane) {
    float fov_rad = fov_degrees * 3.14159265f / 180.0f;
    float t = std::tan(fov_rad * 0.5f);
    float n = near_plane;
    float f = far_plane;

    Matrix4 M;
    M.mat = {
        1.0f / (aspect * t), 0.0f,     0.0f,          0.0f,
        0.0f,                1.0f / t, 0.0f,          0.0f,
        0.0f,                0.0f,     f / (f - n),   -(f * n) / (f - n),
        0.0f,                0.0f,     1.0f,          0.0f // Puts original Z into the W component
    };
    return M;
}

inline Matrix4 create_translation(float tx, float ty, float tz) {
    Matrix4 M;
    M.mat = {
        1.0f, 0.0f, 0.0f, tx,
        0.0f, 1.0f, 0.0f, ty,
        0.0f, 0.0f, 1.0f, tz,
        0.0f, 0.0f, 0.0f, 1.0f
    };
    return M;
}

inline Matrix4 create_rotation_x(float angle_radians){
    Matrix4 M;
    float c = std::cos(angle_radians);
    float s = std::sin(angle_radians);
    M.mat = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f,    c,   -s, 0.0f,
        0.0f,    s,    c, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };
    return M;
}

inline Matrix4 create_rotation_y(float angle_radians) {
    Matrix4 M;
    float c = std::cos(angle_radians);
    float s = std::sin(angle_radians);
    M.mat = {
         c,   0.0f,  s,   0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        -s,   0.0f,  c,   0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };
    return M;
}

inline Matrix4 create_rotation_z(float angle_radians){
    Matrix4 M;
    float c = std::cos(angle_radians);
    float s = std::sin(angle_radians);
    M.mat = {
           c,   -s, 0.0f, 0.0f,
           s,    c, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };
    return M;
}

// 3. The Classic Look-At Matrix Builder
inline Matrix4 create_look_at(const Vector3& eye, const Vector3& target, const Vector3& up) {
    // Compute your camera space axis alignment vectors
    Vector3 z_axis = normalize(Vector3(target.x - eye.x, target.y - eye.y, target.z - eye.z)); // Forward
    Vector3 x_axis = normalize(cross_product(z_axis, up));                                    // Right
    Vector3 y_axis = cross_product(x_axis, z_axis);                                           // Up

    // Note: This matches the default transformation alignment used inside your `transform` function
    Matrix4 orientation;
    orientation.mat = {
        x_axis.x,  x_axis.y,  x_axis.z,  0.0f,
        y_axis.x,  y_axis.y,  y_axis.z,  0.0f,
       -z_axis.x, -z_axis.y, -z_axis.z,  0.0f, // Negative inversion to maintain standard right-hand depth systems
        0.0f,      0.0f,      0.0f,      1.0f
    };

    Matrix4 translation = create_translation(-eye.x, -eye.y, -eye.z);

    return multiply(orientation, translation);
}

class Edge {
    public:
        Vertex u, v;
        float del_x, del_y, del_z;
        Edge(Vertex a, Vertex b) : u(a), v(b), del_x(b.x - a.x), del_y(b.y - a.y), del_z(b.z - a.z) {}
};

class Mesh{
    private:
    // Number of Vertices. This tells us the number of triangles in a mesh that is n-2.
        int n;
    // Vector of Vertices
        std::vector<Vertex> vertices;
    //Indices are how all the vertices are connected. It tells per row which vertices form a triangle.
        std::vector<int> indices;

    void CalculateVertexNormals() {
        // Step 1: Reset all normals to zero
        for (auto& v : vertices) {
            v.normal = Vector3(0.0f, 0.0f, 0.0f);
        }

        // Step 2: Accumulate face normals into sharing vertices
        // Loop through indices 3 at a time (each iteration is one triangle face)
        for (size_t i = 0; i < indices.size(); i += 3) {
            uint32_t idxA = indices[i];
            uint32_t idxB = indices[i + 1];
            uint32_t idxC = indices[i + 2];

            Vector3 pA = vertices[idxA].position;
            Vector3 pB = vertices[idxB].position;
            Vector3 pC = vertices[idxC].position;

            // Calculate two edge vectors sharing vertex A
            Vector3 edgeAB = pB - pA;
            Vector3 edgeAC = pC - pA;

            // Cross product gives the unnormalized face normal
            Vector3 face_normal = cross_product(edgeAB, edgeAC);

            // Accumulate this face normal into all three connected vertices
            // (Note: Bigger triangles naturally contribute more weight, which is perfect)
            vertices[idxA].normal = vertices[idxA].normal + face_normal;
            vertices[idxB].normal = vertices[idxB].normal + face_normal;
            vertices[idxC].normal = vertices[idxC].normal + face_normal;
        }

        for (auto& v : vertices) {
            v.normal = normalize(v.normal);
        }
    }
    
    static std::vector<int> indice_assignment(int n){
        std::vector<int> v(3*n-6);
        /*
        The pattern goes as 0 1 2, 0 2 3, 0 3 4, ... 
        as these are the vertices that form the triangles with 0th vertex acting as central vertex
        Hence total number of such indices being n-2(triangles) * 3(their vertices).
        */
        for(int i=0; i<3*n-6; i++){
            if(i%3==0) v[i] = 0;
            else if(i%3==1) v[i] = (i==1?1:v[i-2]);
            else v[i] = v[i-1]+1;
        }
        return v;
    }



    public:
        Mesh(int nn, std::vector<Vertex> vv) : n(nn), vertices(vv), indices(indice_assignment(nn)){
            CalculateVertexNormals();
        } 

        Mesh(std::vector<Vertex> vv, std::vector<int> ii) : n(vv.size()), vertices(vv), indices(ii) {
            CalculateVertexNormals();
        }

        const std::vector<Vertex>& get_vertices() const {return vertices;}
        std::vector<int>& get_indices() {return indices;}
};

class Triangle {
    private:
        struct SortedTriangleData {
            Vertex a, b, c;
            float w;
        };
        
        static SortedTriangleData validateAndSort(Vertex a_, Vertex b_, Vertex c_) {
            float w = (b_.x - a_.x) * (c_.y - a_.y) - (b_.y - a_.y) * (c_.x - a_.x);

            if (w == 0) return {a_, b_, c_, 0.0f};
            
            // FIX: Swap when w > 0 to ensure edge functions yield positive values for inner pixels
            if (w > 0) {
                return { a_, c_, b_, w };
            }
            else return { a_, b_, c_, -w };
        }

        Triangle(SortedTriangleData data) 
            : a(data.a), b(data.b), c(data.c), w_total(data.w), 
            ab(data.a, data.b), bc(data.b, data.c), ca(data.c, data.a), 
            x_min(std::min({data.a.x, data.b.x, data.c.x})),
            y_min(std::min({data.a.y, data.b.y, data.c.y})),
            x_max(std::max({data.a.x, data.b.x, data.c.x})),
            y_max(std::max({data.a.y, data.b.y, data.c.y}))
            {} 

    public:
        Vertex a, b, c;
        Edge ab, bc, ca;
        float w_total;
        float x_min, y_min, x_max, y_max;
        Vector3 normal = normalize(cross_product(Vector3(ab.del_x, ab.del_y, ab.del_z), Vector3(-ca.del_x, -ca.del_y, -ca.del_z)));

        Triangle(Vertex a_, Vertex b_, Vertex c_) : Triangle(validateAndSort(a_, b_, c_)) {}
};