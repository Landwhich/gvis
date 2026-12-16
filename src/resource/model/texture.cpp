#include "texture.hpp"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#pragma GCC diagnostic pop

#include "vulkan_shared.h"
#include "gv_file.hpp"

namespace gv = GVIS;

void Texture::createTextureImage(const vk::raii::CommandPool& commandPool){
    vk::DeviceSize  imageSize = data.texWidth * data.texHeight * 4;
    
    auto [stagingBuffer, stagingBufferMemory] = device.createBuffer(
            imageSize
        ,   vk::BufferUsageFlagBits::eTransferSrc
        ,   vk::MemoryPropertyFlagBits::eHostVisible 
        | vk::MemoryPropertyFlagBits::eHostCoherent
    );

    void* data = stagingBufferMemory.mapMemory(0, imageSize);
    memcpy(data, this->data.pixels.get(), imageSize);
    stagingBufferMemory.unmapMemory();

    std::tie(textureImage, textureImageMemory) = device.createImage(
            this->data.texWidth
        ,   this->data.texHeight
        ,   vk::Format::eR8G8B8A8Srgb
        ,   vk::ImageTiling::eOptimal
        ,   vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled
        ,   vk::MemoryPropertyFlagBits::eDeviceLocal
    );

    vk::raii::CommandBuffer commandBuffer = gv::vkutil::BeginSingleTimeCommands(
            commandPool, device.getDevice());
    gv::vkutil::TransitionImageLayout(
        commandBuffer
        ,   textureImage
        ,   vk::ImageLayout::eUndefined
        ,   vk::ImageLayout::eTransferDstOptimal
        ,   1 // mip level placeholder
    );
    gv::vkutil::CopyBufferToImage(
        commandBuffer, stagingBuffer, textureImage, 
        static_cast<uint32_t>(this->data.texWidth), static_cast<uint32_t>(this->data.texHeight)
    );
    gv::vkutil::TransitionImageLayout(
        commandBuffer
        ,   textureImage
        ,   vk::ImageLayout::eTransferDstOptimal
        ,   vk::ImageLayout::eShaderReadOnlyOptimal
        ,   1 // mip level placeholder
    );
    gv::vkutil::EndSingleTimeCommands(std::move(commandBuffer), device.getQueue());
}

void Texture::createTextureImageView(){
    // image views from renderer
    textureImageView = device.createImageView(
        *textureImage, vk::Format::eR8G8B8A8Srgb, vk::ImageAspectFlagBits::eColor , 1);
}

void Texture::createTextureSampler() {
    vk::PhysicalDeviceProperties properties = device.getPhysicalDevice().getProperties();
    vk::SamplerCreateInfo samplerInfo{
        // filtering options for over and under samples
        .magFilter               = vk::Filter::eLinear,
        .minFilter               = vk::Filter::eLinear,
        .mipmapMode              = vk::SamplerMipmapMode::eLinear,
        .mipLodBias              = 0.0f,
        .minLod                  = 0.0f,
        .maxLod                  = vk::LodClampNone,
        // address modes for repeating textures per axis
        .addressModeU            = vk::SamplerAddressMode::eRepeat,
        .addressModeV            = vk::SamplerAddressMode::eRepeat,
        .addressModeW            = vk::SamplerAddressMode::eRepeat,
        .anisotropyEnable        = vk::True,
        .maxAnisotropy           = properties.limits.maxSamplerAnisotropy,
        .borderColor             = vk::BorderColor::eIntOpaqueBlack,
        .unnormalizedCoordinates = vk::False,
        .compareEnable           = vk::False,
        .compareOp               = vk::CompareOp::eAlways
    };
    // samplerInfo.minLod = static_cast<float>(mipLevels / 2);
    textureSampler = vk::raii::Sampler(device.getDevice(), samplerInfo);
}

static Texture::Data loadstbi(fs::path path);

Texture::Data Texture::Loader(fs::path filename){
    return loadstbi(gv::read_texture(filename));
}


static Texture::Data loadstbi(fs::path path){
    Texture::Data data;
    stbi_uc* pixels = stbi_load(
        path.string().c_str()
        ,   &data.texWidth
        ,   &data.texHeight
        ,   &data.texChannels
        ,   STBI_rgb_alpha
    );

    if (!pixels)
        throw std::runtime_error(std::string("could not load texture: [stbi] ") + stbi_failure_reason());

    data.pixels = std::unique_ptr<stbi_uc, void(*)(void*)>(pixels, stbi_image_free);

    return data;
}

    

