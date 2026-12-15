#include "Scene.h"

#include <iostream>

namespace Third
{
	void Scene::Init()
	{
		m_devCamera.Init(glm::vec3(0.f, 0.f, 0.f), glm::vec3(0.f, 0.f, 0.f));
		m_gameCamera.Init(glm::vec3(0.f, 15.f, 15.f), glm::vec3(0.f, 0.f, 0.f));
	}

	void Scene::Update(f32 dt, const Input& input)
	{
		if (input.IsPressed(SDL_SCANCODE_F1)) {
			CycleState();
		}

		if (m_state == SceneState::DEV) {
			m_devCamera.Update(dt, input);
		}
		else if (m_state == SceneState::GAME) {
			m_gameCamera.Update(dt, input);
		}

		for (u32 i = 0; i < static_cast<u32>(m_entities.size()); ++i)
		{
			const Entity& entity = m_entities[i];
			if (!entity.isActive) {
				continue;
			}

			if (!entity.transform.parent.IsValid()) {
				Handle<Entity> rootHandle{ i, entity.generation };
				UpdateTransformHierarchy(rootHandle, glm::mat4(1.0f));
			}
		}
	}

	void Scene::CycleState()
	{
		const u8 current = static_cast<u8>(m_state);
		const u8 count = static_cast<u8>(SceneState::Count);
		m_state = static_cast<SceneState>((current + 1) % count);
		std::cout << static_cast<int>(current) << "->" << static_cast<int>(m_state) << std::endl;
	}

	Handle<Entity> Scene::CreateEntity(const std::string& name/*= "Unnamed Entity"*/)
	{
		u32 index = 0;

		// reuses the slot, if it was freed
		if (!m_freeIndices.empty()) {
			index = m_freeIndices.back();
			m_freeIndices.pop_back();
		}
		else {
			index = static_cast<u32>(m_entities.size());
			m_entities.emplace_back();
		}

		Entity& entity = m_entities[index];
		entity.name = name;
		entity.transform = TransformComponent{};
		entity.model = Handle<ModelResource>{};
		entity.isActive = true;

		return Handle<Entity>{ index, entity.generation };
	}

	void Scene::DestroyEntity(Handle<Entity> handle)
	{
		Entity* entity = GetEntity(handle);
		if (!entity) {
			return;
		}

		// removes this entity from the old parent's children list
		if (Entity* parent = GetEntity(entity->transform.parent)) {
			auto& siblings = parent->transform.children;
			siblings.erase(std::remove(siblings.begin(), siblings.end(), handle), siblings.end());
		}

		// removes child entity recursively
		std::vector<Handle<Entity>> childrenCopy = entity->transform.children;
		for (Handle<Entity> childHandle : childrenCopy) {
			DestroyEntity(childHandle);
		}

		// set inactive slot and return to free indices
		entity->isActive = false;
		entity->generation++;
		entity->model = Handle<ModelResource>{};
		entity->transform = TransformComponent{};

		m_freeIndices.push_back(handle.index);
	}

	Entity* Scene::GetEntity(Handle<Entity> handle)
	{
		if (!IsEntityValid(handle)) {
			return nullptr;
		}
		return &m_entities[handle.index];
	}

	const Entity* Scene::GetEntity(Handle<Entity> handle) const
	{
		if (!IsEntityValid(handle)) {
			return nullptr;
		}
		return &m_entities[handle.index];
	}

	bool Scene::IsEntityValid(Handle<Entity> handle) const
	{
		if (!handle.IsValid() || handle.index >= m_entities.size()) {
			return false;
		}
		const Entity& entity = m_entities[handle.index];
		return entity.isActive && (entity.generation == handle.generation);
	}

	void Scene::SetParent(Handle<Entity> childHandle, Handle<Entity> parentHandle)
	{
		Entity* child = GetEntity(childHandle);
		if (!child) {
			return;
		}

		// prevent self-pareting
		if (childHandle == parentHandle) {
			return;
		}

		// prevent circular dependency
		if (parentHandle.IsValid()) {
			if (!IsEntityValid(parentHandle) || IsDescendant(parentHandle, childHandle)) {
				return;
			}
		}
		
		// detach from the old parent if it exist
		if (Entity* oldParent = GetEntity(child->transform.parent)) {
			auto& siblings = oldParent->transform.children;
			siblings.erase(std::remove(siblings.begin(), siblings.end(), childHandle), siblings.end());
		}

		// set new parent
		child->transform.parent = parentHandle;

		if (Entity* newParent = GetEntity(parentHandle)) {
			newParent->transform.children.push_back(childHandle);
		}
	}

	void Scene::UpdateTransformHierarchy(Handle<Entity> handle, const glm::mat4& parentWorld)
	{
		Entity* entity = GetEntity(handle);
		if (!entity) {
			return;
		}

		entity->transform.UpdateLocalMatrix();
		entity->transform.worldTransform = parentWorld * entity->transform.localTransform;

		for (Handle<Entity> childHandle : entity->transform.children) {
			UpdateTransformHierarchy(childHandle, entity->transform.worldTransform);
		}
	}

	bool Scene::IsDescendant(Handle<Entity> potentialDescendant, Handle<Entity> ancestor) const
	{
		Handle<Entity> current = potentialDescendant;
		while (const Entity* entity = GetEntity(current)) {
			if (current == ancestor) {
				return true;
			}
			current = entity->transform.parent;
		}
		return false;
	}

	Camera& Scene::GetCamera()
	{
		switch (m_state) {
			case SceneState::DEV:
				return m_devCamera;
			case SceneState::GAME:
				return m_gameCamera;
		}
	}

	const Camera& Scene::GetCamera() const
	{
		switch (m_state) {
		case SceneState::DEV:
			return m_devCamera;
		case SceneState::GAME:
			return m_gameCamera;
		}
	}
}