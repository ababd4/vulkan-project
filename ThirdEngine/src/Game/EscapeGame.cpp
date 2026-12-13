#include "EscapeGame.h"

#include <cstdio>

namespace Third
{
	void EscapeGame::Init(Scene& scene, Handle<ModelResource> player, Handle<ModelResource> enemy)
	{
		m_player = scene.CreateEntity("Player_Cube");
		if (Entity* e = scene.GetEntity(m_player)) {
			e->model = player;
			e->transform.position = { 0.0f, 2.f, 0.0f };
		}

		m_enemy = scene.CreateEntity("Enemy_Teapot");
		if (Entity* e = scene.GetEntity(m_enemy)) {
			e->model = enemy;
			e->transform.position = { 10.0f, 2.f, 10.0f };
			e->transform.scale = { 2.f, 2.f, 2.f };
		}

		Reset(scene);
	}

	void EscapeGame::Update(float dt, Scene& scene, SDL_Window* window)
	{
		const Uint8* keys = SDL_GetKeyboardState(nullptr);

		if (m_state == GameState::GameOver) {
			if (keys[SDL_SCANCODE_R]) {
				Reset(scene);
			}
			return;
		}

		m_survivalTime += dt;

		Entity* player = scene.GetEntity(m_player);
		Entity* enemy = scene.GetEntity(m_enemy);
		if (!player || !enemy) {
			return;
		}

		// player movement
		glm::vec3 moveDir{ 0.0f };
		if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT])  moveDir.x -= 1.0f;
		if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) moveDir.x += 1.0f;
		if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP])    moveDir.z -= 1.0f;
		if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN])  moveDir.z += 1.0f;

		if (glm::length(moveDir) > 0.0f) {
			const f32 playerSpeed = 12.0f;
			player->transform.position += glm::normalize(moveDir) * playerSpeed * dt;
		}

		// enemy tracking
		glm::vec3 toPlayer = player->transform.position - enemy->transform.position;
		if (glm::length(toPlayer) > 0.001f) {
			const f32 enemySpeed = 4.0f + m_survivalTime * 0.3f;
			enemy->transform.position += glm::normalize(toPlayer) * enemySpeed * dt;
		}

		// collision check
		if (glm::distance(player->transform.position, enemy->transform.position) <= 2.5f) {
			m_state = GameState::GameOver;
			char title[128];
			std::snprintf(title, sizeof(title), "Third Engine - GAME OVER | Time: %.2f s (Press R to Retry)", m_survivalTime);
			SDL_SetWindowTitle(window, title);
			return;
		}

		// show survival time
		char title[128];
		std::snprintf(title, sizeof(title), "Third Engine - Surviving: %.2f s", m_survivalTime);
		SDL_SetWindowTitle(window, title);
	}

	void EscapeGame::Reset(Scene& scene)
	{
		m_state = GameState::Playing;
		m_survivalTime = 0.0f;

		if (Entity* player = scene.GetEntity(m_player)) {
			player->transform.position = { 0.0f, 2.0f, 0.0f };
		}
		if (Entity* enemy = scene.GetEntity(m_enemy)) {
			enemy->transform.position = { 10.0f, 2.f, 10.0f };
		}
	}
}