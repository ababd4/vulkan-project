#pragma once

#include "Graphics/Backend/Vulkan/VkCommon.h"

namespace Third
{
	namespace util
	{
		void TransitionImage(VkCommandBuffer cmd, VkImage image, VkFormat format, VkImageLayout currentLayout, VkImageLayout newLayout);
		void CopyImageToImage(VkCommandBuffer cmd, VkImage source, VkImage destination, VkExtent2D srcSize, VkExtent2D dstSize);
		void GenerateMipmaps(VkCommandBuffer cmd, VkImage image, VkFormat format, VkExtent2D imageSize);
	}
}