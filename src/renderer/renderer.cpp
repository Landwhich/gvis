#include <iostream>

#include "renderer.hpp"
#include "vulkan_shared.h"

namespace gv = GVIS;

Renderer::Renderer(
    const VulkanDevice& device, GraphicsContext& context, Camera* const camera
) 
    :   context{context}
    ,   device{device}
    ,   camera{camera}
{
    std::cout << " - Creating Swap Chain...\n";
    swapchain = std::make_unique<Swapchain>(device, context);    
}

vk::raii::CommandBuffer* Renderer::beginFrame(){
    auto [result, newImageIndex] = swapchain->acquireNextImage(frameIndex);

    imageIndex = newImageIndex;

    if (result == vk::Result::eErrorOutOfDateKHR) {
        swapchain->recreate();
        swapchain->createDepthResources();
        return nullptr;
    }

    if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR) {
        assert(result == vk::Result::eTimeout || result == vk::Result::eNotReady 
                && "beginFrame: bad result" );
    }

    swapchain->resetFences(frameIndex); 

    auto &commandBuffer = commandBuffers[frameIndex];
    // the vk::CommandBufferBeginInfo struct will be left blank until needed
    commandBuffer.begin({});
    return &commandBuffer;
}

void Renderer::endFrame(){
    vk::PipelineStageFlags waitDestinationStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput);
    const vk::SubmitInfo submitInfo{
        .waitSemaphoreCount   = 1,
        .pWaitSemaphores      = &*swapchain->presentCompleteSemaphores[frameIndex],
        .pWaitDstStageMask    = &waitDestinationStageMask,
        .commandBufferCount   = 1,
        .pCommandBuffers      = &*commandBuffers[frameIndex],
        .signalSemaphoreCount = 1,
        .pSignalSemaphores    = &*swapchain->renderFinishedSemaphores[imageIndex]
    };
    device.getQueue().submit(submitInfo, *swapchain->inFlightFences[frameIndex]);

    const vk::PresentInfoKHR presentInfo{
        .waitSemaphoreCount = 1,
        .pWaitSemaphores    = &*swapchain->renderFinishedSemaphores[imageIndex],
        .swapchainCount     = 1,
        .pSwapchains        = &*swapchain->swapChain,
        .pImageIndices      = &imageIndex
    };

    auto presentResult = device.getQueue().presentKHR(presentInfo);

    if ((presentResult == vk::Result::eSuboptimalKHR) 
        || (presentResult == vk::Result::eErrorOutOfDateKHR) 
        || context.resized
    ) {
        context.resized = false;
        swapchain->recreate();
    } else {
    // There are no other success codes than eSuccess; on any error code, presentKHR already threw an exception.
        assert(presentResult == vk::Result::eSuccess);
    }

    frameIndex = (frameIndex + 1) % gv::MAX_FRAMES_IN_FLIGHT;
}

void Renderer::beginSwapchainRenderPass(const vk::raii::CommandBuffer& commandBuffer){
    // Before starting rendering, transition the swapchain image to vk::ImageLayout::eColorAttachmentOptimal
    // transitioning the image is required to make sure it's laid out properly for differing draw ops
    transition_image_layout(
        swapchain->images[imageIndex],
        vk::ImageLayout::eUndefined,
        vk::ImageLayout::eColorAttachmentOptimal,               // layout format
        // srcAccessMask (no need to wait for previous operations)
        {},                                                                
        vk::AccessFlagBits2::eColorAttachmentWrite,             // dstAccessMask
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,     // srcStage
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,     // dstStage
        vk::ImageAspectFlagBits::eColor
    );
    transition_image_layout(
        *swapchain->depthImage,
        vk::ImageLayout::eUndefined,
        vk::ImageLayout::eDepthAttachmentOptimal,
        vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
        vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
        vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
        vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
        vk::ImageAspectFlagBits::eDepth
    );

    // default values for depth and colour
    vk::ClearValue clearColor{};
    clearColor.color = vk::ClearColorValue(std::array<float, 4>{{0.1f, 0.0f, 0.0f, 1.0f}});
    vk::ClearValue clearDepth{};
    clearDepth.depthStencil = vk::ClearDepthStencilValue(1.0f, 0);

    vk::RenderingAttachmentInfo attachmentInfo = {
        .imageView   = swapchain->imageViews[imageIndex],
        .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp      = vk::AttachmentLoadOp::eClear,
        .storeOp     = vk::AttachmentStoreOp::eStore,
        .clearValue  = clearColor
    };
    vk::RenderingAttachmentInfo depthAttachmentInfo = {
        .imageView   = swapchain->depthImageView,
        .imageLayout = vk::ImageLayout::eDepthAttachmentOptimal,
        .loadOp      = vk::AttachmentLoadOp::eClear,
        .storeOp     = vk::AttachmentStoreOp::eDontCare,
        .clearValue  = clearDepth
    };

    vk::RenderingInfo renderingInfo = {
        .renderArea           = {.offset = {0, 0}, .extent = swapchain->extent},
        .layerCount           = 1,
        .colorAttachmentCount = 1,
        .pColorAttachments    = &attachmentInfo,
        .pDepthAttachment     = &depthAttachmentInfo
    };
    commandBuffer.beginRendering(renderingInfo);

    commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, *graphicsPipeline->pipeline());
    commandBuffer.setViewport(0, vk::Viewport{
    0.0f, 0.0,  
    static_cast<float>(swapchain->extent.width), 
    static_cast<float>(swapchain->extent.height), 
    // height * -1 to compensate for y flip
    // -static_cast<float>(swapChainExtent.height), 
    0.0f, 1.0f
    });
    commandBuffer.setScissor(0, vk::Rect2D{vk::Offset2D{0, 0}, swapchain->extent});
}

void Renderer::endSwapchainRenderPass(const vk::raii::CommandBuffer& commandBuffer){
    commandBuffer.bindDescriptorSets(
        vk::PipelineBindPoint::eGraphics
        , graphicsPipeline->layout()
        , static_cast<size_t>(DescriptorManager::Layout::GLOBAL)
        , *descriptorManager->globalSet()[frameIndex]
        , nullptr 
    );

    for (const auto& entity : models) {
        if (auto mc = entity.get<MeshComponent>())
            mc->mesh->bind(commandBuffer); 
        glm::mat4 modelMat{1.0f} ;
        if (auto t = entity.get<Transform>())
            modelMat = t->matrix(); 
        commandBuffer.pushConstants<glm::mat4>(
            graphicsPipeline->layout(), 
            vk::ShaderStageFlagBits::eVertex, 
            0, modelMat 
        ); 
        vk::DescriptorSet texSet = this->defaultTexSet;
        if (auto texComp = entity.get<TextureComponent>())
            texSet = texComp->texture->descriptor;
        commandBuffer.bindDescriptorSets(
            vk::PipelineBindPoint::eGraphics
            , graphicsPipeline->layout()
            , static_cast<size_t>(DescriptorManager::Layout::MATERIAL)
            , texSet 
            , nullptr 
        );
        if (auto mc = entity.get<MeshComponent>())
            mc->mesh->draw(commandBuffer);
    }
    commandBuffer.endRendering();

    // After rendering, transition the swapchain image to vk::ImageLayout::ePresentSrcKHR
    transition_image_layout(
        swapchain->images[imageIndex],
        vk::ImageLayout::eColorAttachmentOptimal,
        vk::ImageLayout::ePresentSrcKHR,
        vk::AccessFlagBits2::eColorAttachmentWrite,             // srcAccessMask
        {},                                                     // dstAccessMask
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,     // srcStage
        vk::PipelineStageFlagBits2::eBottomOfPipe,              // dstStage
        vk::ImageAspectFlagBits::eColor
    );
    commandBuffer.end();
}

void Renderer::init(){

    std::cout << " - Creating Command Pool...\n";
    this->createCommandPool();
    std::cout << " - Creating Descriptor Manager...\n";
    descriptorManager = std::make_unique<DescriptorManager>(device.getDevice());
}

void Renderer::update(float deltaTime) {
    if (camera) { camera->update(deltaTime); }
    updateUniformBuffer(this->frameIndex);
}

void Renderer::setResources(){
    std::cout << " - Creating Resources...\n";
    swapchain->createDepthResources();
    this->createUniformBuffers();
    this->createTextureResources();
    this->defaultTexSet = descriptorManager->createTexSet(
    this->defaultTextureSampler, this->defaultTextureImageView);
    std::cout << " - Creating Global Pipeline Descriptors...\n";
    descriptorManager->createGlobalSet(uniformBuffers); 
    std::cout << " - Creating Command Buffers...\n";
    this->createCommandBuffers();
    std::cout << " - Creating Synch Objects...\n";
    swapchain->createSyncObjects();
}

void Renderer::createPipeline(PipelineType type) {
    std::cout << " - Creating Pipeline...\n";
    switch (type & PipelineType::CategoryMask) {
    case PipelineType::Fill:
        graphicsPipeline = std::make_unique<Pipeline>(
                device.getDevice()
            ,   descriptorManager->layouts()
            ,   type
            ,   swapchain->surfaceFormat
            ,   swapchain->findDepthFormat());
        break;
    case PipelineType::Line:
        graphicsPipeline = std::make_unique<Pipeline>(
                device.getDevice()
            ,   descriptorManager->layouts()
            ,   type
            ,   swapchain->surfaceFormat
            ,   swapchain->findDepthFormat());
        break;
    default:
        assert(false && "Pipeline Type not suported");
        break;
    }
}

void Renderer::queueModel(Mesh* mesh){

}

void Renderer::queueEntity(Entity e){
    if (auto mc = e.get<MeshComponent>()){
        mc->mesh->createBuffers(commandPool);
    }
    if (auto tc = e.get<TextureComponent>()){
        if (tc->texture->descriptor == nullptr){
            auto tex = tc->texture;
            tex->createTextureImage(commandPool);
            tex->createTextureImageView();
            tex->createTextureSampler();
            tex->descriptor = descriptorManager->createTexSet(tex->sampler(), tex->view());
        }
        
    }
    models.push_back(std::move(e));
}

void Renderer::cleanup(){ swapchain->cleanup(); }

