#include "AssetManager.h"

namespace Third
{
	Handle<ModelAsset> AssetManager::LoadModel(const std::filesystem::path& path, ShadingType type)
	{
		ModelAsset asset = m_loader.LoadModel(path, type);

		m_models.push_back(std::move(asset));

		Handle<ModelAsset> handle{};
		handle.index = static_cast<u32>(m_models.size() - 1);

		return handle;
	}

	const ModelAsset* AssetManager::GetModel(Handle<ModelAsset> handle) const
	{
		if (!handle.IsValid() || handle.index >= m_models.size()) {
			return nullptr;
		}

		return &m_models[handle.index];
	}

	void AssetManager::Cleanup()
	{
		m_models.clear();
	}
}