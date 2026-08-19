#define _USE_MATH_DEFINES
#ifndef CAMERA_HPP
#define CAMERA_HPP

#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include "geometry.hpp" // For Matrix4, Vector3/Vertex

class Camera {
private:
    // Spatial positioning
    float m_x, m_y, m_z;
    
    // Euler angles (in radians)
    float m_pitch;
    float m_yaw;
    
    // Control variables
    float m_look_sensitivity;
    float m_move_speed;
    float m_scale;
    float m_scale_speed;

    // Derived orientation vectors
    Vector3 m_forward;
    Vector3 m_right;
    Vector3 m_up;

    void update_camera_vectors() {
        // Calculate the fresh look-direction vectors based on modified pitch/yaw
        m_forward.x = std::cos(m_yaw) * std::cos(m_pitch);
        m_forward.y = std::sin(m_pitch);
        m_forward.z = std::sin(m_yaw) * std::cos(m_pitch);
        m_forward = normalize(m_forward);

        // Standard World Up is (0, 1, 0)
        Vector3 world_up(0.0f, 1.0f, 0.0f);
        m_right = normalize(cross_product(m_forward, world_up));
        m_up    = cross_product(m_right, m_forward);
    }

public:
    // Constructor initializes baseline parameters
    Camera(float start_x, float start_y, float start_z, 
           float sensitivity = 0.002f, float speed = 5.0f)
        : m_x(start_x), m_y(start_y), m_z(start_z),
          m_pitch(0.0f), m_yaw(-M_PI_2), 
          m_look_sensitivity(sensitivity), m_move_speed(speed),
          m_scale(1.0f), m_scale_speed(0.1f) 
    {
        update_camera_vectors();
    }

    // Process discrete SDL events (mouse motion, scroll wheel)
    void process_event(const SDL_Event& event) {
        if (event.type == SDL_EVENT_MOUSE_MOTION) {
            m_yaw   += event.motion.xrel * m_look_sensitivity;
            m_pitch -= event.motion.yrel * m_look_sensitivity; // Inverted for natural look

            // Clamp pitch to avoid gimbal lock / flipping upside down
            m_pitch = std::clamp(m_pitch, -1.5f, 1.5f);
            update_camera_vectors();
        }
        else if (event.type == SDL_EVENT_MOUSE_WHEEL) {
            m_scale += event.wheel.y * m_scale_speed;
            m_scale = std::max(0.1f, m_scale); // Clamp to prevent inversion
        }
    }

    // Process continuous keyboard states for smooth locomotion
    void update_position(const bool* keyboard_state, float delta_time) {
        float speed = m_move_speed * delta_time;
        
        if (keyboard_state[SDL_SCANCODE_W]) { m_x += m_forward.x * speed; m_z += m_forward.z * speed; }
        if (keyboard_state[SDL_SCANCODE_S]) { m_x -= m_forward.x * speed; m_z -= m_forward.z * speed; }
        if (keyboard_state[SDL_SCANCODE_A]) { m_x -= m_right.x * speed;   m_z -= m_right.z * speed; }
        if (keyboard_state[SDL_SCANCODE_D]) { m_x += m_right.x * speed;   m_z += m_right.z * speed; }
    }

    // Compute and return the final transformation matrix
    Matrix4 get_view_matrix() const {
        // Option A: Custom LookAt matrix combining translation and rotation
        Vector3 target(m_x + m_forward.x, m_y + m_forward.y, m_z + m_forward.z);
        Matrix4 view = create_look_at(Vector3(m_x, m_y, m_z), target, m_up);

        // Incorporate scaling transformations if needed
        Matrix4 scale_matrix = create_scaling(m_scale, m_scale, m_scale);
        
        return multiply(view, scale_matrix);
    }
};

#endif