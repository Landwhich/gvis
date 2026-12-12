#pragma once

#include <glm/glm.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

class Transform {
    glm::vec3 position{0};
    glm::vec3 rotation{0};
    glm::vec3 scaleFactor{1};

    glm::mat4 modelMatrix{1.0f};
    bool matrixDirty = false;
  public:
    Transform() = default; 
    Transform(glm::mat4 matrix) : modelMatrix{matrix} {}; 

    void update();

    void setPosition(glm::vec3 newPosition); void setRotation(glm::vec3 newRotation); 
    void setScale(glm::vec3 newScale); 

    void translate(glm::vec3 offset); 
    void rotate(glm::vec3 offset); 
    void scale(glm::vec3 offset); 

    const glm::mat4& matrix() const {return modelMatrix;}
};

void inline Transform::update(){
    if (!matrixDirty) return;
    glm::mat4 T  = glm::translate(glm::mat4(1.0f), position);
    glm::quat qx = glm::angleAxis(rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));
    glm::quat qy = glm::angleAxis(rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
    glm::quat qz = glm::angleAxis(rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));
    glm::quat q  = qz * qy * qx;        // ZYX order is conventional for Euler composition
    glm::mat4 R  = glm::mat4_cast(q);
    glm::mat4 S  = glm::scale(glm::mat4(1.0f), scaleFactor);
    modelMatrix  = T * R * S;
    matrixDirty  = false;
}

void inline Transform::setPosition(glm::vec3 newPosition) {
    position = newPosition;  
    matrixDirty = true;
}
    
void inline Transform::setRotation(glm::vec3 newRotation) {
    rotation = newRotation;  
    matrixDirty = true;
}

void inline Transform::setScale(glm::vec3 newScale) {
    scaleFactor = newScale;  
    matrixDirty = true;
}

void inline Transform::translate(glm::vec3 offset){ 
    position += offset;  
    matrixDirty = true;
}
    
void inline Transform::rotate(glm::vec3 offset){ 
    rotation += offset;  
    matrixDirty = true;
}

void inline Transform::scale(glm::vec3 offset){ 
    scaleFactor += offset;  
    matrixDirty = true;
}
