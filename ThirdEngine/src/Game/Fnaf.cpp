#include "Fnaf.h"

#include <iostream>

namespace Third
{
	void Fnaf::Init(Scene& scene, const FnafModels& models)
	{
		m_floor = scene.CreateEntity("Room");
		if (Entity* e = scene.GetEntity(m_floor)) {
			e->model = models.floor;
			e->transform.position = { 0.0f, 2.f, 0.0f };
		}

		m_leftDoor = scene.CreateEntity("Left_Door");
		if (Entity* e = scene.GetEntity(m_leftDoor)) {
			e->model = models.leftDoor;
			e->transform.position = { 0.0f, 2.f, 0.0f };
		}

		m_rightDoor = scene.CreateEntity("Right_Door");
		if (Entity* e = scene.GetEntity(m_rightDoor)) {
			e->model = models.rightDoor;
			e->transform.position = { 0.0f, 2.f, 0.0f };
		}

		m_enemy = scene.CreateEntity("Enemy_Teapot");
		if (Entity* e = scene.GetEntity(m_enemy)) {
			e->model = models.enemy;
			e->transform.position = { 10.0f, 2.f, 10.0f };
			e->transform.scale = { 2.f, 2.f, 2.f };
		}

		Reset(scene);
	}

	void Fnaf::Update(f32 dt, Scene& scene, const Input& input)
	{
		if (m_state == GameState::GameOver) {
			if (input.IsPressed(SDL_SCANCODE_R)) {
				Reset(scene);
			}
			return;
		}

		m_survivalTime += dt;

		if (input.IsPressed(SDL_SCANCODE_SPACE)) {
			m_isCameraMode = !m_isCameraMode;
		}

		if (m_isCameraMode) {
			if (input.IsPressed(SDL_SCANCODE_1)) m_currentCam = 1;
			if (input.IsPressed(SDL_SCANCODE_2)) m_currentCam = 2;
		} 

		Camera& cam = scene.GetCamera();
		const int viewIndex = m_isCameraMode ? m_currentCam : 0;
		cam.SetPosition(m_camPoints[viewIndex].position);
		cam.SetRotation(m_camPoints[viewIndex].pitch, m_camPoints[viewIndex].yaw);
	}

	void Fnaf::Reset(Scene& scene)
	{

	}
}