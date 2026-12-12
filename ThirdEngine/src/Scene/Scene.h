#pragma once

#include "Scene/Entity.h"
#include "Camera/Camera.h"
#include <SDL/SDL_events.h>
#include <vector>

namespace Third
{
	enum GameState
	{
		Title,
		Playing,
		GameOver
	};

	class Scene
	{
	public:

		void Init();
		void Update();
		void HandleSDLEvents(const SDL_Event& e);

		// Entity management
		Handle<Entity> CreateEntity(const std::string& name = "Unnamed Entity");
		void DestroyEntity(Handle<Entity> handle);
		Entity* GetEntity(Handle<Entity> handle);
		const Entity* GetEntity(Handle<Entity> handle) const;
		bool IsEntityValid(Handle<Entity> handle) const;

		void SetParent(Handle<Entity> child, Handle<Entity> parent);

		const std::vector<Entity>& GetEntities() const {
			return m_entities;
		}

		const Camera& GetCamera() const {
			return mainCamera;
		}

	private:
		std::vector<Entity> m_entities;
		// to reuse freed slot, memory freed index
		std::vector<u32> m_freeIndices;

		Camera mainCamera;
		GameState m_gameState = GameState::Playing;

		void UpdateTransformHierarchy(Handle<Entity> entityHandle, const glm::mat4& parentWorldTransform);
		bool IsDescendant(Handle<Entity> potentialDescendant, Handle<Entity> ancestor) const;
	};
}