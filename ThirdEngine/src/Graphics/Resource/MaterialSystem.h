#pragma once

#include "Core/Types.h"
#include "Graphics/Backend/Vulkan/VkContext.h"
#include "Graphics/Backend/Vulkan/VkCommon.h"
#include "Graphics/Backend/Vulkan/Image.h"
#include "Graphics/Backend/Vulkan/Descriptors.h"
#include "Graphics/Resource/MaterialPipeline.h"
#include "Graphics/Resource/MaterialResource.h"
#include <glm/glm.hpp>

#include <memory>

namespace Third
{
	class ResourceManager;

	struct MaterialPipelineDesc
	{
		VkDescriptorSetLayout sceneDataDescriptorSetLayout;
		VkDescriptorSetLayout shadowDescriptorSetLayout;

		VkFormat colorFormat;
		VkFormat depthFormat;
		
		std::string vertexShaderPath;
		std::string fragmentShaderPath;
	};

	// all you need for objects that express metallic and roughness
	struct MaterialSystem {
		MaterialPipeline opaquePipeline;
		MaterialPipeline transparentPipeline;

		VkDescriptorSetLayout materialLayout;
		DescriptorAllocatorGrowable descriptorPool;

		DescriptorWriter writer;

		void Init(const VulkanContext* context, MaterialPipelineDesc desc, ResourceManager& rm);
		void Cleanup();
		Handle<MaterialResource> GetDefaultMaterial() const { return m_defaultMaterial; }

		std::unique_ptr<MaterialResource> BuildMaterial(const MaterialAsset& asset, std::vector<Handle<TextureResource>>& textureHandles, const ResourceManager& rm);

	private:
		const VulkanContext* m_pContext;
		Handle<MaterialResource> m_defaultMaterial;

		void InitPipelines(MaterialPipelineDesc desc);
		void InitDescriptorPool();
		void BuildDefaultMaterial(ResourceManager& rm);
	};
}