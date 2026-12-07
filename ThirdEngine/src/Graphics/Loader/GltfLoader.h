#pragma once

#include "Core/Types.h"
#include "Graphics/Backend/VkContext.h"
#include "Graphics/Model/Model.h"

#include "fastgltf/parser.hpp"
#include "fastgltf/tools.hpp"
#include <fastgltf/glm_element_traits.hpp>

#include <unordered_map>
#include <filesystem>

class Renderer;
class AssetManager;

namespace gltf
{
	std::shared_ptr <gltf::Model> Load(VulkanContext* context, Uploader* uploader, std::string_view filePath, std::string_view name, ShadingType type);
	VkFilter ExtractFilter(fastgltf::Filter filter);
	VkSamplerMipmapMode ExtractMipmapMode(fastgltf::Filter filter);
	std::optional<AllocatedImage> LoadImage(VulkanContext* context, Uploader* uploader, fastgltf::Asset& asset, fastgltf::Image& image, const std::filesystem::path& gltfPath);
}


