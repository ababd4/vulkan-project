#include "PipelineBuilder.h"

#include "Graphics/Backend/Vulkan/Init.h"

#include <iostream>
#include <fstream>

namespace Third
{
    void PipelineBuilder::Clear()
    {
        // clear all of the structs we need back to 0 with their correct stype

        _inputAssembly = { .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };

        _rasterizer = { .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };

        _colorBlendAttachment = {};

        _multisampling = { .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };

        _pipelineLayout = {};

        _depthStencil = { .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };

        _renderInfo = { .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };

        _shaderStages.clear();
    }

    VkPipeline PipelineBuilder::BuildPipeline(VkDevice device, VkRenderPass renderPass, uint32_t subpass)
    {
        // make viewport state from our stored viewport and scissor.
       // at the moment we wont support multiple viewports or scissors
        VkPipelineViewportStateCreateInfo viewportState = {};
        viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewportState.pNext = nullptr;

        viewportState.viewportCount = 1;
        viewportState.scissorCount = 1;

        // setup dummy color blending. We arent using transparent objects yet
        // the blending is just "no blend", but we do write to the color attachment
        VkPipelineColorBlendStateCreateInfo colorBlending = {};
        colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        colorBlending.pNext = nullptr;

        colorBlending.logicOpEnable = VK_FALSE;
        colorBlending.logicOp = VK_LOGIC_OP_COPY;

        colorBlending.attachmentCount = 1;
        colorBlending.pAttachments = &_colorBlendAttachment;

        // completely clear VertexInputStateCreateInfo, as we have no need for it
        VkPipelineVertexInputStateCreateInfo _vertexInputInfo = { .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };

        // build the actual pipeline
        // we now use all of the info structs we have been writing into into this one
        // to create the pipeline
        VkGraphicsPipelineCreateInfo pipelineInfo = { .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO };
        // connect the renderInfo to the pNext extension mechanism
        pipelineInfo.pNext = &_renderInfo;

        pipelineInfo.stageCount = (uint32_t)_shaderStages.size();
        pipelineInfo.pStages = _shaderStages.data();
        pipelineInfo.pVertexInputState = &_vertexInputInfo;
        pipelineInfo.pInputAssemblyState = &_inputAssembly;
        pipelineInfo.pViewportState = &viewportState;
        pipelineInfo.pRasterizationState = &_rasterizer;
        pipelineInfo.pMultisampleState = &_multisampling;
        pipelineInfo.pColorBlendState = &colorBlending;
        pipelineInfo.pDepthStencilState = &_depthStencil;
        pipelineInfo.layout = _pipelineLayout;
        pipelineInfo.renderPass = renderPass;
        pipelineInfo.subpass = subpass;

        VkDynamicState state[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_DEPTH_BIAS };

        VkPipelineDynamicStateCreateInfo dynamicInfo = { .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
        dynamicInfo.pDynamicStates = &state[0];
        dynamicInfo.dynamicStateCount = 3;

        pipelineInfo.pDynamicState = &dynamicInfo;

        // its easy to error out on create graphics pipeline, so we handle it a bit
        // better than the common VK_CHECK case
        VkPipeline newPipeline;
        if (vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipelineInfo,
            nullptr, &newPipeline)
            != VK_SUCCESS) {
            std::cout << "Failed to create graphics pipeline" << std::endl;
            return VK_NULL_HANDLE; // failed to create graphics pipeline
        }
        else {
            return newPipeline;
        }
    }

    void PipelineBuilder::set_shaders(VkShaderModule vertexShader, VkShaderModule fragmentShader)
    {
        _shaderStages.clear();

        if (vertexShader && vertexShader != nullptr) {
            _shaderStages.push_back(
                vkinit::CreatePipelineShaderStageCreateInfo(VK_SHADER_STAGE_VERTEX_BIT, vertexShader));
        }

        if (fragmentShader && fragmentShader != nullptr) {
            _shaderStages.push_back(
                vkinit::CreatePipelineShaderStageCreateInfo(VK_SHADER_STAGE_FRAGMENT_BIT, fragmentShader));
        }
    }

    void PipelineBuilder::set_input_topology(VkPrimitiveTopology topology)
    {
        _inputAssembly.topology = topology;

        _inputAssembly.primitiveRestartEnable = VK_FALSE;
    }

    void PipelineBuilder::set_polygon_mode(VkPolygonMode mode)
    {
        _rasterizer.polygonMode = mode;
        _rasterizer.lineWidth = 1.f;
    }

    void PipelineBuilder::set_cull_mode(VkCullModeFlags cullMode, VkFrontFace frontFace)
    {
        _rasterizer.cullMode = cullMode;
        _rasterizer.frontFace = frontFace;
    }

    void PipelineBuilder::set_multisampling_none()
    {
        _multisampling.sampleShadingEnable = VK_FALSE;
        // multisampling defaulted to no multisampling (1 sample per pixel)
        _multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        _multisampling.minSampleShading = 1.0f;
        _multisampling.pSampleMask = nullptr;
        // no alpha to coverage either
        _multisampling.alphaToCoverageEnable = VK_FALSE;
        _multisampling.alphaToOneEnable = VK_FALSE;
    }

    void PipelineBuilder::disable_blending()
    {
        // default write mask
        _colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        // no blending
        _colorBlendAttachment.blendEnable = VK_FALSE;
    }

    void PipelineBuilder::set_color_attachment_format(std::optional<VkFormat> format)
    {
        if (format.has_value()) {
            _colorAttachmentformat = format.value();
            _renderInfo.colorAttachmentCount = 1;
            _renderInfo.pColorAttachmentFormats = &_colorAttachmentformat;
        }
        else {
            _renderInfo.colorAttachmentCount = 0;
            _renderInfo.pColorAttachmentFormats = nullptr;
        }
    }

    void PipelineBuilder::disable_color_attachment()
    {
        _renderInfo.colorAttachmentCount = 0;
        _renderInfo.pColorAttachmentFormats = nullptr;
    }

    void PipelineBuilder::set_depth_format(VkFormat format)
    {
        _renderInfo.depthAttachmentFormat = format;
    }

    void PipelineBuilder::disable_depthtest()
    {
        _depthStencil.depthTestEnable = VK_FALSE;
        _depthStencil.depthWriteEnable = VK_FALSE;
        _depthStencil.depthCompareOp = VK_COMPARE_OP_NEVER;
        _depthStencil.depthBoundsTestEnable = VK_FALSE;
        _depthStencil.stencilTestEnable = VK_FALSE;
        _depthStencil.front = {};
        _depthStencil.back = {};
        _depthStencil.minDepthBounds = 0.f;
        _depthStencil.maxDepthBounds = 1.f;
    }

    void PipelineBuilder::enable_depthtest(bool depthWriteEnable, VkCompareOp op)
    {
        _depthStencil.depthTestEnable = VK_TRUE;
        _depthStencil.depthWriteEnable = depthWriteEnable;
        _depthStencil.depthCompareOp = op;
        _depthStencil.depthBoundsTestEnable = VK_FALSE;
        _depthStencil.stencilTestEnable = VK_FALSE;
        _depthStencil.front = {};
        _depthStencil.back = {};
        _depthStencil.minDepthBounds = 0.f;
        _depthStencil.maxDepthBounds = 1.f;
    }

    void PipelineBuilder::enable_blending_additive()
    {
        _colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        _colorBlendAttachment.blendEnable = VK_TRUE;
        _colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        _colorBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        _colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
        _colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        _colorBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        _colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
    }

    void PipelineBuilder::enable_blending_alphablend()
    {
        _colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        _colorBlendAttachment.blendEnable = VK_TRUE;
        _colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        _colorBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        _colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
        _colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        _colorBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        _colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
    }

    void PipelineBuilder::enable_rasterizer()
    {
        _rasterizer.depthBiasEnable = VK_TRUE;
    }

    void PipelineBuilder::disable_rasterizer()
    {
        _rasterizer.rasterizerDiscardEnable = VK_FALSE;
    }

    //void vkutil::load_shader_module(const char* filePath, VkDevice device, VkShaderModule* outShaderModule)
    //{
    //	std::fstream file("../shaders/add.comp.spv", std::ios::in | std::ios::binary);
    //	if (!file.good()) abort();
    //	std::vector< std::uint8_t > code;
    //	code.assign(
    //		std::istreambuf_iterator< char >(file),
    //		std::istreambuf_iterator< char >()
    //	);
    //
    //	VkShaderModuleCreateInfo shader_module_create_info;
    //	shader_module_create_info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    //	shader_module_create_info.pNext = nullptr;
    //	shader_module_create_info.flags = 0u;
    //	shader_module_create_info.codeSize = code.size();
    //	shader_module_create_info.pCode = reinterpret_cast<const uint32_t*>(code.data());
    //	VK_CHECK(vkCreateShaderModule(device, &shader_module_create_info, nullptr, outShaderModule));
    //}

    bool vkutil::LoadShaderModule(std::string filePath, VkDevice device, VkShaderModule* outShaderModule)
    {
        // open the file. With cursor at the end
        std::ifstream file(filePath, std::ios::ate | std::ios::binary);

        if (!file.is_open()) {
            return false;
        }

        // find what the size of the file is by looking up the location of the cursor
        // because the cursor is at the end, it gives the size directly in bytes
        size_t fileSize = (size_t)file.tellg();

        // spirv expects the buffer to be on uint32, so make sure to reserve a int
        // vector big enough for the entire file
        std::vector<uint32_t> buffer(fileSize / sizeof(uint32_t));

        // put file cursor at beginning
        file.seekg(0);

        // load the entire file into the buffer
        file.read((char*)buffer.data(), fileSize);

        // now that the file is loaded into the buffer, we can close it
        file.close();

        // create a new shader module, using the buffer we loaded
        VkShaderModuleCreateInfo createInfo = {};
        createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        createInfo.pNext = nullptr;

        // codeSize has to be in bytes, so multply the ints in the buffer by size of
        // int to know the real size of the buffer
        createInfo.codeSize = buffer.size() * sizeof(uint32_t);
        createInfo.pCode = buffer.data();

        // check that the creation goes well.
        VkShaderModule shaderModule;
        if (vkCreateShaderModule(device, &createInfo, nullptr, &shaderModule) != VK_SUCCESS) {
            return false;
        }
        *outShaderModule = shaderModule;
        return true;
    }
}