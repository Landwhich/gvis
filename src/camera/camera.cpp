#include "camera.hpp"

#include <cmath>
#include <limits>

Camera::Camera(
    float fov
    ,   float aspectRatio        
    ,   float nearPlane        
    ,   float farPlane        
)
    :   position{ glm::vec3(0, 2, 10) }
    ,   fov{ fov } 
    ,   aspectRatio{ aspectRatio } 
    ,   nearPlane{ nearPlane } 
    ,   farPlane{ farPlane } 
    //  velocity and state referencing new values 
    ,   target_position{ position } 
{ }

const glm::mat4 Camera::getProjection() const {
    glm::mat4 Projection = 
        glm::perspective(glm::radians(this->fov), this->aspectRatio, nearPlane, farPlane);
    Projection[1][1] *= -1;
    return Projection;
}

const glm::mat4 Camera::getView() const {
    //lerp = lerp > std::numeric_limits<glm::vec3>::epsilon() ? lerp : 0;  
    return glm::lookAt(position, position + front(), worldUp);
}


void Camera::update(float deltaTime) {
    // Frame-rate-independent smoothing; t stays between 0 and 1.
    const float t = 1.0f - std::exp(-acceleration * deltaTime);
    position = glm::mix(position, target_position, t);
}

const glm::vec3 Camera::front() const {
    return glm::normalize(glm::vec3(
            cos(glm::radians(pitch)) * sin(glm::radians(yaw))  
        ,   sin(glm::radians(pitch))
        ,   cos(glm::radians(pitch)) * cos(glm::radians(yaw))  
    ));
}

void Camera::cursorCallback(glm::vec2 mouse){
    if (movement_paused) { 
        last_cursor_pos = mouse; 
        movement_paused = false; 
    }
    yaw     += (last_cursor_pos.x - mouse.x) * mouseSpeed;
    pitch   += (last_cursor_pos.y - mouse.y) * mouseSpeed;
    pitch   = std::clamp(pitch, clamp.first, clamp.second);
    last_cursor_pos = mouse;
}

void Camera::keyboardCallback(Direction direction){
    auto front_vector = front();
    auto right_vector = glm::cross(front_vector, worldUp);
    glm::vec3 accel = glm::vec3{ 0.0f };
    
    switch(direction) {  
        case Direction::FORWARD:   accel += front_vector;   break;   
        case Direction::BACKWARD:  accel -= front_vector;   break;   
        case Direction::UP:        accel += worldUp;        break;   
        case Direction::DOWN:      accel -= worldUp;        break;   
        case Direction::RIGHT:     accel += right_vector;   break;   
        case Direction::LEFT:      accel -= right_vector;   break;   

        default: break; 
    }
    target_position += accel * movementSpeed;
}

void Camera::zoomCallback(float yoff){
    target_position += front() * yoff * scrollSpeed;
}


