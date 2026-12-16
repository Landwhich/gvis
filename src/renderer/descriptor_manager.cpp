#include "descriptor_manager.hpp"
#include "vulkan_shared.h"

namespace gv = GVIS;

DescriptorManager::DescriptorManager(const vk::raii::Device& device) : device(device){
    createDescriptorSetLayout();
    createDescriptorPool();
}

void DescriptorManager::createDescriptorPool(uint32_t maxTextures) {
    std::array<vk::DescriptorPoolSize, 2> poolSizes{{{
        .type = vk::DescriptorType::eUniformBuffer, 
        .descriptorCount = gv::MAX_FRAMES_IN_FLIGHT
    }, {
        .type = vk::DescriptorType::eCombinedImageSampler, 
        .descriptorCount = maxTextures
    }}};

    vk::DescriptorPoolCreateInfo poolInfo{
        .flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
        .maxSets       = gv::MAX_FRAMES_IN_FLIGHT + maxTextures,
        .poolSizeCount = static_cast<uint32_t>(poolSizes.size()),
        .pPoolSizes    = poolSizes.data()
    };
    descriptorPool = vk::raii::DescriptorPool(this->device, poolInfo);
}

void DescriptorManager::createGlobalSet(const std::vector<vk::raii::Buffer>& uniformBuffers) { 
    std::vector<vk::DescriptorSetLayout> layouts(gv::MAX_FRAMES_IN_FLIGHT, 
            *this->descriptorSetLayouts[static_cast<size_t>(Layout::GLOBAL)]);

    vk::DescriptorSetAllocateInfo allocInfo {
        .descriptorPool     = this->descriptorPool,
        .descriptorSetCount = static_cast<uint32_t>(layouts.size()),
        .pSetLayouts        = layouts.data()
    };

    globalDescriptorSets = device.allocateDescriptorSets(allocInfo);
    for (size_t i = 0; i < gv::MAX_FRAMES_IN_FLIGHT; i++) {
        vk::DescriptorBufferInfo bufferInfo{ 
            .buffer = uniformBuffers[i], 
            .offset = 0, 
            .range = sizeof(UniformBufferObject) 
        };
        std::array<vk::WriteDescriptorSet, 1> descriptorWrites{{
        {
            .dstSet          = this->globalDescriptorSets[i],
            .dstBinding      = 0,
            .dstArrayElement = 0,
            .descriptorCount = 1,
            .descriptorType  = vk::DescriptorType::eUniformBuffer,
            .pBufferInfo     = &bufferInfo
        }}};

        this->device.updateDescriptorSets(descriptorWrites, {}); 
    }
}

[[nodiscard]] vk::raii::DescriptorSet DescriptorManager::createTexSet(
        const vk::raii::Sampler& sampler, const vk::raii::ImageView& imageView
) { 
    std::vector<vk::DescriptorSetLayout> layouts(gv::MAX_FRAMES_IN_FLIGHT, 
            *this->descriptorSetLayouts[static_cast<size_t>(Layout::MATERIAL)]);

    vk::DescriptorSetAllocateInfo allocInfo {
        .descriptorPool     = this->descriptorPool,
        .descriptorSetCount = static_cast<uint32_t>(layouts.size()),
        .pSetLayouts        = layouts.data()
    };

    vk::raii::DescriptorSet set = std::move(device.allocateDescriptorSets(allocInfo).front());

    vk::DescriptorImageInfo imageInfo{
        .sampler = sampler, 
        .imageView = imageView, 
        .imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal
    };
    std::array<vk::WriteDescriptorSet, 1> descriptorWrites{{
    {
        .dstSet          = *set,
        .dstBinding      = 0,
        .dstArrayElement = 0,
        .descriptorCount = 1,
        .descriptorType  = vk::DescriptorType::eCombinedImageSampler,
        .pImageInfo      = &imageInfo
    }}};

    this->device.updateDescriptorSets(descriptorWrites, {}); 
    
    return set;
}

void DescriptorManager::createDescriptorSetLayout() { 
    std::array<vk::DescriptorSetLayoutBinding, 1> globalBindings{{{
        .binding = 0, 
        .descriptorType = vk::DescriptorType::eUniformBuffer, 
        .descriptorCount = 1, 
        .stageFlags = vk::ShaderStageFlagBits::eVertex
    }}};

    vk::DescriptorSetLayoutCreateInfo uboLayoutInfo{
        .bindingCount = static_cast<uint32_t>(globalBindings.size()), 
        .pBindings = globalBindings.data()
    };
    descriptorSetLayouts[static_cast<size_t>(Layout::GLOBAL)] = vk::raii::DescriptorSetLayout(device, uboLayoutInfo);

    std::array<vk::DescriptorSetLayoutBinding, 1> textureBindings{{{
        .binding = 0, 
        .descriptorType = vk::DescriptorType::eCombinedImageSampler, 
        .descriptorCount = 1, 
        // stage flag for tex could also be in vert shader (heightmaps)
        .stageFlags = vk::ShaderStageFlagBits::eFragment
    }}};

    vk::DescriptorSetLayoutCreateInfo textureLayoutInfo{
        .bindingCount = static_cast<uint32_t>(textureBindings.size()), 
        .pBindings = textureBindings.data()
    };
    descriptorSetLayouts[static_cast<size_t>(Layout::MATERIAL)] = vk::raii::DescriptorSetLayout(device, textureLayoutInfo);
}
