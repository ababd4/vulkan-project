#pragma once

#include "Graphics/Backend/Vulkan/VkContext.h"
#include "Graphics/Backend/Vulkan/Uploader.h"
#include "Graphics/Render/Renderer.h"
#include "Graphics/Render/RenderSystem.h"
#include "Graphics/Resource/ResourceManager.h"
#include "Graphics/Asset/AssetManager.h"
#include "Input/Input.h"
#include "Game/EscapeGame.h"
#include "Game/Fnaf.h"
//#include "Graphics/Asset/AssetManager.h"
//#include "Scene/Scene.h"
//#include "UI/ImGuiLayer.h"
#include "Window/Window.h"

namespace Third
{
	class ThirdEngine
	{
	public:

		void Init();
		void Run();
		void Cleanup();

	private:

		bool stopRendering = false;

		Window m_renderWindow;
		VulkanContext m_vulkanContext;
		Uploader m_uploader;
		AssetManager m_assetManager;
		ResourceManager m_resourceManager;
		RenderSystem m_renderSystem;
		Renderer m_renderer;
		Scene m_scene;

		// Material System
		MaterialSystem pbr;
		MaterialSystem phong;

		// Input
		Input m_input;

		// Game
		Fnaf m_game;

		void InitMaterialSystems();
		void InitModels();
		Handle<ModelResource> LoadModel(const std::filesystem::path& path, ShadingType type);

		//AssetManager m_AssetManager;
		//Renderer m_renderer;
		//Scene m_scene;
		//ImGuiLayer m_imGuiLayer;
		//EngineStats m_stats = {};
	};
}

