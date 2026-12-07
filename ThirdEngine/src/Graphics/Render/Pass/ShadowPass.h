#pragma once

#include "Graphics/Backend/Vulkan/VkCommon.h"
#include "Graphics/Backend/Vulkan/VkContext.h"
#include "Graphics/Backend/Vulkan/Image.h"
#include "Graphics/Backend/Vulkan/Descriptors.h"
#include "Graphics/Render/RenderData.h"
#include "Graphics/Render/Pass/IO.h"

namespace Third
{
	class ShadowPass
	{
	public:
		void Init(const VulkanContext* context, const VkDescriptorSetLayout& sceneDataDescriptor);
		void Cleanup(const VulkanContext* context);
		void Execute(VkCommandBuffer cmd, const RenderData& data, VkDescriptorSet sceneDataDescriptor);

		ShadowPassOutput GetOutput() const {
			return ShadowPassOutput{
				shadowImage, shadowSampler
			};
		}

	private:
		VkPipeline pipeline = VK_NULL_HANDLE;
		VkPipelineLayout layout = VK_NULL_HANDLE;

		AllocatedImage shadowImage{};
		VkSampler shadowSampler = VK_NULL_HANDLE;

		VkExtent3D extent = {
			2048,
			2048,
			1
		};
	};
}