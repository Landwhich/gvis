#include "renderer.hpp"
#include "shaders.hpp"
#include "vulkan_shared.h"

namespace gv = GVIS;

/*
 * Helpers:
 */

void Renderer::createUniformBuffers() {
    for (size_t i = 0; i < gv::MAX_FRAMES_IN_FLIGHT; i++) {
        vk::DeviceSize bufferSize = sizeof(UniformBufferObject);
        // we don't use a staging buffer here due to repeated rewrites every frame
        // not worth the overhead
        auto [buffer, bufferMem] = device.createBuffer(
            bufferSize, 
            vk::BufferUsageFlagBits::eUniformBuffer, 
            vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent
        );

        this->uniformBuffers.emplace_back(std::move(buffer));
        this->uniformBuffersMemory.emplace_back(std::move(bufferMem));
        this->uniformBuffersMapped.emplace_back( this->uniformBuffersMemory.back().mapMemory(0, bufferSize));
    }
}

void Renderer::updateUniformBuffer(
        uint32_t currentImage
) {
    // static means it keeps initial start timestamp
    // const float time = Time::DeltaTime();

    UniformBufferObject ubo{};
    // ubo.model = rotate(
    //     rotate(glm::mat4(1.0f), time * glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f))
    //     ,   time * glm::radians(00.0f)
    //     ,   glm::vec3(1.0f, 0.0f, 0.0f)
    // );
    ubo.view = camera->getView();
    ubo.proj = camera->getProjection();
    memcpy(uniformBuffersMapped[currentImage], &ubo, sizeof(ubo));
}

void Renderer::createTextureResources(){
    uint32_t width = 1;
    uint32_t height = 1;
    uint32_t pixelWidth = 4;
    vk::DeviceSize  imageSize = width * height * pixelWidth;

    auto [stagingBuffer, stagingBufferMemory] = device.createBuffer(
        imageSize
        ,   vk::BufferUsageFlagBits::eTransferSrc
        ,   vk::MemoryPropertyFlagBits::eHostVisible 
        | vk::MemoryPropertyFlagBits::eHostCoherent
    );

    std::array<unsigned char, 4> pixel{ 255, 255, 255, 255 };  
    void* data = stagingBufferMemory.mapMemory(0, imageSize);  
    memcpy(data, pixel.data(), imageSize);
    stagingBufferMemory.unmapMemory();

    std::tie(defaultTextureImage, defaultTextureImageMemory) = device.createImage(
    width
    ,   height
    ,   vk::Format::eR8G8B8A8Srgb
    ,   vk::ImageTiling::eOptimal
    ,   vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled
    ,   vk::MemoryPropertyFlagBits::eDeviceLocal
    );

    vk::raii::CommandBuffer commandBuffer = gv::vkutil::BeginSingleTimeCommands(
        commandPool, device.getDevice());
        gv::vkutil::TransitionImageLayout(
        commandBuffer
        ,   defaultTextureImage
        ,   vk::ImageLayout::eUndefined
        ,   vk::ImageLayout::eTransferDstOptimal
        ,   1 //mip level placeholder
    );
    gv::vkutil::CopyBufferToImage(
        commandBuffer, stagingBuffer,defaultTextureImage, 
        static_cast<uint32_t>(width), static_cast<uint32_t>(height)
    );
    gv::vkutil::TransitionImageLayout(
        commandBuffer
        ,   defaultTextureImage
        ,   vk::ImageLayout::eTransferDstOptimal
        ,   vk::ImageLayout::eShaderReadOnlyOptimal
        ,   1 // mip level placeholder
    );

    gv::vkutil::EndSingleTimeCommands(std::move(commandBuffer), device.getQueue());

    // image views from renderer
    defaultTextureImageView = device.createImageView(
    *defaultTextureImage, vk::Format::eR8G8B8A8Srgb, vk::ImageAspectFlagBits::eColor , 1);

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
        .anisotropyEnable        = vk::True, .maxAnisotropy           = properties.limits.maxSamplerAnisotropy,
        .borderColor             = vk::BorderColor::eIntOpaqueBlack,
        .unnormalizedCoordinates = vk::False,
        .compareEnable           = vk::False,
        .compareOp               = vk::CompareOp::eAlways
    };
    // samplerInfo.minLod = static_cast<float>(mipLevels / 2);
    defaultTextureSampler = vk::raii::Sampler(device.getDevice(), samplerInfo);
}

void Renderer::createCommandPool(){
    vk::CommandPoolCreateInfo poolInfo{
        // hint flag may affect memory layout
        .flags            = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
        .queueFamilyIndex = device.getQueueIndex()
    };

commandPool = vk::raii::CommandPool(device.getDevice(), poolInfo);
}

void Renderer::createCommandBuffers(){
    vk::CommandBufferAllocateInfo allocInfo{
        .commandPool = commandPool, 
        // level is either primary or second access framebuffers
        // second level are usefull for segmented reoccuring sequences
        // and cannot be sent to the queue directly
        .level = vk::CommandBufferLevel::ePrimary, 
        .commandBufferCount = gv::MAX_FRAMES_IN_FLIGHT
    };

    commandBuffers = vk::raii::CommandBuffers(device.getDevice(), allocInfo );
}

void Renderer::transition_image_layout(
    vk::Image               image,
    vk::ImageLayout         old_layout,
    vk::ImageLayout         new_layout,
    vk::AccessFlags2        src_access_mask,
    vk::AccessFlags2        dst_access_mask,
    vk::PipelineStageFlags2 src_stage_mask,
    vk::PipelineStageFlags2 dst_stage_mask,
    vk::ImageAspectFlags    image_aspect_flags
) {
    vk::ImageMemoryBarrier2 barrier = {
        // .sType                  = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .srcStageMask           = src_stage_mask,
        .srcAccessMask          = src_access_mask,
        .dstStageMask           = dst_stage_mask,
        .dstAccessMask          = dst_access_mask,
        .oldLayout              = old_layout,
        .newLayout              = new_layout,
        .srcQueueFamilyIndex    = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex    = VK_QUEUE_FAMILY_IGNORED,
        .image                  = image,
        .subresourceRange       = {
            .aspectMask     = image_aspect_flags,
            .baseMipLevel   = 0,
            .levelCount     = 1,
            .baseArrayLayer = 0,
            .layerCount     = 1
        }
    };

    vk::DependencyInfo dependency_info = {
        .dependencyFlags         = {},
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers    = &barrier
    };

    commandBuffers[frameIndex].pipelineBarrier2(dependency_info);
}

