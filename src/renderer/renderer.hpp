#pragma once

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include <memory>
#include <cstdint>

#include "camera.hpp"
#include "context.hpp"
#include "device.hpp"
#include "descriptor_manager.hpp"
#include "entity.hpp"
#include "mesh.hpp"
#include "pipeline.hpp"
#include "swapchain.hpp"
#include "texture.hpp"
#include <vulkan_shared.h>

class Renderer{

    GraphicsContext&                        context;
    const VulkanDevice&                     device;
    Camera* const                           camera;

    std::unique_ptr<Swapchain>              swapchain = nullptr;
    std::unique_ptr<Pipeline>               graphicsPipeline = nullptr;

    //renderer/rendererResource.cpp
    // * * * * * * * *
    vk::raii::CommandPool                   commandPool = nullptr;
    std::vector<vk::raii::CommandBuffer>    commandBuffers;

    std::vector<vk::raii::Buffer>           uniformBuffers;
    std::vector<vk::raii::DeviceMemory>     uniformBuffersMemory;
    std::vector<void *>                     uniformBuffersMapped;
    uint32_t                                frameIndex = 0;
    uint32_t                                imageIndex = 0;

    std::vector<Entity>                     models{};
    std::unique_ptr<Texture>                defaultTex;

    std::unique_ptr<DescriptorManager>      descriptorManager = nullptr;
public:
    Renderer(const VulkanDevice& device, GraphicsContext& context, Camera* const camera);

    Renderer(const Renderer&) = delete;
    Renderer& operator=(Renderer&) = delete;
    Renderer(const Renderer&&) = delete;
    Renderer& operator=(Renderer&&) = delete;

    ~Renderer() = default;
    /*
     * transition target images' layouts for each set of incoming data, 
     * then assemble attachments and their details to be sent to render info   
     * then bind the pipeline to send attachment info
     *
     * finally reset the target image to empty and release command buffer to
     * be redrawn to
     */
    vk::raii::CommandBuffer* beginFrame();
    void endFrame();
    void beginSwapchainRenderPass(const vk::raii::CommandBuffer& commandBuffer);
    void endSwapchainRenderPass(const vk::raii::CommandBuffer& commandBuffer);
    
    void init();
    void setResources();
    void queueModel(Mesh* mesh);
    void queueEntity(Entity e);
    void update(float deltaTime);
    void cleanup();

    // * * * * * * 
    // pipeline layout generation
    void createPipeline(const PipelineType type);

private:

    // default 1x1 white texture for non texured primitves
    void createDefaultTex();
    vk::raii::Image                 defaultTextureImage = nullptr;
    vk::raii::DeviceMemory          defaultTextureImageMemory = nullptr;
    vk::raii::ImageView             defaultTextureImageView = nullptr;   
    vk::raii::Sampler               defaultTextureSampler = nullptr;
    vk::raii::DescriptorSet         defaultTexSet = nullptr;

    // * * * * * * * * * * * * 
    //
    //renderer/rendererResources.cpp
    //
    // * * * * * * * * * * * * 
    /*
     *   
     */
    void createCommandPool();

    void createCommandBuffers();
    
    vk::raii::CommandBuffer& currentCmdBuffer() { return commandBuffers[frameIndex]; } 

    /*
     * create a staging buffer to copy vertex data over and then copy
     * to a vertex buffer optimized for the gpu
     */
    void createUniformBuffers();

    /*
     * uses chrono to track exact time and update irrespective of frame rate
     * TODO: investigate push constants
     */
    void updateUniformBuffer(uint32_t currentImage);

    void createTextureResources();

    //renderer/pipelineResources.cpp
    // * * * * * * * * * * * * 
    void transition_image_layout(
        vk::Image image, vk::ImageLayout old_layout, vk::ImageLayout new_layout, 
        vk::AccessFlags2 src_access_mask, vk::AccessFlags2 dst_access_mask, 
        vk::PipelineStageFlags2 src_stage_mask, vk::PipelineStageFlags2 dst_stage_mask,
        vk::ImageAspectFlags image_aspect_flags
    );

    void copyBuffer(
            vk::raii::Buffer &srcBuffer, 
            vk::raii::Buffer &dstBuffer, 
            vk::DeviceSize size
    );

};

// * * * * * * * * * * * * 
//
// GRAPHICS PIPELINE
//
// * * * * * * * * * * * * 
//
// Input Assembler      // creates model using data from vertex buffer and often an index 
//      |               //      buffer
//      V
// Vertex Shader        // transforms model space to screen for every vertex
//      |
//      V
// Tesselation Shader   // allows subdivison of geometry based on certain rules to
//      |               //      increase mesh quality
//      V
// Geometry Shader      // like tesselation but for primitives: (e.g. triangles, lines
//      |               //      squares, etc...) not great performance and rarely used
//      V
// Rasterization        // breaks primitives into fragments (i.e. pixels) and discards 
//      |               //      pixels that fall outside screen space or fail depth test
//      V
// Fragment Shader      // for all remaining fragements, this shader determines: which 
//      |               //      framebuffer the fragement will go to, color value, and
//      |               //      depth values, based on data ( normals, coords, ...)
//      V
// Color Blending       // blending changes fragments based on previous objects like 
//                      // like how gradients and alpha work 
// * * * * * * * * * * * * 



