#pragma once

#define GLM_FORCE_RADIANS
// #define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
// #define GLM_ENABLE_EXPERIMENTAL
// #include <glm/gtx/hash.hpp>

class Camera {
    // view
    double pitch{0.0f}; 
    double yaw{180.0f};
    glm::vec3 position;
    glm::vec3 worldUp{ 0, 1, 0 };
    // Perspective
    float fov; 
    float aspectRatio; 
    float nearPlane; 
    float farPlane; 

  public: 
    enum class Direction;
    float scrollSpeed = 0.1f;
    float movementSpeed = 5.00f;
    float mouseSpeed = 0.1f;
    float acceleration = 0.015f;
    std::pair<double, double> clamp{ -60, 60 };

    Camera(
        float fov
        ,   float aspectRatio        
        ,   float nearPlane        
        ,   float farPlane        
    ); 
    
    void update(float deltaTime);
    const glm::mat4 getView() const;
    const glm::mat4 getProjection() const;
    const glm::vec3 front() const; 
        
    void cursorCallback(glm::vec2 mouse);
    void keyboardCallback(Direction direction);
    void zoomCallback(float yoff);
    void mouseLifted() { movement_paused = true; };

  private:
    // velocity and move states
    bool                        movement_paused{ true };
    mutable glm::vec3           target_position{ 0 };
    mutable glm::vec2           last_cursor_pos{ 0 };
};


enum class Camera::Direction{
    FORWARD,
    BACKWARD,
    UP,
    DOWN,
    LEFT,
    RIGHT,
};
