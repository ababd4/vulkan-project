#include "ResourceManager.h"

#include <array>
#include <iostream>

namespace Third
{
	//ResourceManager::~ResourceManager()
	//{
	//	Cleanup();
	//}

	void ResourceManager::Init(const VulkanContext* context, Uploader* uploader)
	{
		m_pContext = context;
		m_pUploader = uploader;

		InitDefaultData();
	}

	void ResourceManager::Cleanup()
	{
		for (auto& resource : m_meshes) {
			DestroyBuffer(m_pContext->GetAllocator(), resource->meshBuffers.vertexBuffer, false, "VertexBuffer");
			DestroyBuffer(m_pContext->GetAllocator(), resource->meshBuffers.indexBuffer, false, "IndexBuffer");
			resource->meshBuffers.vertexBuffer = {};
			resource->meshBuffers.indexBuffer = {};
		}

		for (auto& resource : m_materials) {
			DestroyBuffer(m_pContext->GetAllocator(), resource->constantsBuffer, false, "constantsBuffer");
			resource->constantsBuffer = {};
		}

		for (auto& resource : m_textures) {
			if (resource->sampler != VK_NULL_HANDLE) {
				vkDestroySampler(m_pContext->GetDevice(), resource->sampler, nullptr);
				
				resource->sampler = VK_NULL_HANDLE;
			}

			DestroyImage(m_pContext, resource->image);
		}

		m_meshes.clear();
		m_deletionQueue.Flush();
	}

	Handle<ModelResource> ResourceManager::CreateModel(const ModelAsset& asset, const std::vector<Handle<MaterialResource>>& materialHandles, Handle<MaterialResource> defaultMaterial)
	{
		auto resource = std::make_unique<ModelResource>();

		resource->name = asset.name;

		// mesh
		resource->meshes.reserve(asset.meshes.size());
		for (const MeshAsset meshAsset : asset.meshes) {
			const Handle<MeshResource> meshHandle = CreateMesh(meshAsset, materialHandles, defaultMaterial);
			resource->meshes.push_back(meshHandle);
		}

		resource->nodes.reserve(asset.nodes.size());

		for (const NodeAsset& nodeAsset : asset.nodes) {
			ModelNodeResource node{};

			node.name = nodeAsset.name;
			node.localTransform = nodeAsset.localTransform;
			node.meshIndex = nodeAsset.meshIndex;
			node.children = nodeAsset.children;

			resource->nodes.push_back(node);
		}

		resource->rootNodes = asset.rootNodes;

		m_models.push_back(std::move(resource));

		Handle<ModelResource> handle{};
		handle.index = static_cast<u32>(m_models.size() - 1);

		return handle;
	}

	const ModelResource* ResourceManager::GetModel(Handle<ModelResource> handle) const
	{
		if (!handle.IsValid() || handle.index >= m_models.size()) {
			return nullptr;
		}

		return m_models[handle.index].get();
	}

	Handle<MeshResource> ResourceManager::CreateMesh(const MeshAsset& asset, const std::vector<Handle<MaterialResource>>& materialHandles, Handle<MaterialResource> defaultMaterial)
	{
		auto resource = std::make_unique<MeshResource>();

		resource->meshBuffers = m_pUploader->UploadMesh(asset.indices, asset.vertices);
		
		for (const SubMeshAsset& subMeshAsset : asset.subMeshes) {
			SubMeshResource subMesh{};

			subMesh.firstIndex = subMeshAsset.firstIndex;
			subMesh.indexCount = subMeshAsset.indexCount;
			subMesh.bounds = subMeshAsset.bounds;

			if (subMeshAsset.materialIndex != InvalidIndex && subMeshAsset.materialIndex < materialHandles.size()) {
				subMesh.materialHandle = materialHandles[subMeshAsset.materialIndex];
			}
			else {
				subMesh.materialHandle = defaultMaterial;
			}

			resource->subMeshes.push_back(std::move(subMesh));
		}

		m_meshes.push_back(std::move(resource));

		Handle<MeshResource> handle{};
		handle.index = static_cast<u32>(m_meshes.size() - 1);

		return handle;
	}

	const MeshResource* ResourceManager::GetMesh(Handle<MeshResource> handle) const
	{
		if (!handle.IsValid() || handle.index >= m_meshes.size()) {
			return nullptr;
		}

		return m_meshes[handle.index].get();
	}

	Handle<TextureResource> ResourceManager::CreateTexture(const ImageAsset& imageAsset, const SamplerAsset& samplerAsset, TextureColorSpace colorSpace)
	{
		if (imageAsset.pixels.empty()) {
			return m_errorCheckImage;
		}

		auto resource = std::make_unique<TextureResource>();

		VkFormat format = colorSpace == TextureColorSpace::SRGB ? VK_FORMAT_R8G8B8A8_SRGB : VK_FORMAT_R8G8B8A8_UNORM;

		resource->image = CreateImage(m_pContext, m_pUploader, imageAsset.pixels.data(), VkExtent3D{ imageAsset.width, imageAsset.height, 1 }, format, VK_IMAGE_USAGE_SAMPLED_BIT, true);
		resource->sampler = CreateSampler(samplerAsset);

		Handle<TextureResource> handle;
		handle.index = static_cast<u32>(m_textures.size());
		m_textures.push_back(std::move(resource));

		return handle;
	}

	const TextureResource* ResourceManager::GetTexture(Handle<TextureResource> handle) const
	{
		if (!handle.IsValid() || handle.index >= m_textures.size()) {
			return nullptr;
		}

		return m_textures[handle.index].get();
	}

	VkSampler ResourceManager::CreateSampler(const SamplerAsset& asset)
	{
		VkSamplerCreateInfo info = { .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };

		info.maxLod = VK_LOD_CLAMP_NONE;
		info.minLod = 0;
		info.magFilter = asset.magFilter;
		info.minFilter = asset.minFilter;

		VkSampler result;
		vkCreateSampler(m_pContext->GetDevice(), &info, nullptr, &result);

		return result;
	}

	Handle<MaterialResource> ResourceManager::RegisterMaterial(std::unique_ptr<MaterialResource> resource)
	{
		Handle<MaterialResource> handle{};

		handle.index = static_cast<u32>(m_materials.size());
		m_materials.push_back(std::move(resource));

		return handle;
	}

	const MaterialResource* ResourceManager::GetMaterial(const Handle<MaterialResource> handle) const
	{
		if (!handle.IsValid() || handle.index >= m_materials.size()) {
			return nullptr;
		}

		return m_materials[handle.index].get();
	}

	void ResourceManager::InitDefaultData()
	{
		// default samplers
		VkSampler samplerLinearWhite;
		VkSampler samplerLinearGrey;
		VkSampler samplerLinearBlack;
		VkSampler samplerLinearMagenta;
		VkSamplerCreateInfo sampl = { .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };

		sampl.magFilter = VK_FILTER_LINEAR;
		sampl.minFilter = VK_FILTER_LINEAR;
		vkCreateSampler(m_pContext->GetDevice(), &sampl, nullptr, &samplerLinearWhite);
		vkCreateSampler(m_pContext->GetDevice(), &sampl, nullptr, &samplerLinearGrey);
		vkCreateSampler(m_pContext->GetDevice(), &sampl, nullptr, &samplerLinearBlack);
		vkCreateSampler(m_pContext->GetDevice(), &sampl, nullptr, &samplerLinearMagenta);


		// default textures
		auto whiteTex = std::make_unique<TextureResource>();
		auto greyTex = std::make_unique<TextureResource>();
		auto blackTex = std::make_unique<TextureResource>();
		auto magentaTex = std::make_unique<TextureResource>();

		whiteTex->sampler = samplerLinearWhite;
		u32 white = glm::packUnorm4x8(glm::vec4(1, 1, 1, 1));
		whiteTex->image = CreateImage(m_pContext, m_pUploader, (void*)&white, VkExtent3D{ 1, 1, 1 }, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT);
		m_whiteImage.index = m_textures.size();
		m_textures.push_back(std::move(whiteTex));

		greyTex->sampler = samplerLinearGrey;
		u32 grey = glm::packUnorm4x8(glm::vec4(0.66f, 0.66f, 0.66f, 1));
		greyTex->image = CreateImage(m_pContext, m_pUploader, (void*)&grey, VkExtent3D{ 1, 1, 1 }, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT);
		m_greyImage.index = m_textures.size();
		m_textures.push_back(std::move(greyTex));

		blackTex->sampler = samplerLinearBlack;
		u32 black = glm::packUnorm4x8(glm::vec4(0, 0, 0, 0));
		blackTex->image = CreateImage(m_pContext, m_pUploader, (void*)&black, VkExtent3D{ 1, 1, 1 }, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT);
		m_blackImage.index = m_textures.size();
		m_textures.push_back(std::move(blackTex));

		// checkerboard image
		magentaTex->sampler = samplerLinearMagenta;
		u32 magenta = glm::packUnorm4x8(glm::vec4(1, 0, 1, 1));
		std::array<uint32_t, 16 * 16> pixels; //for 16x16 checkerboard texture
		for (int x = 0; x < 16; x++) {
			for (int y = 0; y < 16; y++) {
				pixels[y * 16 + x] = ((x % 2) ^ (y % 2)) ? magenta : black;
			}
		}
		magentaTex->image = CreateImage(m_pContext, m_pUploader, pixels.data(), VkExtent3D{ 16, 16, 1 }, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT);
		m_errorCheckImage.index = m_textures.size();
		m_textures.push_back(std::move(magentaTex));
	}
}