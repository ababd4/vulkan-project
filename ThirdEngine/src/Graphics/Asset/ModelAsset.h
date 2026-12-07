#pragma once

#include "Core/Types.h"
#include "Graphics/Asset/MeshAsset.h"
#include "Graphics/Asset/MaterialAsset.h"
#include "Graphics/Asset/NodeAsset.h"
#include "Graphics/Asset/TextureAsset.h"

#include <string>
#include <vector>
#include <filesystem>

namespace Third
{;
	struct ModelAsset
	{
		std::string name;
		std::filesystem::path sourcePath;

		std::vector<MeshAsset> meshes;
		std::vector<MaterialAsset> materials;
		std::vector<ImageAsset> images;
		std::vector<TextureAsset> textures;
		std::vector<SamplerAsset> samplers;
		std::vector<NodeAsset> nodes;
		std::vector<u32> rootNodes;
	};
}