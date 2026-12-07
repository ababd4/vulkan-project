#pragma once

#include "Core/Handle.h"
#include "Graphics/Asset/AssetLoader.h"
#include "Graphics/Asset/ModelAsset.h"

#include <filesystem>
#include <vector>

namespace Third
{
	class AssetManager
	{

	public:
		Handle<ModelAsset> LoadModel(const std::filesystem::path& path, ShadingType type);
		const ModelAsset* GetModel(Handle<ModelAsset> handle) const;

		void Cleanup();

	private:
		AssetLoader m_loader;
		std::vector<ModelAsset> m_models;

	};
}