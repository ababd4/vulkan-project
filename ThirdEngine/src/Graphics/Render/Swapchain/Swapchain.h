#pragma once

#include "Graphics/Backend/Vulkan/VkContext.h"
#include "Core/Types.h"

namespace Third 
{
	class Swapchain 
	{

	public:
		void Init(const VulkanContext* context, Window* window);
		void Cleanup();
		void Recreate();

		VkSwapchainKHR GetSwapchain() { return m_swapchain; }
		VkFormat GetSwapchainImageFormat() { return m_swapchainImageFormat; }
		std::vector<VkImage> GetSwapchainImages() { return m_swapchainImages; }
		std::vector<VkImageView> GetSwapchainImageViews() { return m_swapchainImageViews; }
		VkExtent2D GetSwapchainExtent() { return m_swapchainExtent; }
		VkSemaphore GetPresentSemaphoreByIndex(uint32_t imageIndex) { return m_presentSemaphores[imageIndex]; }

	private:
		const VulkanContext* m_pContext;
		Window* m_pWindow;

		VkSwapchainKHR m_swapchain;
		VkFormat m_swapchainImageFormat;
		std::vector<VkImage> m_swapchainImages;
		std::vector<VkImageView> m_swapchainImageViews;
		VkExtent2D m_swapchainExtent;

		// semaphore for present image
		std::vector<VkSemaphore> m_presentSemaphores;

		void CreateSwapchain(uint32_t width, uint32_t height);
		void CreatePresentSemaphore();
		void DestroyPresentSemaphore();
	};
}
