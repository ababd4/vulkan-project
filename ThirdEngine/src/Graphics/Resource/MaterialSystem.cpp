#include "MaterialSystem.h"

#include "Graphics/Backend/Vulkan/Init.h"
#include "Graphics/Backend/Vulkan/PipelineBuilder.h"
#include "Graphics/Resource/ResourceManager.h"
#include "Graphics/Render/ShaderStructs.h"

namespace Third
{
	void MaterialSystem::Init(const VulkanContext* context, MaterialPipelineDesc desc, ResourceManager& rm)
	{
		m_pContext = context;

		InitPipelines(desc);
		InitDescriptorPool();
		BuildDefaultMaterial(rm);
	}

	void MaterialSystem::Cleanup()
	{
		descriptorPool.DestroyPools(m_pContext->GetDevice());

		vkDestroyDescriptorSetLayout(m_pContext->GetDevice(), materialLayout, nullptr);

		vkDestroyPipeline(m_pContext->GetDevice(), opaquePipeline.pipeline, nullptr);
		vkDestroyPipelineLayout(m_pContext->GetDevice(), opaquePipeline.layout, nullptr);
		vkDestroyPipeline(m_pContext->GetDevice(), transparentPipeline.pipeline, nullptr);
		//vkDestroyPipelineLayout(device, transparentPipeline.layout, nullptr);
	}

	void MaterialSystem::InitPipelines(MaterialPipelineDesc desc)
	{
		VkDevice device = m_pContext->GetDevice();

		VkPipelineRenderingCreateInfo renderingCreateInfo{};
		renderingCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
		renderingCreateInfo.colorAttachmentCount = 1;
		renderingCreateInfo.pColorAttachmentFormats = &desc.colorFormat;
		renderingCreateInfo.depthAttachmentFormat = desc.depthFormat;
		renderingCreateInfo.stencilAttachmentFormat = VK_FORMAT_UNDEFINED;

		VkShaderModule meshFragShader;
		if (!vkutil::LoadShaderModule(desc.fragmentShaderPath, device, &meshFragShader)) {
			fmt::println("Error when building the triangle fragment shader module");
		}

		VkShaderModule meshVertexShader;
		if (!vkutil::LoadShaderModule(desc.vertexShaderPath, device, &meshVertexShader)) {
			fmt::println("Error when building the triangle vertex shader module");
		}

		VkPushConstantRange matrixRange{};
		matrixRange.offset = 0;
		matrixRange.size = sizeof(GPUDrawPushConstants);
		matrixRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;

		DescriptorLayoutBuilder layoutBuilder;
		layoutBuilder.add_binding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
		layoutBuilder.add_binding(1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);
		layoutBuilder.add_binding(2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);
		layoutBuilder.add_binding(3, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);

		materialLayout = layoutBuilder.build(device, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT);

		// TODO::Add shadow descirptor set layout

		// set 0: scene data
		// set 1: material data
		// set 2: shadow map
		VkDescriptorSetLayout layouts[] = { desc.sceneDataDescriptorSetLayout, materialLayout, desc.shadowDescriptorSetLayout };

		VkPipelineLayoutCreateInfo mesh_layout_info = vkinit::CreatePipelineLayoutCreateInfo();
		mesh_layout_info.setLayoutCount = 3;
		mesh_layout_info.pSetLayouts = layouts;
		mesh_layout_info.pPushConstantRanges = &matrixRange;
		mesh_layout_info.pushConstantRangeCount = 1;

		VkPipelineLayout newLayout;
		VK_CHECK(vkCreatePipelineLayout(device, &mesh_layout_info, nullptr, &newLayout));

		opaquePipeline.layout = newLayout;
		transparentPipeline.layout = newLayout;

		PipelineBuilder pipelineBuilder;
		pipelineBuilder.set_shaders(meshVertexShader, meshFragShader);
		pipelineBuilder.set_input_topology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
		pipelineBuilder.set_polygon_mode(VK_POLYGON_MODE_FILL);
		pipelineBuilder.set_cull_mode(VK_CULL_MODE_NONE, VK_FRONT_FACE_CLOCKWISE);
		pipelineBuilder.set_multisampling_none();
		pipelineBuilder.disable_blending();
		pipelineBuilder.enable_depthtest(true, VK_COMPARE_OP_LESS);
		//pipelineBuilder.disable_depthtest();

		pipelineBuilder.set_color_attachment_format(desc.colorFormat);
		pipelineBuilder.set_depth_format(desc.depthFormat);

		pipelineBuilder._pipelineLayout = newLayout;
		opaquePipeline.pipeline = pipelineBuilder.BuildPipeline(device);

		pipelineBuilder.enable_blending_alphablend();
		pipelineBuilder.enable_depthtest(false, VK_COMPARE_OP_LESS);

		transparentPipeline.pipeline = pipelineBuilder.BuildPipeline(device);

		vkDestroyShaderModule(device, meshFragShader, nullptr);
		vkDestroyShaderModule(device, meshVertexShader, nullptr);
	}

	void MaterialSystem::InitDescriptorPool()
	{
		// we can stimate the descriptors we will need accurately
		std::vector<DescriptorAllocatorGrowable::PoolSizeRatio> sizes = { { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 3 },
			{ VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 3 },
			{ VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 } 
		};

		descriptorPool.Init(m_pContext->GetDevice(), 64, sizes);
	}

	std::unique_ptr<MaterialResource> MaterialSystem::BuildMaterial(const MaterialAsset& asset, std::vector<Handle<TextureResource>>& textureHandles, const ResourceManager& rm)
	{
		auto resource = std::make_unique<MaterialResource>();

		resource->constants = asset.constants;
		resource->pass = asset.pass;
		resource->pipeline = &opaquePipeline;

		if (asset.pass == MaterialPass::Transparent) {
			resource->pipeline = &transparentPipeline;
		}

		// set default(white) texture
		Handle<TextureResource> handle{};
		handle.index = 0;
		resource->baseColorTexture = handle;
		resource->metallicRoughnessTexture = handle;
		resource->normalTexture = handle;
		resource->occlusionTexture = handle;
		resource->emissiveTexture = handle;

		if (asset.baseColorTexture != InvalidIndex) {
			resource->baseColorTexture = textureHandles[asset.baseColorTexture];
		}
		if (asset.metallicRoughnessTexture != InvalidIndex) {
			resource->metallicRoughnessTexture = textureHandles[asset.metallicRoughnessTexture];
		}
		if (asset.normalTexture != InvalidIndex) {
			resource->normalTexture = textureHandles[asset.normalTexture];
		}
		if (asset.occlusionTexture != InvalidIndex) {
			resource->occlusionTexture = textureHandles[asset.occlusionTexture];
		}
		if (asset.emissiveTexture != InvalidIndex) {
			resource->emissiveTexture = textureHandles[asset.emissiveTexture];
		}

		resource->constantsBuffer = CreateBuffer(m_pContext->GetAllocator(), sizeof(MaterialConstants), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VMA_MEMORY_USAGE_CPU_TO_GPU, false, "material constants");
		auto* mappedData = static_cast<MaterialConstants*>(resource->constantsBuffer.info.pMappedData);
		*mappedData = resource->constants;

		resource->materialSet = descriptorPool.Allocate(m_pContext->GetDevice(), materialLayout);

		writer.clear();
		writer.write_buffer(0, resource->constantsBuffer.buffer, sizeof(MaterialConstants), 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
		writer.write_image(1, rm.GetTexture(resource->baseColorTexture)->image.imageView, rm.GetTexture(resource->baseColorTexture)->sampler, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);
		writer.write_image(2, rm.GetTexture(resource->metallicRoughnessTexture)->image.imageView, rm.GetTexture(resource->metallicRoughnessTexture)->sampler, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);
		writer.write_image(3, rm.GetTexture(resource->normalTexture)->image.imageView, rm.GetTexture(resource->normalTexture)->sampler, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);

		writer.update_set(m_pContext->GetDevice(), resource->materialSet);

		return resource;
	}

	void MaterialSystem::BuildDefaultMaterial(ResourceManager& rm)
	{
		MaterialAsset defaultMaterialAsset{};
		defaultMaterialAsset.name = "DefaultMaterial";
		defaultMaterialAsset.pass = MaterialPass::MainColor;

		// gltf2.0 default values
		defaultMaterialAsset.constants.colorFactors      = glm::vec4(1.f, 1.f, 1.f, 1.f);
		defaultMaterialAsset.constants.metalRoughFactors = glm::vec4(1.f, 1.f, 0.f, 0.f);
		defaultMaterialAsset.constants.extraData.x       = 0.5f;
		defaultMaterialAsset.constants.extraData.y       = static_cast<float>(GPUAlphaMode::Opaque);
		defaultMaterialAsset.constants.extraData.w       = 1.0f;

		std::vector<Handle<TextureResource>> emptyTextures{};

		m_defaultMaterial = rm.RegisterMaterial(BuildMaterial(defaultMaterialAsset, emptyTextures, rm));
	}
}