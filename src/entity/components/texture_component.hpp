#pragma once

struct Texture;

struct TextureComponent {
    Texture* texture = nullptr;
    explicit TextureComponent(Texture* texture) : texture{texture} {} 
};
