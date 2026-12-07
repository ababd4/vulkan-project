#pragma once

#include "Core/Handle.h"
#include "Graphics/Backend/Vulkan/Buffer.h"
#include "Graphics/Asset/MeshAsset.h"
#include "Graphics/Resource/MeshResource.h"
#include "Graphics/Resource/MaterialResource.h"

namespace Third
{

	struct ModelNodeResource
	{
		std::string name;

		glm::mat4 localTransform{ 1.f };
		u32 meshIndex = InvalidIndex;
		std::vector<u32> children;
	};

	// Renderable model on GPU
	struct ModelResource
	{
		std::string name;

		std::vector<Handle<MeshResource>> meshes;
		std::vector<Handle<MaterialResource>> materials;
		std::vector<ModelNodeResource> nodes;
		std::vector<u32> rootNodes;
	};
}