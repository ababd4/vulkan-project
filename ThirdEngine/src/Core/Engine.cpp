#include "Engine.h"

#include "Core/Config.h"

#include <chrono>
#include <thread>
#include <iostream>

namespace Third
{
	void ThirdEngine::Init()
	{
		m_renderWindow.Init();
		m_vulkanContext.Init(&m_renderWindow);
		m_uploader.Init(&m_vulkanContext);
		m_renderer.Init(&m_vulkanContext, &m_renderWindow);
		m_resourceManager.Init(&m_vulkanContext, &m_uploader);
		m_scene.Init();
		
		InitMaterialSystems();
		InitModels();
	}

	void ThirdEngine::Run()
	{
		SDL_Event e;
		bool bQuit = false;
		auto lastTime = std::chrono::steady_clock::now();

		while (!bQuit) {
			// clock
			auto now = std::chrono::steady_clock::now();
			f32 dt = std::chrono::duration<f32>(now - lastTime).count();
			lastTime = now;
			//if (dt > 0.05f) {
			//	dt = 0.05f; // prevent warp
			//}

			// Detect SDL Events
			while (SDL_PollEvent(&e) != 0) {
				if (e.type == SDL_QUIT) {
					bQuit = true;
				}

				if (e.type == SDL_KEYDOWN) {
					if (e.key.keysym.sym == SDLK_ESCAPE) { // ESCAPE : exit engine
						bQuit = true;
					}
				}

				if (e.type == SDL_WINDOWEVENT) {
					if (e.window.event == SDL_WINDOWEVENT_MINIMIZED) {
						stopRendering = true;
					} 				if (e.window.event == SDL_WINDOWEVENT_RESTORED) {
						stopRendering = false;
					}
				}

				m_scene.HandleSDLEvents(e);
				//m_imGuiLayer.HandleEvent(&e);
			}

			// don't draw if the window is minimized
			if (stopRendering) {
				std::this_thread::sleep_for(std::chrono::milliseconds(100));
				continue;
			}

			m_scene.Update(dt);
			RenderData data = m_renderSystem.BuildRenderData(m_scene, m_resourceManager, ((float)m_renderWindow.GetWindowExtent().width / (float)m_renderWindow.GetWindowExtent().height));
			m_renderer.Render(data);

			// get clock again and compare with start clock
			//auto end = std::chrono::system_clock::now();
			//auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
			//m_stats.frameTime = elapsed.count() / 1000.f;
			//m_stats.fps = 1000.0f / m_stats.frameTime;
		}
	}

	void ThirdEngine::Cleanup()
	{
		vkDeviceWaitIdle(m_vulkanContext.GetDevice());

		pbr.Cleanup();
		phong.Cleanup();

		m_resourceManager.Cleanup();
		m_renderer.Cleanup();
		m_uploader.Cleanup();
		m_vulkanContext.Cleanup();
		m_renderWindow.Cleanup();
	}

	void ThirdEngine::InitModels()
	{
		// load model
		Handle<ModelResource> caseModel = LoadModel("res/models/floor.glb", ShadingType::PBR);
		Handle<ModelResource> teapotModel = LoadModel("res/models/utah_teapot.glb", ShadingType::PBR);
		Handle<ModelResource> cubeModel = LoadModel("res/models/cube.glb", ShadingType::PBR);

		// apply to scene
		Handle<Entity> caseEntity = m_scene.CreateEntity("floor");
		if (Entity* e = m_scene.GetEntity(caseEntity)) {
			e->model = caseModel;
			e->transform.position = { 0.0f, 0.0f, 0.0f };
		}

		Handle<Entity> teapot1 = m_scene.CreateEntity("Teapot_1");
		if (Entity* e = m_scene.GetEntity(teapot1)) {
			e->model = teapotModel;
			e->transform.position = { 10.0f, 2.f, 10.0f };
			e->transform.scale = { 2.f, 2.f, 2.f };
		}

		Handle<Entity> cube1 = m_scene.CreateEntity("cube");
		if (Entity* e = m_scene.GetEntity(cube1)) {
			e->model = cubeModel;
			e->transform.position = { 0.0f, 2.f, 0.0f };
		}
	}

	Handle<ModelResource> ThirdEngine::LoadModel(const std::filesystem::path& path, ShadingType type)
	{
		// load asset
		Handle<ModelAsset> assetHandle = m_assetManager.LoadModel(path, type);
		const ModelAsset* asset = m_assetManager.GetModel(assetHandle);

		// I create handle vector to hold the index in asset
		std::vector<Handle<TextureResource>> textureHandles;
		std::vector<Handle<MaterialResource>> materialHandles;

		// texture
		for (const TextureAsset textureAsset : asset->textures) {
			const Handle<TextureResource> textureResource = m_resourceManager.CreateTexture(asset->images[textureAsset.imageIndex], asset->samplers[textureAsset.samplerIndex], textureAsset.colorSpace);
			textureHandles.push_back(textureResource);
		}

		// material
		materialHandles.reserve(asset->materials.size());
		Handle<MaterialResource> defaultMaterial;
		for (const MaterialAsset materialAsset : asset->materials) {
			auto materialResource = std::make_unique<MaterialResource>();

			switch (materialAsset.type) {
			case ShadingType::PBR:
				std::cout << "Building PBR material\n";

				materialResource = pbr.BuildMaterial(materialAsset, textureHandles, m_resourceManager);
				defaultMaterial = pbr.GetDefaultMaterial();
				break;
			case ShadingType::Phong:
				std::cout << "Building Phong material\n";

				materialResource = phong.BuildMaterial(materialAsset, textureHandles, m_resourceManager);
				defaultMaterial = pbr.GetDefaultMaterial();
				break;
			}

			const Handle<MaterialResource> materialHandle = m_resourceManager.RegisterMaterial(std::move(materialResource));
			materialHandles.push_back(materialHandle);
		}

		// create resource from asset
		Handle<ModelResource> resourceHandle = m_resourceManager.CreateModel(*asset, materialHandles, defaultMaterial);

		std::size_t nodeMeshCount = 0;
		std::size_t childCount = 0;

		for (const ModelNodeResource& node : m_resourceManager.GetModel(resourceHandle)->nodes) {
			if (node.meshIndex != InvalidIndex) {
				++nodeMeshCount;
			}

			childCount += node.children.size();
		}

		return resourceHandle;
	}

	void ThirdEngine::InitMaterialSystems()
	{
		phong.Init(
			&m_vulkanContext,
			MaterialPipelineDesc{
				.sceneDataDescriptorSetLayout = m_renderer.GetSceneDataDescriptorSetLayout(),
				.shadowDescriptorSetLayout = m_renderer.GetShadowDescriptorSetLayout(),
				.colorFormat = m_renderer.GetDrawImage().imageFormat,
				.depthFormat = m_renderer.GetDepthImage().imageFormat,
				.vertexShaderPath = "res/shaders/Phong.vert.spv",
				.fragmentShaderPath = "res/shaders/Phong.frag.spv"
			},
			m_resourceManager
		);
		pbr.Init(
			&m_vulkanContext,
			MaterialPipelineDesc{
				.sceneDataDescriptorSetLayout = m_renderer.GetSceneDataDescriptorSetLayout(),
				.shadowDescriptorSetLayout = m_renderer.GetShadowDescriptorSetLayout(),
				.colorFormat = m_renderer.GetDrawImage().imageFormat,
				.depthFormat = m_renderer.GetDepthImage().imageFormat,
				.vertexShaderPath = "res/shaders/PBR.vert.spv",
				.fragmentShaderPath = "res/shaders/PBR.frag.spv"
			},
			m_resourceManager
		);
	}
}
