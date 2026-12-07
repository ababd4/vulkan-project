#pragma once

#include "Graphics/Backend/Vulkan/VkCommon.h"
#include <glm/glm.hpp>

namespace Third
{
	struct GPUDrawPushConstants {
		// model matrix
		glm::mat4 worldMatrix;

		// GPU buffer's device address
		// Used in shaders to access vertex data directly
		VkDeviceAddress vertexBuffer;
	};

	struct GPUSceneData {
		glm::mat4 view;
		glm::mat4 proj;
		glm::mat4 viewproj;

		glm::mat4 lightViewProj;

		glm::vec4 ambientColor;
		glm::vec4 sunlightDirection; //w for sun power
		glm::vec4 sunlightColor;

		glm::vec4 cameraPos;
	};
}