#include "ShadowPass.h"

#include "Graphics/Backend/Vulkan/ImageUtils.h"
#include "Graphics/Backend/Vulkan/Init.h"
#include "Graphics/Backend/Vulkan/VkCommon.h"
#include "Graphics/Backend/Vulkan/PipelineBuilder.h"
#include "Graphics/Render/RenderData.h"

namespace Third
{
	void ShadowPass::Init(const VulkanContext* context, const VkDescriptorSetLayout& sceneDataDescriptor)
	{
		//
		// 1. Create shadow images
		//
		shadowImage.imageFormat = VK_FORMAT_D32_SFLOAT;
		shadowImage.imageExtent = extent;

		VkImageUsageFlags shadowImageUsages{};
		shadowImageUsages |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT; // use for depth attachment
		shadowImageUsages |= VK_IMAGE_USAGE_SAMPLED_BIT; // use as texture

		VkImageCreateInfo imageInfo = vkinit::CreateImageCreateInfo(shadowImage.imageFormat, shadowImageUsages, extent);

		// for the draw image, we want to allocate it from gpu local memory
		VmaAllocationCreateInfo allocationInfo = {};
		allocationInfo.usage = VMA_MEMORY_USAGE_GPU_ONLY;
		allocationInfo.requiredFlags = VkMemoryPropertyFlags(VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

		VkResult result = vmaCreateImage(
			context->GetAllocator(),
			&imageInfo,
			&allocationInfo,
			&shadowImage.image,
			&shadowImage.allocation,
			nullptr
		);

		if (result != VK_SUCCESS) {
			throw std::runtime_error(
				"Failed to create shadow map image"
			);
		}

		VkImageViewCreateInfo imageViewInfo = vkinit::CreateImageviewCreateInfo(shadowImage.imageFormat, shadowImage.image, VK_IMAGE_ASPECT_DEPTH_BIT);
		VK_CHECK(vkCreateImageView(context->GetDevice(), &imageViewInfo, nullptr, &shadowImage.imageView));

		VkSamplerCreateInfo samplerInfo{};
		samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;

		samplerInfo.magFilter = VK_FILTER_LINEAR;
		samplerInfo.minFilter = VK_FILTER_LINEAR;

		samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
		samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
		samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
		samplerInfo.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
		samplerInfo.compareEnable = VK_TRUE; // hardware pcf
		samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
		samplerInfo.minLod = 0.f;
		samplerInfo.maxLod = 0.f;

		VK_CHECK(vkCreateSampler(context->GetDevice(), &samplerInfo, nullptr, &shadowSampler));

		//
		// 2. Create shadow map pipeline
		//

		VkFormat depthFormat = shadowImage.imageFormat;

		VkShaderModule meshFragShader;
		if (!vkutil::LoadShaderModule("res/shaders/ShadowMapping.frag.spv", context->GetDevice(), &meshFragShader)) {
			fmt::println("Error when building the triangle fragment shader module");
		}

		VkShaderModule meshVertexShader;
		if (!vkutil::LoadShaderModule("res/shaders/ShadowMapping.vert.spv", context->GetDevice(), &meshVertexShader)) {
			fmt::println("Error when building the triangle vertex shader module");
		}

		VkPushConstantRange matrixRange{};
		matrixRange.offset = 0;
		matrixRange.size = sizeof(GPUDrawPushConstants);
		matrixRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;

		VkDescriptorSetLayout layouts[] = { sceneDataDescriptor };

		VkPipelineLayoutCreateInfo mesh_layout_info = vkinit::CreatePipelineLayoutCreateInfo();
		mesh_layout_info.setLayoutCount = 1;
		mesh_layout_info.pSetLayouts = layouts;
		mesh_layout_info.pPushConstantRanges = &matrixRange;
		mesh_layout_info.pushConstantRangeCount = 1;

		VK_CHECK(vkCreatePipelineLayout(context->GetDevice(), &mesh_layout_info, nullptr, &layout));

		PipelineBuilder pipelineBuilder;
		pipelineBuilder.set_shaders(meshVertexShader, meshFragShader);
		pipelineBuilder.set_input_topology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
		pipelineBuilder.set_polygon_mode(VK_POLYGON_MODE_FILL);
		pipelineBuilder.set_cull_mode(VK_CULL_MODE_FRONT_BIT, VK_FRONT_FACE_CLOCKWISE);
		pipelineBuilder.set_multisampling_none();
		pipelineBuilder.disable_blending();
		pipelineBuilder.enable_depthtest(true, VK_COMPARE_OP_LESS);
		pipelineBuilder.enable_rasterizer();

		pipelineBuilder.disable_color_attachment();
		pipelineBuilder.set_depth_format(shadowImage.imageFormat);

		pipelineBuilder._pipelineLayout = layout;
		pipeline = pipelineBuilder.BuildPipeline(context->GetDevice());

		vkDestroyShaderModule(context->GetDevice(), meshFragShader, nullptr);
		vkDestroyShaderModule(context->GetDevice(), meshVertexShader, nullptr);
	}

	void ShadowPass::Cleanup(const VulkanContext* context)
	{
		vkDestroyImageView(context->GetDevice(), shadowImage.imageView, nullptr);
		vmaDestroyImage(context->GetAllocator(), shadowImage.image, shadowImage.allocation);
		vkDestroySampler(context->GetDevice(), shadowSampler, nullptr);

		vkDestroyPipeline(context->GetDevice(), pipeline, nullptr);
		vkDestroyPipelineLayout(context->GetDevice(), layout, nullptr);
	}

	void ShadowPass::Execute(VkCommandBuffer cmd, const RenderData& data, VkDescriptorSet sceneDataDescriptor)
	{
		// transit shadowImage so that i can record depth
		util::TransitionImage(
			cmd,
			shadowImage.image,
			shadowImage.imageFormat,
			VK_IMAGE_LAYOUT_UNDEFINED,
			VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL
		);

		//std::vector<uint32_t> opaqueDraws;
		//opaqueDraws.reserve(scene.mainDrawcontext->OpaqueSurfaces.size());

		//for (uint32_t i = 0; i < scene.mainDrawcontext->OpaqueSurfaces.size(); i++) {
		//	if (IsVisible(scene.mainDrawcontext->OpaqueSurfaces[i], scene.GetGPUSceneData().lightViewProj)) {
		//		opaqueDraws.push_back(i);
		//	}
		//}

		// sort the opaque surfaces by material and mesh
		//std::sort(opaqueDraws.begin(), opaqueDraws.end(), [&](const auto& iA, const auto& iB) {
		//	const RenderItem& A = scene.mainDrawcontext->OpaqueSurfaces[iA];
		//	const RenderItem& B = scene.mainDrawcontext->OpaqueSurfaces[iB];
		//	if (A.material == B.material) {
		//		return A.indexBuffer < B.indexBuffer;
		//	}
		//	else {
		//		return A.material < B.material;
		//	}
		//	});

		VkClearDepthStencilValue depthClearValue = { 1.f, 0 };
		VkRenderingAttachmentInfo depthAttachment = vkinit::CreateDepthAttachmentInfo(shadowImage.imageView, &depthClearValue, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);

		VkExtent2D extent2d = { extent.width, extent.height };
		VkRenderingInfo renderingInfo = vkinit::CreateRenderingInfo(extent2d, nullptr, &depthAttachment);

		vkCmdBeginRendering(cmd, &renderingInfo);

		// Set viewport and sicissor values
		VkViewport viewport{};
		viewport.x = 0.0f;
		viewport.y = 0.0f;
		viewport.width = static_cast<float>(extent.width);
		viewport.height = static_cast<float>(extent.height);
		viewport.minDepth = 0.0f;
		viewport.maxDepth = 1.0f;
		vkCmdSetViewport(cmd, 0, 1, &viewport);

		VkRect2D scissor{};
		scissor.offset = { 0, 0 };
		scissor.extent = extent2d;
		vkCmdSetScissor(cmd, 0, 1, &scissor);

		vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
		vkCmdSetDepthBias(cmd, 1.25f, 0.0f, 1.75f);
		vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0, 1, &sceneDataDescriptor, 0, nullptr);

		VkBuffer lastIndexBuffer = VK_NULL_HANDLE;

		auto draw = [&](const RenderItem& draw) {
			if (draw.indexBuffer != lastIndexBuffer) {
				lastIndexBuffer = draw.indexBuffer;
				vkCmdBindIndexBuffer(cmd, draw.indexBuffer, 0, VK_INDEX_TYPE_UINT32);
			}

			GPUDrawPushConstants pushConstants;
			pushConstants.vertexBuffer = draw.vertexBufferAddress;
			pushConstants.worldMatrix = draw.transform;
			vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(GPUDrawPushConstants), &pushConstants);

			vkCmdDrawIndexed(cmd, draw.indexCount, 1, draw.firstIndex, 0, 0);
			};

		for (auto& r : data.opaqueDraws) {
			draw(r);
		}

		//for (auto& r : m_pScene->mainDrawcontext->TransparentSurfaces) {
		//	draw(r);
		//}

		vkCmdEndRendering(cmd);

		util::TransitionImage(
			cmd,
			shadowImage.image,
			shadowImage.imageFormat,
			VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
			VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
		);
	}
}