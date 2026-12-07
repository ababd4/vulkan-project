#pragma once

#include "Graphics/Backend/Vulkan/VkCommon.h"

class VulkanContext;
class Uploader;

namespace Third
{
	struct AllocatedImage {
		VkImage image;
		VkImageView imageView;
		VkFormat imageFormat;
		VkExtent3D imageExtent;
		VmaAllocation allocation;
	};

	AllocatedImage CreateImage(const VulkanContext* context, Uploader* uploader, const void* data, VkExtent3D size, VkFormat format, VkImageUsageFlags usage, bool mipmapped = false);
	void DestroyImage(const VulkanContext* context, const AllocatedImage& img);
}