#pragma once

#include "Graphics/Backend/Vulkan/VkContext.h"
#include "Graphics/Backend/Vulkan/VkCommon.h"
#include "Graphics/Backend/Vulkan/Descriptors.h"
#include "Graphics/Backend/Vulkan/Image.h"
#include "Graphics/Render/RenderData.h"
#include "Graphics/Render/Pass/MainPass.h"
#include "Graphics/Render/Pass/ShadowPass.h"
#include "Graphics/Render/Pass/DebugOverlayPass.h"
#include "Core/DeletionQueue.h"

#include "Swapchain/Swapchain.h"

namespace Third 
{
	constexpr uint32_t MAX_FRAME = 2;

	struct FrameResource {
		VkCommandPool commandPool;
		VkCommandBuffer commandBuffer;

		VkSemaphore imageSemaphore;
		VkSemaphore renderSemaphore;
		VkFence renderFence;

		DeletionQueue deletionQueue;
		DescriptorAllocatorGrowable frameDescriptor;
	};

	struct DirectionalShadowResources {
		VkPipeline pipeline = VK_NULL_HANDLE;
		VkPipelineLayout layout = VK_NULL_HANDLE;

		AllocatedImage shadowImage{};
		VkSampler shadowSampler = VK_NULL_HANDLE;

		VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
		VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;

		DescriptorAllocatorGrowable allocator;

		VkExtent3D extent = {
			2048,
			2048,
			1
		};

		//void Init(const VulkanContext* context, Renderer* renderer);
		//void Cleanup(const VulkanContext* context);
	};


	class Renderer
	{
	public:

		void Init(const VulkanContext* context, Window* window);
		void Cleanup();
		void Render(const RenderData& data);

		VkDescriptorSetLayout GetSceneDataDescriptorSetLayout() const { return m_gpuSceneDataDescriptorLayout; };
		 VkDescriptorSetLayout GetShadowDescriptorSetLayout() const { return m_mainPass.GetShadowDescriptorSetLayout(); };
		const AllocatedImage& GetDrawImage() { return m_drawImage; };
		const AllocatedImage& GetDepthImage() { return m_depthImage; };

	private:

		const VulkanContext* m_pContext;

		DeletionQueue m_deletionQueue;

		Swapchain m_swapchain;

		// Pass
		MainPass m_mainPass;
		ShadowPass m_shadowPass;
		DebugOverlayPass m_debugOverlayPass;

		// Frame
		uint32_t currentFrameIndex = 0;
		FrameResource m_frameResources[MAX_FRAME];
		FrameResource& GetCurrentFrame() { return m_frameResources[currentFrameIndex % MAX_FRAME]; }

		// Images
		AllocatedImage m_drawImage;
		AllocatedImage m_depthImage;
		VkExtent2D m_drawExtent;
		float renderScale = 1.f;

		// Descriptor
		DescriptorAllocatorGrowable m_descriptorAllocator;
		// Drawing image
		VkDescriptorSet m_drawImageDescriptors;
		VkDescriptorSetLayout m_drawImageDescriptorLayout;
		// Scene Data
		VkDescriptorSetLayout m_gpuSceneDataDescriptorLayout;

		void CreateCommandPool();
		void CreateCommandBuffers();
		void CreateImages(uint32_t width, uint32_t height);
		void CreateDescriptorAllocator();
		void CreateSyncObjects();
		void InitPasses();
		void ConnectEachPasses();
	};
}