#pragma once

#include "Graphics/Render/RenderData.h"
#include "Graphics/Render/ShaderStructs.h"
#include "Graphics/Resource/ResourceManager.h"
#include "Scene/Scene.h"

namespace Third
{


	class RenderSystem
	{
	public:
		RenderData BuildRenderData(const Scene& scene, const ResourceManager& rm, float aspect);

	private:
		GPUSceneData BuildGPUSceneData(const Scene& scene, float aspect);

	};
}