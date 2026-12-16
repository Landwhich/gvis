#pragma once

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan_raii.hpp>

#include "shaders.hpp"

class DescriptorManager{
  public:
    enum class Layout : size_t{
        GLOBAL
    ,   MATERIAL
    ,   COUNT 
    };
    static constexpr uint32_t MAX_TEXTURES = 128;

    explicit DescriptorManager(const vk::raii::Device& device);
    DescriptorManager(const DescriptorManager&) = delete;
    DescriptorManager& operator=(const DescriptorManager&) = delete;
    DescriptorManager(DescriptorManager&&) = delete;
    DescriptorManager& operator=(DescriptorManager&&) = delete;
    ~DescriptorManager() = default;
    
    const vk::raii::DescriptorPool& pool() const {return descriptorPool;}  
    const std::vector<vk::raii::DescriptorSet>& globalSet() const {return globalDescriptorSets;}

    const vk::raii::DescriptorSetLayout& layout(Layout type) const {
            return descriptorSetLayouts[static_cast<size_t>(type)];}
    const std::array<vk::raii::DescriptorSetLayout, static_cast<size_t>(Layout::COUNT)>& 
            layouts() const {return descriptorSetLayouts;}
    /*
     * descriptor bindings are used to transmit information from the 
     * cpp code to the shader code. this layout creation is used to feed
     * information to the pipeline in creation for the vertex shader
     */
    void createDescriptorSetLayout();
    void createDescriptorPool(uint32_t maxTextures = MAX_TEXTURES);
    /*
     * descriptor sets are created after the established layout passed to
     * the pipeline and are needed to bind UBO  
     */
    void createGlobalSet(const std::vector<vk::raii::Buffer>& uniformBuffers);
    [[nodiscard]] vk::raii::DescriptorSet createTexSet(
        const vk::raii::Sampler& sampler, 
        const vk::raii::ImageView& imageView
    ); 

  private:
    const vk::raii::Device&                     device;

    vk::raii::DescriptorPool                    descriptorPool = nullptr;
    std::vector<vk::raii::DescriptorSet>        globalDescriptorSets;
    std::array<vk::raii::DescriptorSetLayout, static_cast<size_t>(Layout::COUNT)>  
        descriptorSetLayouts = {nullptr, nullptr};
};

