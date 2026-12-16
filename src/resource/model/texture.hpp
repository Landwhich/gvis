#pragma once

#include "resource_manager.hpp"

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include <stb_image.h>

#include <cassert>
#include <filesystem>
#include <memory>
#include <string>

struct Texture : public Resource{

    struct Data{
        int texWidth = 0;
        int texHeight = 0;
        int texChannels = 0;
        std::unique_ptr<stbi_uc, void(*)(void*)> pixels{nullptr, stbi_image_free};
    };

    static Data Loader(fs::path filename);

    explicit Texture(const std::string& id, const VulkanDevice& device, Data inData) 
        : Resource(id)
        ,   device(device)
        ,   data(std::move(inData))
    { 
        assert(data.texWidth > 0 && data.texHeight > 0 && data.pixels != nullptr 
                && "texture data empty");
    };
    ~Texture() { Unload(); }

    bool doLoad() override {return true;};
    void doUnload() override {};

    /*
     * Textures should always get stored in GPU granted they aren't getting 
     * frequently updated (they shouldn't be), and we have the vram for them
     *
     * To do this images are staged in host and then sent to GPU
     */ 
    void createTextureImage(const vk::raii::CommandPool& commandPool);
    void createTextureImageView();

    /*
     * Sampler enables filters and transforms for the image before
     * passing texels to shader
     *
     * Is independant of images and image views and can be used across multiple
     */
    void createTextureSampler();

    const vk::raii::Sampler& sampler() {return textureSampler;}
    const vk::raii::ImageView& view() {return textureImageView;}
    
    vk::raii::DescriptorSet         descriptor = nullptr;

  private:
    const VulkanDevice&             device;

    Texture::Data                   data{};
    vk::raii::Image                 textureImage = nullptr;
    vk::raii::DeviceMemory          textureImageMemory = nullptr;
    vk::raii::ImageView             textureImageView = nullptr;   
    vk::raii::Sampler               textureSampler = nullptr;
};
