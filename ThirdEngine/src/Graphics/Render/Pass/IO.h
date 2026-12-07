#pragma once

#include "Graphics/Backend/Vulkan/VkCommon.h"
#include "Graphics/Backend/Vulkan/VkContext.h"
#include "Graphics/Backend/Vulkan/Image.h"

namespace Third
{
	struct ShadowPassOutput
	{
		const AllocatedImage& image;
		const VkSampler sampler;

	};
}