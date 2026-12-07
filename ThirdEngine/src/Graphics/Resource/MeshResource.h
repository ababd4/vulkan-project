#pragma once

#include "Graphics/Common/Bounds.h"
#include "Graphics/Backend/Vulkan/Buffer.h"
#include "Graphics/Asset/MeshAsset.h"
#include <vector>

namespace Third
{
	// hold the resources for mesh drawing
	struct GPUMeshBuffers
	{
		AllocatedBuffer indexBuffer;
		AllocatedBuffer vertexBuffer;
		VkDeviceAddress vertexBufferAddress;
	};

	struct SubMeshResource
	{
		u32 firstIndex = 0;
		u32 indexCount = 0;

		Handle<MaterialResource> materialHandle;

		Bounds bounds{};
	};

	struct MeshResource
	{
		GPUMeshBuffers meshBuffers;

		std::vector<SubMeshResource> subMeshes;
	};
}