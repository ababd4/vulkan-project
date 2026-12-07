#pragma once

#include "Core/Types.h"
#include "Graphics/Backend/VkContext.h"
#include "Graphics/Backend/Uploader.h"
#include "Graphics/Backend/Image.h"
#include "Graphics/Model/Model.h"

#include <span>
#include <map>

class Swapchain;

class AssetManager
{
public:
	void Init(VulkanContext* context, Uploader* uploader);
	void Cleanup();
	
	void LoadGltfModel(std::string_view name, std::string_view filePath, ShadingType type);

	// Setter
	void SetGltfModel(std::string_view name, std::shared_ptr<gltf::Model> model);

	// Getter
	std::shared_ptr<gltf::Model> GetModelByName(std::string_view name);
	AllocatedImage GetWhiteImage() { return m_whiteImage; }
	AllocatedImage GetBlackImage() { return m_blackImage; }
	AllocatedImage GetGreyImage() { return m_greyImage; }
	AllocatedImage GetErrorImage() { return m_errorCheckerboardImage; }
	VkSampler GetDefaultSamplerLinear() { return m_defaultSamplerLinear; }
	VkSampler GetDefaultSamplerNearest() { return m_defaultSamplerNearest; }
	gltf::MaterialSystem& GetMaterialSystem(ShadingType type) { return m_materialSystems[type]; }

	// Temporary define. should not be here
	void InitMaterials();
	void InitDefaultData();
	void LoadModels();

private:
	VulkanContext* m_pContext;
	Uploader* m_pUploader;

	// models
	std::unordered_map<std::string, std::shared_ptr<gltf::Model>> m_gltfModels;

	// textures
	AllocatedImage m_whiteImage;
	AllocatedImage m_blackImage;
	AllocatedImage m_greyImage;
	AllocatedImage m_errorCheckerboardImage;

	VkSampler m_defaultSamplerLinear;
	VkSampler m_defaultSamplerNearest;

	// HDR Image
	HDRImageData m_hdrImage;

	// factory
	std::unordered_map<ShadingType, gltf::MaterialSystem> m_materialSystems;

	// deletion queue
	DeletionQueue m_deletionQueue;
};

