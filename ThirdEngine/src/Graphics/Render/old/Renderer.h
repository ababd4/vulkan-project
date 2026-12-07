#pragma once

#include "Graphics/Backend/VkContext.h"
#include "Graphics/Backend/Descriptors.h"
#include "Graphics/Backend/Swapchain.h"
#include "UI/ImGuiLayer.h"
#include "Window/Window.h"
#include "Core/Types.h"

class Scene;

struct FrameResource {
	VkCommandPool commandPool;
	VkCommandBuffer commandBuffer;

	VkSemaphore swapchainSemaphore, renderSemaphore;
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

	void Init(VulkanContext* context, Renderer* renderer);
	void Cleanup(VulkanContext* context);
};

constexpr int MAX_FRAME = 2;

class Renderer
{
public:

	void Init(
		VulkanContext* context,
		Window& window,
		ImGuiLayer* imGuiLayer,
		EngineStats* stats
	);

	void Cleanup();
	void Render(Scene& scene, ImGuiLayer& imguiLayer);

	VkDescriptorSetLayout GetGlobalDescriptorSetLayout() { return m_gpuSceneDataDescriptorLayout; }
	VkDescriptorSetLayout GetShadowDescriptorSetLayout() { return m_shadowResources.descriptorSetLayout; }
	AllocatedImage GetDrawImage() { return m_drawImage; }
	AllocatedImage GetDepthImage() { return m_depthImage; }

	// Temporary define <- should not be here
	// Swapchain
	Swapchain m_swapchain;

private:
	VulkanContext* m_pContext;
	//AssetManager* m_pAssetManager;
	//Scene* m_pScene;
	ImGuiLayer* m_pImGuiLayer;
	EngineStats* m_pStats;

	// Push Constants
	GPUDrawPushConstants m_pushConstants;

	// Descriptor
	DescriptorAllocatorGrowable m_descriptorAllocator;
	VkDescriptorSetLayout m_layout;

	// Drawing image
	VkDescriptorSet m_drawImageDescriptors;
	VkDescriptorSetLayout m_drawImageDescriptorLayout;
		
	// Render Pass
	//VkRenderPass m_renderPass;
	//uint32_t subpass;

	// Frame
	//std::vector<VkFramebuffer> m_framebuffers;
	uint32_t currentFrameIndex = 0;
	FrameResource m_frameResources[MAX_FRAME];
	FrameResource& GetCurrentFrame() { return m_frameResources[currentFrameIndex % MAX_FRAME]; }

	// Scene Data
	GPUSceneData m_sceneData;
	VkDescriptorSetLayout m_gpuSceneDataDescriptorLayout;

	// Deletion Queue
	DeletionQueue m_deletionQueue;

	// Images
	AllocatedImage m_drawImage;
	AllocatedImage m_depthImage;
	VkExtent2D m_drawExtent;
	float renderScale = 1.f;

	// resources for shadow mapping
	DirectionalShadowResources m_shadowResources;

	void CreateCommandPool();
	void CreateCommandBuffers();
	void CreateImages(uint32_t width, uint32_t height);
	//void CreateRenderPass();
	//void CreateFramebuffer();
	void CreateDescriptorAllocator();
	void CreateSyncObjects();

	void DrawShadowPass(VkCommandBuffer cmd, Scene& scene, VkDescriptorSet globalDescriptor);
	void DrawMainPass(VkCommandBuffer commandBuffer, Scene& scene, uint32_t imageIndex, VkDescriptorSet globalDescriptor);
	void RecreateSwapchain();
};

