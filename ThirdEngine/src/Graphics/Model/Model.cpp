#include "Graphics/Model/Model.h"

#include "Graphics/Backend/Buffer.h"
#include "Graphics/Backend/Vulkan/PipelineBuilder.h"
#include "Graphics/Asset/AssetManager.h"
#include "Graphics/Renderer/Renderer.h"
#include "Graphics/Backend/Init.h"
#include "Graphics/Backend/Image.h"

void gltf::Model::ClearAll(const VulkanContext* context)
{
	//std::cout << "image count = " << images.size() << std::endl;

	descriptorPool.DestroyPools(context->GetDevice());
	//vmaDestroyBuffer(
	// 
	// 
	// 
	// 
	// ->GetAllocator(), materialDataBuffer.buffer, materialDataBuffer.allocation);
	Buffer::DestroyBuffer(context->GetAllocator(), materialDataBuffer, false, "materialData");

	for (auto& [k, v] : meshes)
	{
		//vmaDestroyBuffer(m_pContext->GetAllocator(), v->meshBuffers.indexBuffer.buffer, v->meshBuffers.indexBuffer.allocation);
		//vmaDestroyBuffer(m_pContext->GetAllocator(), v->meshBuffers.vertexBuffer.buffer, v->meshBuffers.vertexBuffer.allocation);

		Buffer::DestroyBuffer(context->GetAllocator(), v->meshBuffers.indexBuffer, false, "index");
		Buffer::DestroyBuffer(context->GetAllocator(), v->meshBuffers.vertexBuffer, false, "vertex");
	}

	for (auto& image : images) 
	{
		//if (image.image == m_pAssetManager->GetErrorImage().image) {
		//	//dont destroy the default images
		//	continue;
		//}

		vkutil::image::DestroyImage(context, image);
	}

	for (auto& sampler : samplers) {
		vkDestroySampler(context->GetDevice(), sampler, nullptr);
	}
}

void gltf::MaterialSystem::Init(VkDevice device, Renderer* renderer, std::string vert, std::string frag)
{
	VkFormat colorFormat = renderer->GetDrawImage().imageFormat;
	VkFormat depthFormat = renderer->GetDepthImage().imageFormat;

	VkPipelineRenderingCreateInfo renderingCreateInfo{};
	renderingCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
	renderingCreateInfo.colorAttachmentCount = 1;
	renderingCreateInfo.pColorAttachmentFormats = &colorFormat;
	renderingCreateInfo.depthAttachmentFormat = depthFormat;
	renderingCreateInfo.stencilAttachmentFormat = VK_FORMAT_UNDEFINED;

	VkShaderModule meshFragShader;
	if (!vkutil::LoadShaderModule(frag, device, &meshFragShader)) {
		fmt::println("Error when building the triangle fragment shader module");
	}

	VkShaderModule meshVertexShader;
	if (!vkutil::LoadShaderModule(vert, device, &meshVertexShader)) {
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

	VkDescriptorSetLayout layouts[] = { renderer->GetGlobalDescriptorSetLayout(), materialLayout, renderer->GetShadowDescriptorSetLayout()};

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

	pipelineBuilder.set_color_attachment_format(renderer->GetDrawImage().imageFormat);
	pipelineBuilder.set_depth_format(renderer->GetDepthImage().imageFormat);

	pipelineBuilder._pipelineLayout = newLayout;
	opaquePipeline.pipeline = pipelineBuilder.BuildPipeline(device);

	pipelineBuilder.enable_blending_alphablend();
	pipelineBuilder.enable_depthtest(false, VK_COMPARE_OP_LESS);

	transparentPipeline.pipeline = pipelineBuilder.BuildPipeline(device);

	vkDestroyShaderModule(device, meshFragShader, nullptr);
	vkDestroyShaderModule(device, meshVertexShader, nullptr);
}

void gltf::MaterialSystem::ClearResources(VkDevice device)
{
	vkDestroyPipeline(device, opaquePipeline.pipeline, nullptr);
	vkDestroyPipelineLayout(device, opaquePipeline.layout, nullptr);
	vkDestroyPipeline(device, transparentPipeline.pipeline, nullptr);

	vkDestroyDescriptorSetLayout(device, materialLayout, nullptr);
}

MaterialInstance gltf::MaterialSystem::WriteMaterial(VkDevice device, MaterialPass pass, const MaterialResources& resources, DescriptorAllocatorGrowable& descriptorAllocator)
{
	MaterialInstance matData;
	matData.passType = pass;
	if (pass == MaterialPass::Transparent) {
		matData.pipeline = &transparentPipeline;
	}
	else {
		matData.pipeline = &opaquePipeline;
	}

	matData.materialSet = descriptorAllocator.Allocate(device, materialLayout);

	writer.clear();
	writer.write_buffer(0, resources.dataBuffer, sizeof(MaterialConstants), resources.dataBufferOffset, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
	writer.write_image(1, resources.colorImage.imageView, resources.colorSampler, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);
	writer.write_image(2, resources.metalRoughImage.imageView, resources.metalRoughSampler, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);
	writer.write_image(3, resources.normalImage.imageView, resources.normalSampler, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);

	writer.update_set(device, matData.materialSet);

	return matData;
}


void gltf::MeshNode::Draw(const glm::mat4& topMatrix, DrawContext& ctx)
{
	glm::mat4 nodeMatrix = topMatrix * worldTransform;

	for (auto& s : mesh->surfaces) {
		RenderObject def;
		def.indexCount = s.count;
		def.firstIndex = s.startIndex;
		def.indexBuffer = mesh->meshBuffers.indexBuffer.buffer;
		def.material = &s.material->data;
		def.bounds = s.bounds;
		def.transform = nodeMatrix;
		def.vertexBufferAddress = mesh->meshBuffers.vertexBufferAddress;

		if (s.material->data.passType == MaterialPass::Transparent) {
			ctx.TransparentSurfaces.push_back(def);
		}
		else {
			ctx.OpaqueSurfaces.push_back(def);
		}
		
	}

	// recurse down
	Node::Draw(topMatrix, ctx);
}

void gltf::Model::Draw(const glm::mat4& topMatrix, DrawContext& ctx)
{
	// create renderables from the scenenodes
	for (auto& n : topNodes) {
		n->Draw(topMatrix, ctx);
	}
}