#pragma once

#include "Core/DeletionQueue.h"
#include "Graphics/Backend/Vulkan/VkContext.h"
#include "Graphics/Backend/Vulkan/VkCommon.h"
#include "Graphics/Backend/Vulkan/Uploader.h"
#include "Graphics/Backend/Vulkan/Image.h"
#include "Graphics/Asset/MeshAsset.h"
#include "Graphics/Asset/ModelAsset.h"
#include "Graphics/Resource/MeshResource.h"
#include "Graphics/Resource/ModelResource.h"
#include "Graphics/Resource/TextureResource.h"
#include "Graphics/Resource/MaterialSystem.h"

#include <memory>

namespace Third
{

	class ResourceManager
	{
	public:

		ResourceManager() = default;
		//~ResourceManager();

		void Init(const VulkanContext* context, Uploader* uploader);
		void Cleanup();
		
		Handle<ModelResource> CreateModel(const ModelAsset& asset, const std::vector<Handle<MaterialResource>>& materialHandles, Handle<MaterialResource> defaultMaterial);
		const ModelResource* GetModel(Handle<ModelResource> handle) const;
		Handle<MeshResource> CreateMesh(const MeshAsset& asset, const std::vector<Handle<MaterialResource>>& materialHandles, Handle<MaterialResource> defaultMaterial);
		const MeshResource* GetMesh(Handle<MeshResource> handle) const;
		Handle<TextureResource> CreateTexture(const ImageAsset& imageAsset, const SamplerAsset& samplerAsset, TextureColorSpace colorSpace);
		const TextureResource* GetTexture(Handle<TextureResource> handle) const;
		Handle<MaterialResource> RegisterMaterial(std::unique_ptr<MaterialResource> resource);
		const MaterialResource* GetMaterial(const Handle<MaterialResource> handle) const;
		VkSampler CreateSampler(const SamplerAsset& asset);

	private:

		const VulkanContext* m_pContext;
		Uploader* m_pUploader;

		DeletionQueue m_deletionQueue;

		// Resources
		std::vector<std::unique_ptr<MeshResource>> m_meshes;
		std::vector<std::unique_ptr<ModelResource>> m_models;
		std::vector<std::unique_ptr<TextureResource>> m_textures;
		std::vector<std::unique_ptr<MaterialResource>> m_materials;

		// default textures
		Handle<TextureResource> m_whiteImage;
		Handle<TextureResource> m_greyImage;
		Handle<TextureResource> m_blackImage;
		Handle<TextureResource> m_errorCheckImage;

		
		void InitDefaultData();
	};
}