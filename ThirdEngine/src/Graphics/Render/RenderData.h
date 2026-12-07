#pragma once

#include "Core/Types.h"
#include "Graphics/Common/Bounds.h"
#include "Graphics/Backend/Vulkan/VkCommon.h"
#include "Graphics/Resource/MaterialResource.h"
#include "Graphics/Render/ShaderStructs.h"

#include <glm/glm.hpp>

#include <vector>

namespace Third
{
	// all you need to call draw function
	struct RenderItem {
		u32 indexCount;
		u32 firstIndex;
		VkBuffer indexBuffer;

		const MaterialResource* material;
		Bounds bounds;
		glm::mat4 transform;
		VkDeviceAddress vertexBufferAddress;
	};

	struct RenderData {
		GPUSceneData sceneData;

		std::vector<RenderItem> opaqueDraws;
		std::vector<RenderItem> transparentDraws;
	};
}

