#pragma once

#include "Graphics/Backend/Vulkan/VkCommon.h"
#include "Graphics/Asset/Vertex.h"
#include "Graphics/Asset/ModelAsset.h"

#include <fastgltf/parser.hpp>
#include <fastgltf/tools.hpp>
#include <fastgltf/glm_element_traits.hpp>

#include <filesystem>

namespace Third
{
	class AssetLoader
	{
	public:
		ModelAsset LoadModel(const std::filesystem::path& path, ShadingType shadingType) const;
	
	private:

		ModelAsset LoadGltf(const std::filesystem::path& path, ShadingType shadingType) const;

		std::optional<ImageAsset> LoadImageAsset(fastgltf::Asset& gltf, fastgltf::Image& image, const std::filesystem::path& path) const;
		std::optional<ImageAsset> DecodeImageMemory(const void* encodedData, std::size_t encodedSize, std::string name) const;
		std::optional<ImageAsset> DecodeImageFile(const std::filesystem::path& path, std::string name) const;

		VkFilter ExtractFilter(fastgltf::Filter filter) const;
		VkSamplerMipmapMode ExtractMipmapMode(fastgltf::Filter filter) const;
	};
}