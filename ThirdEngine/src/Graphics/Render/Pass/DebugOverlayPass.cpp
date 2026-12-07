#include "DebugOverlayPass.h"

#include "Graphics/Backend/Vulkan/Init.h"
#include "Graphics/Backend/Vulkan/PipelineBuilder.h"

#include <iostream>

namespace Third
{
	void DebugOverlayPass::Init(const VulkanContext* context, VkFormat colorFormat)
	{
		// 1. Descriptor Set Layout (set = 0, binding = 0: sampler2D)
		DescriptorLayoutBuilder layoutBuilder;
		layoutBuilder.add_binding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);
		m_descriptorSetLayout = layoutBuilder.build(context->GetDevice(), VK_SHADER_STAGE_FRAGMENT_BIT);

		std::vector<DescriptorAllocatorGrowable::PoolSizeRatio> sizes = {
			{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 }
		};
		m_allocator.Init(context->GetDevice(), 1, sizes);
		m_descriptorSet = m_allocator.Allocate(context->GetDevice(), m_descriptorSetLayout);

		// 2. Pipeline Layout (Push Constants)
		VkPushConstantRange pushConstantRange{};
		pushConstantRange.offset = 0;
		pushConstantRange.size = sizeof(DebugOverlayPushConstants);
		pushConstantRange.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

		VkPipelineLayoutCreateInfo layoutInfo = vkinit::CreatePipelineLayoutCreateInfo();
		layoutInfo.setLayoutCount = 1;
		layoutInfo.pSetLayouts = &m_descriptorSetLayout;
		layoutInfo.pushConstantRangeCount = 1;
		layoutInfo.pPushConstantRanges = &pushConstantRange;

		VK_CHECK(vkCreatePipelineLayout(context->GetDevice(), &layoutInfo, nullptr, &m_pipelineLayout));

		// 3. Pipeline
		VkShaderModule vertShader;
		if (!vkutil::LoadShaderModule("res/shaders/DebugOverlay.vert.spv", context->GetDevice(), &vertShader)) {
			std::cerr << "Failed to load DebugOverlay.vert.spv\n";
		}

		VkShaderModule fragShader;
		if (!vkutil::LoadShaderModule("res/shaders/DebugOverlay.frag.spv", context->GetDevice(), &fragShader)) {
			std::cerr << "Failed to load DebugOverlay.frag.spv\n";
		}

		PipelineBuilder pipelineBuilder;
		pipelineBuilder.set_shaders(vertShader, fragShader);
		pipelineBuilder.set_input_topology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
		pipelineBuilder.set_polygon_mode(VK_POLYGON_MODE_FILL);
		pipelineBuilder.set_cull_mode(VK_CULL_MODE_NONE, VK_FRONT_FACE_CLOCKWISE);
		pipelineBuilder.set_multisampling_none();
		pipelineBuilder.disable_blending();
		pipelineBuilder.disable_depthtest();
		pipelineBuilder.set_color_attachment_format(colorFormat);

		pipelineBuilder._pipelineLayout = m_pipelineLayout;
		m_pipeline = pipelineBuilder.BuildPipeline(context->GetDevice());

		vkDestroyShaderModule(context->GetDevice(), vertShader, nullptr);
		vkDestroyShaderModule(context->GetDevice(), fragShader, nullptr);
	}

	void DebugOverlayPass::Cleanup(const VulkanContext* context)
	{
		VkDevice device = context->GetDevice();

		m_allocator.DestroyPools(device);
		vkDestroyDescriptorSetLayout(device, m_descriptorSetLayout, nullptr);
		vkDestroyPipeline(device, m_pipeline, nullptr);
		vkDestroyPipelineLayout(device, m_pipelineLayout, nullptr);
	}

	void DebugOverlayPass::SetDebugTexture(const VulkanContext* context, VkImageView imageView, VkSampler sampler)
	{
		DescriptorWriter writer;
		writer.clear();
		writer.write_image(0, imageView, sampler, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);
		writer.update_set(context->GetDevice(), m_descriptorSet);
		m_hasTexture = true;
	}

	void DebugOverlayPass::Execute(VkCommandBuffer cmd, VkImageView targetImageView, VkExtent2D targetExtent, DebugOverlayMode mode)
	{
		if (!m_hasTexture) {
			return;
		}

		// set clear nullptr to avoid clearing the target image
		VkRenderingAttachmentInfo colorAttachment = vkinit::CreateColorAttachmentInfo(targetImageView, nullptr, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);

		VkRenderingInfo renderingInfo = vkinit::CreateRenderingInfo(targetExtent, &colorAttachment, nullptr);

		vkCmdBeginRendering(cmd, &renderingInfo);

		const float overlaySize = static_cast<float>(targetExtent.height) * 0.35f;
		const float margin = 16.0f;

		VkViewport viewport{};
		viewport.x = static_cast<float>(targetExtent.width) - overlaySize - margin;
		viewport.y = static_cast<float>(targetExtent.height) - overlaySize - margin;
		viewport.width = overlaySize;
		viewport.height = overlaySize;
		viewport.minDepth = 0.0f;
		viewport.maxDepth = 1.0f;
		vkCmdSetViewport(cmd, 0, 1, &viewport);

		VkRect2D scissor{};
		scissor.offset = {
			static_cast<int32_t>(viewport.x),
			static_cast<int32_t>(viewport.y)
		};
		scissor.extent = {
			static_cast<uint32_t>(overlaySize),
			static_cast<uint32_t>(overlaySize)
		};
		vkCmdSetScissor(cmd, 0, 1, &scissor);

		vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline);
		vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipelineLayout, 0, 1, &m_descriptorSet, 0, nullptr);

		DebugOverlayPushConstants pc{};
		pc.mode = static_cast<int>(mode);
		vkCmdPushConstants(cmd, m_pipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(DebugOverlayPushConstants), &pc);

		vkCmdDraw(cmd, 3, 1, 0, 0);

		vkCmdEndRendering(cmd);
	}
}