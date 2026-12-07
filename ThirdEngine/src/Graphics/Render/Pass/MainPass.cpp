#include "MainPass.h"

#include "Graphics/Backend/Vulkan/Init.h"
#include "Graphics/Backend/Vulkan/ImageUtils.h"
#include "Graphics/Backend/Vulkan/Descriptors.h"
#include "Graphics/Resource/MaterialPipeline.h"

#include <iostream>

namespace Third
{
	void MainPass::Init()
	{
		
	}

	void MainPass::Cleanup(const VulkanContext* context)
	{
		m_allocator.DestroyPools(context->GetDevice());
		vkDestroyDescriptorSetLayout(context->GetDevice(), m_shadowDescriptorSetLayout, nullptr);
	}

	void MainPass::Execute(VkCommandBuffer commandBuffer, const RenderData& data, MainPassTarget target, MainPassFrameInputs input, VkDescriptorSet sceneDataDescriptor)
	{
		util::TransitionImage(commandBuffer, target.drawImage.image, target.drawImage.imageFormat, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
		util::TransitionImage(commandBuffer, target.depthImage.image, target.depthImage.imageFormat, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);

		VkClearValue colorClearValue = { 0.f, 0.f, 0.f, 1.f };
		VkClearDepthStencilValue depthClearValue = { 1.f, 0 };

		VkRenderingAttachmentInfo colorAttachment = vkinit::CreateColorAttachmentInfo(target.drawImage.imageView, &colorClearValue, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
		VkRenderingAttachmentInfo depthAttachment = vkinit::CreateDepthAttachmentInfo(target.depthImage.imageView, &depthClearValue, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);

		//VkExtent2D extent = { m_swapchain.GetSwapchainExtent() };
		VkRenderingInfo renderingInfo = vkinit::CreateRenderingInfo(target.extent, &colorAttachment, &depthAttachment);

		vkCmdBeginRendering(commandBuffer, &renderingInfo);

		const MaterialPipeline* lastPipeline = nullptr;
		const MaterialResource* lastMaterial = nullptr;
		VkBuffer lastIndexBuffer = VK_NULL_HANDLE;

		auto draw = [&](const RenderItem& draw) {
			if (draw.material != lastMaterial) {
				lastMaterial = draw.material;

				if (draw.material->pipeline != lastPipeline) {
					lastPipeline = draw.material->pipeline;

					// Set viewport and sicissor values
					VkViewport viewport{};
					viewport.x = 0.0f;
					viewport.y = 0.0f;
					viewport.width = target.extent.width;
					viewport.height = target.extent.height;
					viewport.minDepth = 0.0f;
					viewport.maxDepth = 1.0f;
					vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

					VkRect2D scissor{};
					scissor.offset = { 0, 0 };
					scissor.extent = target.extent;
					vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

					vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, draw.material->pipeline->pipeline);
					vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, draw.material->pipeline->layout, 0, 1, &sceneDataDescriptor, 0, nullptr);
				}

				vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, draw.material->pipeline->layout, 1, 1, &draw.material->materialSet, 0, nullptr);
				vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, draw.material->pipeline->layout, 2, 1, &m_shadowDescriptorSet, 0, nullptr);
			}

			if (draw.indexBuffer != lastIndexBuffer) {
				lastIndexBuffer = draw.indexBuffer;
				vkCmdBindIndexBuffer(commandBuffer, draw.indexBuffer, 0, VK_INDEX_TYPE_UINT32);
			}

			GPUDrawPushConstants pushConstants;
			pushConstants.vertexBuffer = draw.vertexBufferAddress;
			pushConstants.worldMatrix = draw.transform;
			vkCmdPushConstants(commandBuffer, draw.material->pipeline->layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(GPUDrawPushConstants), &pushConstants);

			vkCmdDrawIndexed(commandBuffer, draw.indexCount, 1, draw.firstIndex, 0, 0);
			};

		for (const auto& r : data.opaqueDraws) {
			draw(r);
		}
		for (const auto& r : data.transparentDraws) {
			draw(r);
		}

		vkCmdEndRendering(commandBuffer);
	}

	void MainPass::SetShadowMap(const VulkanContext* context, ShadowPassOutput output)
	{
		//
		//  get ShadowPass output and create descriptorset
		//

		DescriptorLayoutBuilder layoutBuilder;
		layoutBuilder.add_binding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);

		m_shadowDescriptorSetLayout = layoutBuilder.build(context->GetDevice(), VK_SHADER_STAGE_FRAGMENT_BIT);

		// we can stimate the descriptors we will need accurately
		std::vector<DescriptorAllocatorGrowable::PoolSizeRatio> sizes = { { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 3 },
			{ VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 3 },
			{ VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 } };

		m_allocator.Init(context->GetDevice(), 1, sizes);
		m_shadowDescriptorSet = m_allocator.Allocate(context->GetDevice(), m_shadowDescriptorSetLayout);

		DescriptorWriter writer;
		writer.clear();
		writer.write_image(0, output.image.imageView, output.sampler, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);
		writer.update_set(context->GetDevice(), m_shadowDescriptorSet);
	}
}