#pragma once

#include "Core/Types.h"
#include "Core/Handle.h"
#include "Scene/Scene.h"
#include "Game/Game.h"
#include "Input/Input.h"

#include <glm/glm.hpp>
#include <array>

namespace Third
{
	struct FnafModels 
	{
		Handle<ModelResource> floor;
		Handle<ModelResource> leftDoor;
		Handle<ModelResource> rightDoor;
		Handle<ModelResource> enemy;
	};

	struct CamPoint
	{
		const char* name;
		glm::vec3 position;
		f32 yaw;
		f32 pitch;
	};

	class Fnaf
	{
	public:
		void Init(Scene& scene, const FnafModels& models);
		void Update(f32 dt, Scene& scene, const Input& input);


	private:
		Handle<Entity> m_floor{};
		Handle<Entity> m_leftDoor{};
		Handle<Entity> m_rightDoor{};
		Handle<Entity> m_enemy{};

		std::array<CamPoint, 3> m_camPoints = { {
			{ "Office",{ 0.0f, 3.0f,  8.0f },  0.0f, 0.0f },
			{ "CAM_01",{ -8.0f, 6.0f, -2.0f }, -0.4f, 0.6f },
			{ "CAM_02",{ 8.0f, 6.0f, -2.0f }, -0.4f, -0.6f }
		} };

		bool m_isCameraMode = false;
		u32 m_currentCam = 1;

		GameState m_state = GameState::Playing;
		f32 m_survivalTime = 0.0f;

		void Reset(Scene& scene);
	};
}