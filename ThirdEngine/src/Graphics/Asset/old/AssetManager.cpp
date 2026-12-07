#include "../Asset/AssetManager.h"

#include "Util/Util.h"
#include "Graphics/Backend/Swapchain.h"
#include "Graphics/Backend/Buffer.h"
#include "Graphics/Backend/Init.h"
#include "Graphics/Loader/GltfLoader.h"

#include <array>

void AssetManager::Init(VulkanContext* context, Uploader* uploader)
{
	m_pContext = context;
	m_pUploader = uploader;

	InitDefaultData();
	InitMaterials();
	LoadModels();
}

void AssetManager::Cleanup()
{
	//for (auto& [name, mesh] : m_meshes) {
	//	Buffer::DestroyBuffer(m_pContext->GetAllocator(), mesh.meshBuffers.vertexBuffer, false, "vertex");
	//	Buffer::DestroyBuffer(m_pContext->GetAllocator(), mesh.meshBuffers.indexBuffer, false, "index");
	//}
	//m_meshes.clear();
	
	for (auto& [name, model] : m_gltfModels) {
		model->ClearAll(m_pContext);
	}
	m_gltfModels.clear();

	m_deletionQueue.Flush();
}

void AssetManager::InitMaterials()
{
	gltf::MaterialSystem ms;
	m_materialSystems[ShadingType::Phong] = ms;
	m_materialSystems[ShadingType::PBR] = ms;

	m_materialSystems[ShadingType::Phong].Init(m_pContext->GetDevice(), m_pRenderer, "res/shaders/Phong.vert.spv", "res/shaders/Phong.frag.spv");
	m_materialSystems[ShadingType::PBR].Init(m_pContext->GetDevice(), m_pRenderer, "res/shaders/PBR.vert.spv", "res/shaders/PBR.frag.spv");

	m_deletionQueue.PushFunction([this] {
		m_materialSystems[ShadingType::Phong].ClearResources(m_pContext->GetDevice());
		m_materialSystems[ShadingType::PBR].ClearResources(m_pContext->GetDevice());
	});
}

void AssetManager::LoadModels()
{
	LoadGltfModel("cube", "res/models/cube.glb", ShadingType::Phong);
	LoadGltfModel("floor", "res/models/floor.glb", ShadingType::Phong);
	LoadGltfModel("case", "res/models/case.glb", ShadingType::Phong);
	LoadGltfModel("teapot1", "res/models/utah_teapot.glb", ShadingType::Phong);
	LoadGltfModel("teapot2", "res/models/utah_teapot.glb", ShadingType::Phong);
	//LoadGltfModel("structure", "res/models/structure.glb", ShadingType::Phong);
	LoadGltfModel("helmet", "res/models/DamagedHelmet/DamagedHelmet.gltf", ShadingType::PBR);
	LoadGltfModel("sponza", "res/models/Sponza/Sponza.gltf", ShadingType::PBR);
}

//void AssetManager::SetSurface(std::string name, std::vector<GeoSurface>& surface)
//{
//	m_meshes[name].surfaces = surface;
//}

std::shared_ptr<gltf::Model> AssetManager::GetModelByName(std::string_view name)
{
	auto it = m_gltfModels.find(std::string(name));
	if (it != m_gltfModels.end()) {
		return it->second;
	}
	
	return nullptr;
}

void AssetManager::LoadGltfModel(std::string_view name, std::string_view filePath, ShadingType type)
{
	gltf::Load(m_pContext, filePath, std::string(name), type);
}

void AssetManager::InitDefaultData()
{
	//std::array<Vertex, 4> rect_vertices;

	//rect_vertices[0].position = { 0.5,-0.5, 0 };
	//rect_vertices[1].position = { 0.5,0.5, 0 };
	//rect_vertices[2].position = { -0.5,-0.5, 0 };
	//rect_vertices[3].position = { -0.5,0.5, 0 };

	//rect_vertices[0].color = { 0,0, 0,1 };
	//rect_vertices[1].color = { 0.5,0.5,0.5 ,1 };
	//rect_vertices[2].color = { 1,0, 0,1 };
	//rect_vertices[3].color = { 0,1, 0,1 };

	//std::array<uint32_t, 6> rect_indices;

	//rect_indices[0] = 0;
	//rect_indices[1] = 1;
	//rect_indices[2] = 2;

	//rect_indices[3] = 2;
	//rect_indices[4] = 1;
	//rect_indices[5] = 3;

	//UploadMesh(m_pRenderer, "rectangle", rect_indices, rect_vertices);

	//3 default textures, white, grey, black. 1 pixel each
	uint32_t white = glm::packUnorm4x8(glm::vec4(1, 1, 1, 1));
	m_whiteImage = vkutil::image::CreateImage(m_pContext, m_pUploader, (void*)&white, VkExtent3D{ 1, 1, 1 }, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT);

	uint32_t grey = glm::packUnorm4x8(glm::vec4(0.66f, 0.66f, 0.66f, 1));
	m_greyImage = vkutil::image::CreateImage(m_pContext, m_pUploader, (void*)&grey, VkExtent3D{ 1, 1, 1 }, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT);

	uint32_t black = glm::packUnorm4x8(glm::vec4(0, 0, 0, 0));
	m_blackImage = vkutil::image::CreateImage(m_pContext, m_pUploader, (void*)&black, VkExtent3D{ 1, 1, 1 }, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT);

	//checkerboard image
	uint32_t magenta = glm::packUnorm4x8(glm::vec4(1, 0, 1, 1));
	std::array<uint32_t, 16 * 16 > pixels; //for 16x16 checkerboard texture
	for (int x = 0; x < 16; x++) {
		for (int y = 0; y < 16; y++) {
			pixels[y * 16 + x] = ((x % 2) ^ (y % 2)) ? magenta : black;
		}
	}
	m_errorCheckerboardImage = vkutil::image::CreateImage(m_pContext, m_pUploader, pixels.data(), VkExtent3D{ 16, 16, 1 }, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT);

	VkSamplerCreateInfo sampl = { .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };

	sampl.magFilter = VK_FILTER_NEAREST;
	sampl.minFilter = VK_FILTER_NEAREST;

	vkCreateSampler(m_pContext->GetDevice(), &sampl, nullptr, &m_defaultSamplerNearest);

	sampl.magFilter = VK_FILTER_LINEAR;
	sampl.minFilter = VK_FILTER_LINEAR;
	vkCreateSampler(m_pContext->GetDevice(), &sampl, nullptr, &m_defaultSamplerLinear);

	m_deletionQueue.PushFunction([&]() {
		vkDestroySampler(m_pContext->GetDevice(), m_defaultSamplerLinear, nullptr);
		vkDestroySampler(m_pContext->GetDevice(), m_defaultSamplerNearest, nullptr);

		vkutil::image::DestroyImage(m_pContext, m_whiteImage);
		vkutil::image::DestroyImage(m_pContext, m_greyImage);
		vkutil::image::DestroyImage(m_pContext, m_blackImage);
		vkutil::image::DestroyImage(m_pContext, m_errorCheckerboardImage);
	});
}

void AssetManager::SetGltfModel(std::string_view name, std::shared_ptr<gltf::Model> model)
{
	m_gltfModels[std::string(name)] = model;
}