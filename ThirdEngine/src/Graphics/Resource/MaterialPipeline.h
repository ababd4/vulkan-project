#pragma once

#include "Graphics/Backend/Vulkan/VkCommon.h"

namespace Third
{
	struct MaterialPipeline {
		VkPipeline pipeline;
		VkPipelineLayout layout;

		bool IsValid() {
			return pipeline != VK_NULL_HANDLE && layout != VK_NULL_HANDLE;
		}
	};
}