#pragma once

#include "Graphics/Backend/Vulkan/VkCommon.h"
#include "Graphics/Backend/Vulkan/Buffer.h"
#include "Graphics/Common/MaterialPass.h"
#include "Graphics/Asset/MaterialAsset.h"

namespace Third
{
	struct TextureResource;
	struct MaterialPipeline;

	struct MaterialResource 
	{
		MaterialPipeline* pipeline = nullptr;

		Handle<TextureResource> baseColorTexture;
		Handle<TextureResource> metallicRoughnessTexture;
		Handle<TextureResource> normalTexture;
		Handle<TextureResource> occlusionTexture;
		Handle<TextureResource> emissiveTexture;

		MaterialConstants constants{};
		AllocatedBuffer constantsBuffer;
		VkDescriptorSet materialSet;

		MaterialPass pass = MaterialPass::MainColor;
	};
}