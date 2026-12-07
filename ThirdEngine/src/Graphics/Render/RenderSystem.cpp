#include "RenderSystem.h"

#include "Graphics/Resource/ModelResource.h"
#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>

#include <iostream>

namespace Third
{
	RenderData RenderSystem::BuildRenderData(const Scene& scene, const ResourceManager& rm, float aspect)
	{
		RenderData data;

		data.sceneData = BuildGPUSceneData(scene, aspect);

		for (const auto& entity : scene.GetEntities())
		{
			if (!entity.isActive || !entity.model.IsValid()) {
				continue;
			}

			const ModelResource* model = rm.GetModel(entity.model);
			if (model == nullptr) {
				continue;
			}

			std::function<void(u32, const glm::mat4&)> processNode;

			processNode = [&](u32 nodeIndex, const glm::mat4& parentTransform) {
				const ModelNodeResource& node = model->nodes[nodeIndex];

				const glm::mat4 worldTransform = parentTransform * node.localTransform;

				if (node.meshIndex != InvalidIndex && node.meshIndex < model->meshes.size()) {
					const Handle<MeshResource> meshHandle = model->meshes[node.meshIndex];
					const MeshResource* mesh = rm.GetMesh(meshHandle);

					if (mesh != nullptr) {
						for (const auto& subMesh : mesh->subMeshes) {
							RenderItem item;

							item.transform = worldTransform;
							item.material = rm.GetMaterial(subMesh.materialHandle);

							item.indexBuffer = mesh->meshBuffers.indexBuffer.buffer;
							item.vertexBufferAddress = mesh->meshBuffers.vertexBufferAddress;

							item.firstIndex = subMesh.firstIndex;
							item.indexCount = subMesh.indexCount;
							item.bounds = subMesh.bounds;

							data.opaqueDraws.push_back(std::move(item));
						}
					}
				}
				
				for (u32 childIndex : node.children) {
					processNode(childIndex, worldTransform);
				}
			};
			

			for (u32 rootNodeIndex : model->rootNodes) {
				processNode(rootNodeIndex, entity.transform.worldTransform);
			}
		}

		// TODO: sort draws


		return data;
	}

	GPUSceneData RenderSystem::BuildGPUSceneData(const Scene& scene, float aspect)
	{
		GPUSceneData data;

		// change direction
		float time = SDL_GetTicks() * 0.001f;
		float angle = time * 0.5f;

		// create gpu scene data from scene
		data.view = scene.GetCamera().GetViewMatrix();
		data.proj = scene.GetCamera().GetProjectionMatrix(aspect);
		data.viewproj = data.proj * data.view;

		data.cameraPos = glm::vec4(scene.GetCamera().GetPosition(), 1.0);

		data.sunlightColor = { 1.f, 0.58f, 0.3f, 1.f };
		data.sunlightDirection = { cos(angle), -1.f, sin(angle), 1.f};
		//data.sunlightDirection = glm::vec4{ glm::normalize(glm::vec3(-1.f, -0.22f, 0.35f)), 4.f };
		data.ambientColor = { 0.025f, 0.04f, 0.07f, 1.f };

		// lightView for shadow mapping
		glm::vec3 sceneCenter = glm::vec3(0.f, 0.f, 0.f);
		glm::vec3 lightDirection = glm::normalize(glm::vec3(data.sunlightDirection));
		float lightDistance = 100.f;
		glm::vec3 lightPosition = sceneCenter - lightDirection * lightDistance;
		glm::vec3 lightUp = glm::vec3(0.f, 0.f, 1.f);
		glm::mat4 lightView = glm::lookAt(lightPosition, sceneCenter, lightUp);

		float shadowHalfWidth = 30.f;
		float shadowHalfHeight = 30.f;

		float shadowNear = 10.f;
		float shadowFar = 120.F;

		glm::mat4 lightProjection = glm::ortho(
			-shadowHalfWidth,
			shadowHalfWidth,
			-shadowHalfHeight,
			shadowHalfHeight,
			shadowNear,
			shadowFar
		);
		lightProjection[1][1] *= -1.f;

		data.lightViewProj = lightProjection * lightView;

		return data;
	}
}