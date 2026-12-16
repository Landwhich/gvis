#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/hash.hpp>

#include "mesh.hpp"
#include "pipeline.hpp"
#include "shaders.hpp"


Pipeline::Pipeline(
    const vk::raii::Device& device 
    , const std::array<vk::raii::DescriptorSetLayout, 
      static_cast<size_t>(DescriptorManager::Layout::COUNT)>& layouts   
    ,   const PipelineType pipelineType
    ,   const vk::SurfaceFormatKHR swapchainSurfaceFormat 
    ,   vk::Format depthFormat   
) 
    : device(device)
    ,   descriptorLayouts(layouts)
{

    if (device == nullptr) throw std::runtime_error("device is invalid");
    create(swapchainSurfaceFormat, depthFormat, pipelineType);
};

void Pipeline::create(
    vk::SurfaceFormatKHR swapChainSurfaceFormat, vk::Format depthFormat, const PipelineType type){
    
    ShaderModule shaderModule("slang", device);

    // info given to pipeline to describe the shaders used 
    vk::PipelineShaderStageCreateInfo vertShaderStageInfo{ 
        .stage = vk::ShaderStageFlagBits::eVertex, 
        .module = shaderModule.shaderModule,  
        .pName = "vertMain" 
    };
    vk::PipelineShaderStageCreateInfo fragShaderStageInfo{ 
        .stage = vk::ShaderStageFlagBits::eFragment, 
        .module = shaderModule.shaderModule, 
        .pName = "fragMain" 
    };

    vk::PipelineShaderStageCreateInfo shaderStages[] = {vertShaderStageInfo, fragShaderStageInfo};
 
    // bindings and attributes useful for custom vector use, like with instancing
    auto bindingDescription = Mesh::Vertex::getBindingDescription();
    auto attributeDescriptions = Mesh::Vertex::getAttributeDescriptions();

    vk::PipelineVertexInputStateCreateInfo vertexInputInfo{
        .vertexBindingDescriptionCount   = 1,
        .pVertexBindingDescriptions      = &bindingDescription,
        .vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptions.size()),
        .pVertexAttributeDescriptions    = attributeDescriptions.data()
    };  
    vk::PipelineInputAssemblyStateCreateInfo inputAssembly{
        .topology = vk::PrimitiveTopology::eTriangleList
    }; 

    // TODO use MSAA
    vk::SampleCountFlagBits msaaSamples{vk::SampleCountFlagBits::e1}; 
    vk::PipelineMultisampleStateCreateInfo multisampling{
        .rasterizationSamples = msaaSamples, 
        .sampleShadingEnable = vk::False
    };
 
    // dynamic state is configurable in vulkan without rebuilding the pipeline
    std::vector<vk::DynamicState> dynamicStates = {vk::DynamicState::eViewport, vk::DynamicState::eScissor};
    vk::PipelineDynamicStateCreateInfo dynamicState{
        .dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()), 
        .pDynamicStates = dynamicStates.data()
    };

    // some of the few configurable vulkan pipeline states: viewpoert and scissor
    vk::PipelineViewportStateCreateInfo viewportState{.viewportCount = 1, .scissorCount = 1};
 
    // performs most of the built-in culling like depth and bf
    vk::PipelineRasterizationStateCreateInfo rasterizer{
        .depthClampEnable        = vk::False,
        .rasterizerDiscardEnable = vk::False,
        .polygonMode             = 
            ((type & PipelineType::CategoryMask) == PipelineType::Line) 
            ? vk::PolygonMode::eLine : vk::PolygonMode::eFill,  
        .cullMode                = vk::CullModeFlagBits::eNone,
        .frontFace               = vk::FrontFace::eCounterClockwise,
        .depthBiasEnable         = vk::False,
        .lineWidth               = 1.0f
    };    

    // for blending colours between current and past frambeuffer colour data
    vk::PipelineColorBlendAttachmentState colorBlendAttachment{
        .blendEnable    = vk::False,
        .colorWriteMask = vk::ColorComponentFlagBits::eR                                           
                        | vk::ColorComponentFlagBits::eG 
                        | vk::ColorComponentFlagBits::eB 
                        | vk::ColorComponentFlagBits::eA
    };
    vk::PipelineColorBlendStateCreateInfo colorBlending{
        .logicOpEnable = vk::False, 
        .logicOp = vk::LogicOp::eCopy, 
        .attachmentCount = 1, 
        .pAttachments = &colorBlendAttachment
    };

    std::array<vk::DescriptorSetLayout, static_cast<size_t>(DescriptorManager::Layout::COUNT)> setLayout = { 
            *descriptorLayouts[static_cast<size_t>(DescriptorManager::Layout::GLOBAL)]
        ,   *descriptorLayouts[static_cast<size_t>(DescriptorManager::Layout::MATERIAL)]
    };

    vk::PushConstantRange range {
        .stageFlags = vk::ShaderStageFlagBits::eVertex, 
        .offset = 0,
        .size = sizeof(glm::mat4), // %v4float (vec4) is defined as 16 bytes
    };
     
    // used for shader uniforms. required even if not
    vk::PipelineLayoutCreateInfo pipelineLayoutInfo{
        .setLayoutCount = static_cast<size_t>(DescriptorManager::Layout::COUNT), 
        .pSetLayouts = setLayout.data(),  
        .pushConstantRangeCount = 1,
        .pPushConstantRanges = &range
    };

    vk::PipelineDepthStencilStateCreateInfo depthStencil{
        .depthTestEnable       = vk::True,
        .depthWriteEnable      = vk::True,
        .depthCompareOp        = vk::CompareOp::eLess,
        .depthBoundsTestEnable = vk::False,
        .stencilTestEnable     = vk::False
    };

    pipelineLayout = vk::raii::PipelineLayout(device, pipelineLayoutInfo);
     
    
    // ***********
    // Actual Pipeline Creation
    // ***********
    
    //vk::Format depthFormat = findDepthFormat();
    vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipelineCreateInfoChain = {{
        .stageCount          = 2,
        .pStages             = shaderStages,
        .pVertexInputState   = &vertexInputInfo,
        .pInputAssemblyState = &inputAssembly,
        .pViewportState      = &viewportState,
        .pDepthStencilState  = &depthStencil,
        .pRasterizationState = &rasterizer,
        .pMultisampleState   = &multisampling,
        .pColorBlendState    = &colorBlending,
        .pDynamicState       = &dynamicState,
        .layout              = pipelineLayout,
        .renderPass          = nullptr
    }, {
        .colorAttachmentCount = 1, 
        .pColorAttachmentFormats = &swapChainSurfaceFormat.format, 
        .depthAttachmentFormat = depthFormat
    }}; 
 
    // TODO: explore pipeline caching options
    vkpipeline = vk::raii::Pipeline(
        device, 
        nullptr, 
        pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>()
    );
}

