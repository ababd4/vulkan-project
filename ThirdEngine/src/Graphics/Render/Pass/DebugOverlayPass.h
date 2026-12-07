#pragma once

#include "Core/Types.h"
#include "Graphics/Backend/Vulkan/VkCommon.h"
#include "Graphics/Backend/Vulkan/VkContext.h"
#include "Graphics/Backend/Vulkan/Image.h"
#include "Graphics/Backend/Vulkan/Descriptors.h"

namespace Third
{
	enum class DebugOverlayMode : u32
	{
		Color = 0,
		SingleChannelR = 1,
		DepthEnhanced = 2
	};

	struct DebugOverlayPushConstants
	{
		u32 mode = 1;
		f32 nearPlane = 0.1f;
		f32 farPlane = 100.0f;
		f32 padding = 0.0f;
	};

	class DebugOverlayPass
	{
	public:
		void Init(const VulkanContext* context, VkFormat colorFormat);
		void Cleanup(const VulkanContext* context);

		void SetDebugTexture(const VulkanContext* context, VkImageView imageView, VkSampler sampler);
		void Execute(VkCommandBuffer cmd, VkImageView targetImageView, VkExtent2D targetExtent, DebugOverlayMode mode = DebugOverlayMode::SingleChannelR);

	private:

		VkPipeline m_pipeline = VK_NULL_HANDLE;
		VkPipelineLayout m_pipelineLayout = VK_NULL_HANDLE;
		VkDescriptorSetLayout m_descriptorSetLayout = VK_NULL_HANDLE;

		DescriptorAllocatorGrowable m_allocator;
		VkDescriptorSet m_descriptorSet = VK_NULL_HANDLE;
		bool m_hasTexture = false;
	};
}