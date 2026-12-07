#pragma once

#include "Core/Types.h"
#include "Core/Handle.h"
#include "Graphics/Common/Bounds.h"
#include "Graphics/Asset/Vertex.h"

#include <string>
#include <vector>

namespace Third
{
	struct MaterialResource;

	struct SubMeshAsset
	{
		u32 firstIndex;
		u32 indexCount;

		Bounds bounds;

		u32 materialIndex = InvalidIndex;
	};

	struct MeshAsset
	{
		std::string name;

		std::vector<Vertex> vertices;
		std::vector<u32> indices;

		std::vector<SubMeshAsset> subMeshes;
	};	
}