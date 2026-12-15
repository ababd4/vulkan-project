#pragma once

#include "Scene/Entity.h"
#include "Camera/Camera.h"
#include "Input/Input.h"
#include <SDL/SDL_events.h>
#include <vector>

namespace Third
{
	enum SceneState : u8
	{
		DEV = 0,
		GAME,
		Count // use for cycle
	};

	class Scene
	{
	public:

		void Init();
		void Update(f32 dt, const Input& input);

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

		Camera& GetCamera();
		const Camera& GetCamera() const;

	private:
		std::vector<Entity> m_entities;
		// to reuse freed slot, memory freed index
		std::vector<u32> m_freeIndices;

		SceneState m_state = SceneState::DEV;
		Camera m_devCamera;
		Camera m_gameCamera;

		void UpdateTransformHierarchy(Handle<Entity> entityHandle, const glm::mat4& parentWorldTransform);
		bool IsDescendant(Handle<Entity> potentialDescendant, Handle<Entity> ancestor) const;
		void CycleState();
	};
}