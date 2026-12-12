#pragma once

#include "Core/Types.h"
#include "Core/Handle.h"
#include "Scene/Scene.h"
#include <SDL/SDL.h>

namespace Third
{
	enum GameState
	{
		Playing,
		GameOver
	};

	class EscapeGame 
	{
	public:
		void Init(Scene& scene, Handle<ModelResource> player, Handle<ModelResource> enemy);
		void Update(float dt, Scene& scene, SDL_Window* window);

	private:
		void Reset(Scene& scene);
		GameState m_state = GameState::Playing;
		f32 m_survivalTime = 0.0f;
		f32 m_score = 0.0f;

		Handle<Entity> m_player{};
		Handle<Entity> m_enemy{};
	};
}