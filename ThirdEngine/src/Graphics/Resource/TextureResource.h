#pragma once

#include "Graphics/Backend/Vulkan/VkCommon.h"
#include "Graphics/Backend/Vulkan/Image.h"

namespace Third
{
	struct TextureResource
	{
		AllocatedImage image{};

		VkSampler sampler = VK_NULL_HANDLE;
	};
}