#include "AssetLoader.h"

#include "Graphics/Backend/Vulkan/Image.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>
#include <glm/gtc/quaternion.hpp>

#include <stb_image/stb_image.h>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace Third
{
	ModelAsset AssetLoader::LoadModel(const std::filesystem::path& path, ShadingType shadingType) const
	{
		if (!std::filesystem::exists(path)) {
			throw std::runtime_error("Model file does not exist: " + path.string());
		}

		// check extension
		std::string extension = path.extension().string();

		std::transform(
			extension.begin(),
			extension.end(),
			extension.begin(),
			[](unsigned char c) {
				return static_cast<char>(
					std::tolower(c)
				);
			}
		);

		if (extension == ".gltf" || extension == ".glb") {
			return LoadGltf(path, shadingType);
		}

		throw std::runtime_error("Unsupported model format: " + extension);
	}

	ModelAsset AssetLoader::LoadGltf(const std::filesystem::path& path, ShadingType shadingType) const 
	{
		fastgltf::Parser parser{};

		constexpr auto options = 
			fastgltf::Options::DontRequireValidAssetMember | 
			fastgltf::Options::AllowDouble | 
			fastgltf::Options::LoadGLBBuffers | 
			fastgltf::Options::LoadExternalBuffers;

		fastgltf::GltfDataBuffer data;
		const auto dataResult = data.loadFromFile(path);
		if (!dataResult) {
			throw std::runtime_error("Failed to read gltf file: " + path.string());
		}

		fastgltf::Asset gltf;

		auto type = fastgltf::determineGltfFileType(&data);
		if (type == fastgltf::GltfType::glTF) {
			auto load = parser.loadGLTF(&data, path.parent_path(), options);
			if (load) {
				gltf = std::move(load.get());
			}
			else {
				throw std::runtime_error("Failed to read gltf file: " + std::to_string(fastgltf::to_underlying(load.error())));
			}
		}
		else if (type == fastgltf::GltfType::GLB) {
			auto load = parser.loadBinaryGLTF(&data, path.parent_path(), options);
			if (load) {
				gltf = std::move(load.get());
			}
			else {
				throw std::runtime_error("Failed to read gltf file: " + std::to_string(fastgltf::to_underlying(load.error())));
			}
		}
		else {
			throw std::runtime_error("Failed to determine glTF container");
		}

		ModelAsset modelAsset{};
		modelAsset.name = path.stem().string();
		modelAsset.sourcePath = path;

		// image
		modelAsset.images.reserve(gltf.images.size());

		for (fastgltf::Image& image : gltf.images) {
			std::optional<ImageAsset> loadedImage = LoadImageAsset(gltf, image, path);

			if (loadedImage.has_value()) {
				modelAsset.images.push_back(std::move(loadedImage.value()));
			}
			else {
				ImageAsset invalidImage{};

				invalidImage.name = image.name.empty() ? "InvalidImage" : std::string(image.name);

				modelAsset.images.push_back(std::move(invalidImage));
			}
		}

		// sampler
		modelAsset.samplers.reserve(gltf.samplers.size());

		for (const fastgltf::Sampler& sampler : gltf.samplers) {
			SamplerAsset samplerAsset{};

			if (sampler.magFilter.has_value()) {
				samplerAsset.magFilter = ExtractFilter(sampler.magFilter.value_or(fastgltf::Filter::Nearest));
			}
			if (sampler.minFilter.has_value()) {
				samplerAsset.minFilter = ExtractFilter(sampler.minFilter.value_or(fastgltf::Filter::Nearest));
			}

			samplerAsset.mode = ExtractMipmapMode(sampler.minFilter.value_or(fastgltf::Filter::Nearest));
			
			modelAsset.samplers.push_back(samplerAsset);
		}

		// texture
		modelAsset.textures.reserve(gltf.textures.size());

		for (const fastgltf::Texture& texture : gltf.textures) {
			TextureAsset textureAsset{};

			textureAsset.name = texture.name.empty() ? "UnnamedTexture" : std::string(texture.name);

			if (texture.imageIndex.has_value()) {
				textureAsset.imageIndex = static_cast<u32>(texture.imageIndex.value());
			}

			if (texture.samplerIndex.has_value()) {
				textureAsset.samplerIndex = static_cast<u32>(texture.samplerIndex.value());
			}

			modelAsset.textures.push_back(textureAsset);
		}

		// material
		modelAsset.materials.reserve(gltf.materials.size());

		for (const fastgltf::Material& material : gltf.materials) {
			MaterialAsset materialAsset{};

			materialAsset.name = material.name.empty() ? "UnnamedMaterial" : std::string(material.name);
			materialAsset.type = shadingType;

			// base color
			materialAsset.constants.colorFactors = glm::vec4(
				material.pbrData.baseColorFactor[0],
				material.pbrData.baseColorFactor[1],
				material.pbrData.baseColorFactor[2],
				material.pbrData.baseColorFactor[3]
			);

			// metallic / roughness
			materialAsset.constants.metalRoughFactors.x = material.pbrData.metallicFactor;
			materialAsset.constants.metalRoughFactors.y = material.pbrData.roughnessFactor;

			// alpha
			materialAsset.constants.extraData.x = material.alphaCutoff;
			
			switch (material.alphaMode) {
			case fastgltf::AlphaMode::Opaque:
				materialAsset.constants.extraData.y = static_cast<float>(GPUAlphaMode::Opaque);
				break;
			case fastgltf::AlphaMode::Mask:
				materialAsset.constants.extraData.y = static_cast<float>(GPUAlphaMode::Mask);
				break;
			case fastgltf::AlphaMode::Blend:
				materialAsset.constants.extraData.y = static_cast<float>(GPUAlphaMode::Blend);
				break;
			}

			// set pass
			materialAsset.pass = MaterialPass::MainColor;
			if (material.alphaMode == fastgltf::AlphaMode::Blend) {
				materialAsset.pass = MaterialPass::Transparent;
			}

			// base color texture
			if (material.pbrData.baseColorTexture.has_value()) {
				materialAsset.baseColorTexture = material.pbrData.baseColorTexture->textureIndex;
			}
			// metallic roughness texture
			if (material.pbrData.metallicRoughnessTexture.has_value()) {
				materialAsset.metallicRoughnessTexture = material.pbrData.metallicRoughnessTexture->textureIndex;
			}
			// normal texture
			if (material.normalTexture.has_value()) {
				materialAsset.normalTexture = material.normalTexture->textureIndex;
			}
			// occlusion texture
			if (material.occlusionTexture.has_value()) {
				materialAsset.occlusionTexture = material.occlusionTexture->textureIndex;
				materialAsset.constants.extraData.w = material.occlusionTexture->strength;
			}
			// emissive texture
			if (material.emissiveTexture.has_value()) {
				materialAsset.emissiveTexture = material.emissiveTexture->textureIndex;
			}

			modelAsset.materials.push_back(std::move(materialAsset));
		}

		modelAsset.meshes.reserve(gltf.meshes.size());

		for (fastgltf::Mesh& mesh : gltf.meshes) {
			MeshAsset meshAsset;
			meshAsset.name = mesh.name.empty() ? "UnnamedMesh" : std::string(mesh.name);

			for (const fastgltf::Primitive& p : mesh.primitives) {
				SubMeshAsset subMesh{};
				subMesh.firstIndex = static_cast<u32>(meshAsset.indices.size());
				subMesh.indexCount = (uint32_t)gltf.accessors[p.indicesAccessor.value()].count;
				const std::size_t firstVertex = meshAsset.vertices.size();

				// load indexes
				{
					fastgltf::Accessor& indexaccessor = gltf.accessors[p.indicesAccessor.value()];
					meshAsset.indices.reserve(meshAsset.indices.size() + indexaccessor.count);

					fastgltf::iterateAccessor<std::uint32_t>(gltf, indexaccessor,
						[&](std::uint32_t idx) {
							meshAsset.indices.push_back(idx + firstVertex);
						});
				}

				// load vertex positions
				{
					fastgltf::Accessor& posAccessor = gltf.accessors[p.findAttribute("POSITION")->second];
					meshAsset.vertices.resize(meshAsset.vertices.size() + posAccessor.count);

					fastgltf::iterateAccessorWithIndex<glm::vec3>(gltf, posAccessor,
						[&](glm::vec3 v, size_t index) {
							Vertex newvtx{};
							newvtx.position = v;
							newvtx.normal = { 1, 0, 0 };
							newvtx.color = glm::vec4{ 1.f };
							newvtx.uv_x = 0;
							newvtx.uv_y = 0;
							newvtx.tangent = { 1.f, 0.f, 0.f, 0.f };
							meshAsset.vertices[firstVertex + index] = newvtx;
						});
				}

				// load vertex normals
				auto normals = p.findAttribute("NORMAL");
				if (normals != p.attributes.end()) {

					fastgltf::iterateAccessorWithIndex<glm::vec3>(gltf, gltf.accessors[(*normals).second],
						[&](glm::vec3 v, size_t index) {
							meshAsset.vertices[firstVertex + index].normal = v;
						});
				}

				// load UVs
				auto uv = p.findAttribute("TEXCOORD_0");
				if (uv != p.attributes.end()) {

					fastgltf::iterateAccessorWithIndex<glm::vec2>(gltf, gltf.accessors[(*uv).second],
						[&](glm::vec2 v, size_t index) {
							meshAsset.vertices[firstVertex + index].uv_x = v.x;
							meshAsset.vertices[firstVertex + index].uv_y = v.y;
						});
				}

				// load vertex colors
				auto colors = p.findAttribute("COLOR_0");
				if (colors != p.attributes.end()) {

					fastgltf::iterateAccessorWithIndex<glm::vec4>(gltf, gltf.accessors[(*colors).second],
						[&](glm::vec4 v, size_t index) {
							meshAsset.vertices[firstVertex + index].color = v;
						});
				}

				// load tangent
				auto tangent = p.findAttribute("TANGENT");
				if (tangent != p.attributes.end()) {
					fastgltf::iterateAccessorWithIndex<glm::vec4>(gltf, gltf.accessors[(*tangent).second],
						[&](glm::vec4 v, size_t index) {
							meshAsset.vertices[firstVertex + index].tangent = v;
						});
				}

				// load index for material
				subMesh.materialIndex = p.materialIndex.has_value() ? static_cast<u32>(p.materialIndex.value()) : InvalidIndex;

				//loop the vertices of this surface, find min/max bounds
				glm::vec3 minpos = meshAsset.vertices[firstVertex].position;
				glm::vec3 maxpos = meshAsset.vertices[firstVertex].position;
				for (std::size_t i = firstVertex; i < meshAsset.vertices.size(); i++) {
					minpos = glm::min(minpos, meshAsset.vertices[i].position);
					maxpos = glm::max(maxpos, meshAsset.vertices[i].position);
				}

				// TODO::separate bounds culculation
				// calculate origin and extents from the min/max, use extent lenght for radius
				subMesh.bounds.origin = (maxpos + minpos) / 2.f;
				subMesh.bounds.extents = (maxpos - minpos) / 2.f;
				subMesh.bounds.sphereRadius = glm::length(subMesh.bounds.extents);

				meshAsset.subMeshes.push_back(subMesh);
			}

			modelAsset.meshes.push_back(meshAsset);
		}

		modelAsset.nodes.reserve(gltf.nodes.size());
		for (const fastgltf::Node& node : gltf.nodes) {
			NodeAsset nodeAsset{};

			nodeAsset.name = node.name.empty() ? "UnnamedNode" : std::string(node.name);
			nodeAsset.localTransform = glm::mat4{ 1.0f };

			if (node.meshIndex.has_value()) {
				nodeAsset.meshIndex = static_cast<u32>(node.meshIndex.value());
			}

			nodeAsset.children.reserve(node.children.size());

			for (std::size_t childIndex : node.children) {
				nodeAsset.children.push_back(static_cast<u32>(childIndex));
			}

			std::visit(
				fastgltf::visitor{
					[&](const fastgltf::Node::TransformMatrix & matrix)
					{
						std::memcpy(&nodeAsset.localTransform, matrix.data(), sizeof(glm::mat4));
					},
					[&](const fastgltf::Node::TRS& transform)
					{
						const glm::vec3 translation{
							static_cast<f32>(transform.translation[0]),
							static_cast<f32>(transform.translation[1]),
							static_cast<f32>(transform.translation[2])
						};

						const glm::quat rotation{
							static_cast<f32>(transform.rotation[3]),
							static_cast<f32>(transform.rotation[0]),
							static_cast<f32>(transform.rotation[1]),
							static_cast<f32>(transform.rotation[2])
						};

						const glm::vec3 scale{
							static_cast<f32>(transform.scale[0]),
							static_cast<f32>(transform.scale[1]),
							static_cast<f32>(transform.scale[2])
						};

						const glm::mat4 tm = glm::translate(glm::mat4{ 1.f }, translation);
						const glm::mat4 rm = glm::toMat4(rotation);
						const glm::mat4 sm = glm::scale(glm::mat4{ 1.f }, scale);

						nodeAsset.localTransform = tm * rm * sm;
					}
				},
				node.transform
			);

			modelAsset.nodes.push_back(nodeAsset);
		}

		std::vector<bool> hasParent(
			modelAsset.nodes.size(),
			false
		);

		for (const NodeAsset& node : modelAsset.nodes) {
			for (u32 childIndex : node.children) {
				if (childIndex < hasParent.size()) {
					hasParent[childIndex] = true;
				}
			}
		}

		for (u32 nodeIndex = 0; nodeIndex < static_cast<u32>(modelAsset.nodes.size()); ++nodeIndex) {
			if (!hasParent[nodeIndex]) {
				modelAsset.rootNodes.push_back(nodeIndex);
			}
		}

		std::cout
			<< "Model: "
			<< modelAsset.name
			<< '\n';

		std::cout
			<< "Meshes: "
			<< modelAsset.meshes.size()
			<< '\n';

		std::cout
			<< "Nodes: "
			<< modelAsset.nodes.size()
			<< '\n';

		std::cout
			<< "Root nodes: "
			<< modelAsset.rootNodes.size()
			<< '\n';

		for (const MeshAsset& mesh :
			modelAsset.meshes)
		{
			std::cout
				<< "Mesh: "
				<< mesh.name
				<< ", vertices="
				<< mesh.vertices.size()
				<< ", indices="
				<< mesh.indices.size()
				<< ", subMeshes="
				<< mesh.subMeshes.size()
				<< '\n';

			for (const SubMeshAsset& subMesh :
				mesh.subMeshes)
			{
				std::cout
					<< "  firstIndex="
					<< subMesh.firstIndex
					<< ", indexCount="
					<< subMesh.indexCount
					<< '\n';
			}
		}

		return modelAsset;
	}

	std::optional<ImageAsset> AssetLoader::LoadImageAsset(fastgltf::Asset& gltf, fastgltf::Image& image, const std::filesystem::path& path) const
	{
		std::optional<ImageAsset> imageAsset{};

		const std::string imageName = image.name.empty() ? "UnnamedImage" : std::string(image.name);

		// check image type
		std::visit(
			fastgltf::visitor
			{
				[](auto&) {
					// unsupported source
				},

				// external image file
				[&](fastgltf::sources::URI& source) 
				{
					const std::string relativePath(source.uri.path().begin(), source.uri.path().end());
					const std::filesystem::path fullPath = (path.parent_path() / relativePath).lexically_normal();

					imageAsset = DecodeImageFile(fullPath, imageName);
				},

				// bytes written on memory
				[&](fastgltf::sources::Vector& source) 
				{
					imageAsset = DecodeImageMemory(source.bytes.data(), source.bytes.size(), imageName);
				},

				// the buffer in the part of glb file
				[&](fastgltf::sources::BufferView& source) 
				{
					const fastgltf::BufferView& bufferView = gltf.bufferViews[source.bufferViewIndex];
					fastgltf::Buffer& buffer = gltf.buffers[bufferView.bufferIndex];

					std::visit(
						fastgltf::visitor{
							[](auto&) {

							},
							[&](fastgltf::sources::Vector& vector)
							{	
								const std::byte* encodedData = reinterpret_cast<const std::byte*>(vector.bytes.data()) + bufferView.byteOffset;
								imageAsset = DecodeImageMemory(encodedData, bufferView.byteLength, imageName);
							}
						},
						buffer.data
					);
				},
			},
			image.data
		);
		return imageAsset;
	}

	std::optional<ImageAsset> AssetLoader::DecodeImageMemory(const void* encodedData, std::size_t encodedSize, std::string name) const
	{
		int width = 0;
		int height = 0;
		int sourceChannels = 0;

		stbi_uc* decodedData = stbi_load_from_memory(static_cast<const stbi_uc*>(encodedData), static_cast<int>(encodedSize), &width, &height, &sourceChannels, STBI_rgb_alpha);

		ImageAsset result{};
		result.name = std::move(name);
		result.width = static_cast<u32>(width);
		result.height = static_cast<u32>(height);
		// I call stbi_load with STBI_rgb_alpha so output is always 4channel
		result.channels = 4;

		std::size_t byteCount = static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * result.channels;
		result.pixels.resize(byteCount);

		std::memcpy(result.pixels.data(), decodedData, byteCount);

		stbi_image_free(decodedData);

		return result;
	}

	std::optional<ImageAsset> AssetLoader::DecodeImageFile(const std::filesystem::path& path, std::string name) const
	{
		int width = 0;
		int height = 0;
		int sourceChannels = 0;

		stbi_uc* decodedData = stbi_load(path.string().c_str(), &width, &height, &sourceChannels, STBI_rgb_alpha);

		ImageAsset result{};
		result.name = std::move(name);
		result.width = static_cast<u32>(width);
		result.height = static_cast<u32>(height);
		// I call stbi_load with STBI_rgb_alpha so output is always 4channel
		result.channels = 4;

		std::size_t byteCount = static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * result.channels;
		result.pixels.resize(byteCount);

		std::memcpy(result.pixels.data(), decodedData, byteCount);

		stbi_image_free(decodedData);

		return result;
	}

	// gltf using the numbers and properties from OpenGL, which do not match the vulkan ones, we need some conversion function
	VkFilter AssetLoader::ExtractFilter(const fastgltf::Filter filter) const
	{
		switch (filter) {
			// nearest samplers
			case fastgltf::Filter::Nearest:
			case fastgltf::Filter::NearestMipMapNearest:
			case fastgltf::Filter::NearestMipMapLinear:
				return VK_FILTER_NEAREST;

			// linear samplers
			case fastgltf::Filter::Linear:
			case fastgltf::Filter::LinearMipMapNearest:
			case fastgltf::Filter::LinearMipMapLinear:
			default:
				return VK_FILTER_LINEAR;
		}
	}

	VkSamplerMipmapMode AssetLoader::ExtractMipmapMode(const fastgltf::Filter filter) const
	{
		switch (filter) {
		case fastgltf::Filter::NearestMipMapNearest:
		case fastgltf::Filter::LinearMipMapNearest:
			return VK_SAMPLER_MIPMAP_MODE_NEAREST;

		case fastgltf::Filter::NearestMipMapLinear:
		case fastgltf::Filter::LinearMipMapLinear:
		default:
			return VK_SAMPLER_MIPMAP_MODE_LINEAR;
		}
	}
}