#pragma once

struct Mesh;

struct MeshComponent {
    Mesh* mesh = nullptr;
    explicit MeshComponent(Mesh* mesh) : mesh{mesh} {} 
};
