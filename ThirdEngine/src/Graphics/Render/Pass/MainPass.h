#pragma once

#include "Core/Types.h"
#include "Graphics/Backend/Vulkan/VkCommon.h"
#include "Graphics/Backend/Vulkan/VkContext.h"
#include "Graphics/Backend/Vulkan/Image.h"
#include "Graphics/Backend/Vulkan/Descriptors.h"
#include "Graphics/Render/RenderData.h"
#include "Graphics/Render/Pass/IO.h"

namespace Third 
{
	struct MainPassTarget
	{
		const AllocatedImage& drawImage;
		const AllocatedImage& depthImage;
		VkExtent2D extent;
		u32 imageIndex;
	};

	struct MainPassFrameInputs
	{
		const AllocatedImage& shadowImage;
		const VkSampler shadowSampler;
	};

	class MainPass
	{
	public:
		void Init();
		void Cleanup(const VulkanContext* context);
		void Execute(VkCommandBuffer commandBuffer, const RenderData& data, MainPassTarget target, MainPassFrameInputs inputs, VkDescriptorSet sceneDataDescriptor);
		void SetShadowMap(const VulkanContext* context, ShadowPassOutput output);
		VkDescriptorSetLayout GetShadowDescriptorSetLayout() const { return m_shadowDescriptorSetLayout; }

	private:
		DescriptorAllocatorGrowable m_allocator;
		VkDescriptorSet m_shadowDescriptorSet = VK_NULL_HANDLE;
		VkDescriptorSetLayout m_shadowDescriptorSetLayout = VK_NULL_HANDLE;
	};
}