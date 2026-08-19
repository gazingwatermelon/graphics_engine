#define _USE_MATH_DEFINES
#include <SDL3/SDL.h>
#include <vector>
#include <algorithm>
#include <cmath>
#include "geometry.hpp"

const int WIDTH = 800;
const int HEIGHT = 600;
const Vector3 light_dir = normalize({0, 0, -1});

Vertex InterpolateVertex(const Vertex& inside, const Vertex& outside, float near_z) {
    // Calculate interpolation factor t
    float t = (near_z - inside.z) / (outside.z - inside.z);

    // Interpolate spatial coordinates
    float x = inside.x + t * (outside.x - inside.x);
    float y = inside.y + t * (outside.y - inside.y);

    // Unpack, interpolate, and repack color channels
    uint8_t aA = (inside.color >> 24) & 0xFF; uint8_t rA = (inside.color >> 16) & 0xFF;
    uint8_t gA = (inside.color >> 8) & 0xFF;  uint8_t bA = inside.color & 0xFF;

    uint8_t aB = (outside.color >> 24) & 0xFF; uint8_t rB = (outside.color >> 16) & 0xFF;
    uint8_t gB = (outside.color >> 8) & 0xFF;  uint8_t bB = outside.color & 0xFF;

    uint8_t a = static_cast<uint8_t>(aA + t * (aB - aA));
    uint8_t r = static_cast<uint8_t>(rA + t * (rB - rA));
    uint8_t g = static_cast<uint8_t>(gA + t * (gB - gA));
    uint8_t b = static_cast<uint8_t>(bA + t * (bB - bA));

    uint32_t packed_color = (a << 24) | (r << 16) | (g << 8) | b;

    return Vertex(x, y, near_z, packed_color);
}

void RasterizeTriangle(const Triangle& t, std::vector<uint32_t>& framebuffer, std::vector<float>& z_buffer, Vector3 normalA, Vector3 normalB, Vector3 normalC) {
    // Integer loop limits bounding the float footprint
    int x_min = std::max(0,           static_cast<int>(std::floor(t.x_min)));
    int y_min = std::max(0,           static_cast<int>(std::floor(t.y_min)));
    int x_max = std::min(WIDTH - 1,   static_cast<int>(std::ceil(t.x_max)));
    int y_max = std::min(HEIGHT - 1,  static_cast<int>(std::ceil(t.y_max)));

    if(t.w_total==0) return;

    float w_total = t.w_total;
    float w_inv = 1.0f / w_total;

    float det = t.ca.del_y*t.ab.del_x - t.ca.del_x*t.ab.del_y;

    if(det<0) return;

    // Sample coordinates evaluated at subpixel centers
    float x_start = static_cast<float>(x_min) + 0.5f;
    float y_start = static_cast<float>(y_min) + 0.5f;

    float w_a_init = (x_start - t.b.x) * t.bc.del_y - (y_start - t.b.y) * t.bc.del_x;
    float w_b_init = (x_start - t.c.x) * t.ca.del_y - (y_start - t.c.y) * t.ca.del_x;
    float w_c_init = (x_start - t.a.x) * t.ab.del_y - (y_start - t.a.y) * t.ab.del_x;
    float w_a, w_b, w_c;
    float pixel_z;

    auto satisfies_edge = [](float w, const Edge& edge) {
        if (w > 0.0f) return true;
        if (w < 0.0f) return false;
        return (edge.del_y > 0.0f) || (edge.del_y == 0.0f && edge.del_x < 0.0f);
    };

    for (int y = y_min; y <= y_max; ++y) {
        w_a = w_a_init;
        w_b = w_b_init;
        w_c = w_c_init;

        for (int x = x_min; x <= x_max; ++x) {
            if (satisfies_edge(w_a, t.bc) && satisfies_edge(w_b, t.ca) && satisfies_edge(w_c, t.ab)) {
                float alpha = w_a * w_inv; 
                float beta  = w_b * w_inv; 
                float gamma = w_c * w_inv;

                pixel_z = (alpha * t.a.z + beta * t.b.z + gamma * t.c.z);
                if (pixel_z < z_buffer[y * WIDTH + x]) {
                    // Update the depth buffer with the closer value
                    z_buffer[y * WIDTH + x] = pixel_z;
                    Vector3 normal = normalize(normalA * alpha + normalB * beta + normalC * gamma);

                    float mixed_intensity = dot_product(normal, light_dir);
                    float final_intensity = std::max(0.0f, std::min(mixed_intensity, 1.0f));

                    uint8_t rA = (t.a.color >> 16) & 0xFF; uint8_t gA = (t.a.color >> 8) & 0xFF; uint8_t bA = t.a.color & 0xFF;
                    uint8_t rB = (t.b.color >> 16) & 0xFF; uint8_t gB = (t.b.color >> 8) & 0xFF; uint8_t bB = t.b.color & 0xFF;
                    uint8_t rC = (t.c.color >> 16) & 0xFF; uint8_t gC = (t.c.color >> 8) & 0xFF; uint8_t bC = t.c.color & 0xFF;

                    float shaded_r = (alpha * rA + beta * rB + gamma * rC)*final_intensity;
                    float shaded_g = (alpha * gA + beta * gB + gamma * gC)*final_intensity;
                    float shaded_b = (alpha * bA + beta * bB + gamma * bC)*final_intensity;

                    uint8_t r = static_cast<uint8_t>(std::max(0.0f, std::min(shaded_r, 255.0f)));
                    uint8_t g = static_cast<uint8_t>(std::max(0.0f, std::min(shaded_g, 255.0f)));
                    uint8_t b = static_cast<uint8_t>(std::max(0.0f, std::min(shaded_b, 255.0f)));

                    framebuffer[y * WIDTH + x] = (0xFF000000) | (r << 16) | (g << 8) | b;
                }
            }
            w_a += t.bc.del_y;
            w_b += t.ca.del_y;
            w_c += t.ab.del_y;
        }
        w_a_init -= t.bc.del_x;
        w_b_init -= t.ca.del_x;
        w_c_init -= t.ab.del_x;
    }
}

std::vector<Triangle> ClipTriangleAgainstPlane(const Triangle& t, float near_z) {
    // Array wrapper makes it incredibly clean to loop through the vertices as a ring buffer
    Vertex vertices[3] = { t.a, t.b, t.c };
    std::vector<Vertex> output_verts;

    for (int i = 0; i < 3; ++i) {
        Vertex current = vertices[i];
        Vertex next = vertices[(i + 1) % 3];

        bool current_inside = (current.z >= near_z);
        bool next_inside = (next.z >= near_z);

        if (current_inside) {
            // If the current vertex is inside, it's part of the new polygon shape
            output_verts.push_back(current);
        }

        // Check if the edge crosses the clipping boundary plane
        if (current_inside != next_inside) {
            // Compute the exact border intersection vertex
            Vertex intersection = InterpolateVertex(current, next, near_z);
            output_verts.push_back(intersection);
        }
    }

    // Convert the resulting polygon vertex array back into native Triangles
    if (output_verts.size() == 3) {
        return { Triangle(output_verts[0], output_verts[1], output_verts[2]) };
    } 
    else if (output_verts.size() == 4) {
        // A 4-sided polygon (quad) guarantees unified winding direction across both splits
        Triangle t1(output_verts[0], output_verts[1], output_verts[2]);
        Triangle t2(output_verts[0], output_verts[2], output_verts[3]);
        return { t1, t2 };
    }

    return {}; // Trivial rejection (0 vertices inside)
}

void DrawMesh(Mesh &mesh, std::vector<uint32_t>& framebuffer, std::vector<float>& z_buffer, Matrix4 &proj, const float near_z){
    std::vector<Vertex> v = mesh.get_vertices();
    std::vector<int> indices = mesh.get_indices();

    for(int i=0; i<indices.size(); i+=3){
        
        Triangle t(v[indices[i]], v[indices[i+1]], v[indices[i+2]]);
        std:: vector<Triangle> vt = ClipTriangleAgainstPlane(t, near_z);
        
            
        for(const auto& it : vt){
            float iA = std::max(0.0f ,dot_product(it.a.normal, light_dir));
            float iB = std::max(0.0f ,dot_product(it.b.normal, light_dir));
            float iC = std::max(0.0f ,dot_product(it.c.normal, light_dir));

            Vertex t1 = ndc_to_viewport(transform(proj, it.a), WIDTH, HEIGHT);
            Vertex t2 = ndc_to_viewport(transform(proj, it.b), WIDTH, HEIGHT);
            Vertex t3 = ndc_to_viewport(transform(proj, it.c), WIDTH, HEIGHT);
            RasterizeTriangle(Triangle(t1, t2, t3), framebuffer, z_buffer, it.a.normal, it.b.normal, it.c.normal);
        }
        
    }
}

int main(int argc, char* argv[]) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) return -1;

    SDL_Window* window = SDL_CreateWindow("Custom Software Rasterizer", WIDTH, HEIGHT, 0);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    SDL_SetRenderVSync(renderer, 1); // 1 = Enable VSync, 0 = Disable
    SDL_Texture* screen_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, WIDTH, HEIGHT);

    std::vector<uint32_t> framebuffer(WIDTH * HEIGHT, 0xFF000000);

    // 1. Allocate the Z-buffer (matching the framebuffer resolution)
    std::vector<float> z_buffer(WIDTH * HEIGHT, 1.0f);

    bool running = true;
    SDL_Event event;

    float rotation_angle = 0.0f;
    uint64_t last_time = SDL_GetTicks(); 
    float rotation_speed = 4.0f; // Speed in radians per second (~57 degrees/sec)

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }

        // Calculate elapsed time since the last frame
        uint64_t current_time = SDL_GetTicks();
        float delta_time = (current_time - last_time) / 1000.0f; // Convert ms to seconds
        last_time = current_time;

        std::fill(framebuffer.begin(), framebuffer.end(), 0xFF1a1a1a);
        std::fill(z_buffer.begin(), z_buffer.end(), 1.0f); // Reset depth to max distance

        rotation_angle += rotation_speed * delta_time;

        Matrix4 model = multiply(create_rotation_y(rotation_angle), create_rotation_x(rotation_angle));
        Matrix4 view  = create_translation(0.0f, 0.0f, 3.0f); // Push scene 3 units forward from camera
        Matrix4 proj  = create_projection(90.0f, static_cast<float>(WIDTH) / HEIGHT, 0.1f, 100.0f);

        try {
        std::array<float, 3> arr = {0.0f, 0.0f, 0.0f};

        std::pair<std::vector<Vertex>, std::vector<int>> p = cube_assignment(arr, 1.0f, 0xFFFF0000);

        for(int i=0; i<p.first.size(); i++){
            p.first[i] = transform(view, transform(model, p.first[i]));
        }
        Mesh mesh(p.first, p.second);
            DrawMesh(mesh, framebuffer, z_buffer, proj, 0.1);

        } catch (const std::invalid_argument& e) {}
        

        SDL_UpdateTexture(screen_texture, nullptr, framebuffer.data(), WIDTH * sizeof(uint32_t));

        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer, screen_texture, nullptr, nullptr);
        SDL_RenderPresent(renderer);
    }

    SDL_DestroyTexture(screen_texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}