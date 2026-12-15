#pragma once

#include "Core/Types.h"
#include <SDL/SDL.h>
#include <glm/glm.hpp>
#include <array>

namespace Third
{
	class Input
	{
	public:
		void BeginFrame();
		void ProcessMouseEvent(const SDL_Event& e);
		glm::vec2 GetMouseDelta() const;
		void UpdateKeyboard();
		bool IsDown(SDL_Scancode key) const;
		bool IsPressed(SDL_Scancode key) const;
		bool IsReleased(SDL_Scancode key) const;

	private:
		glm::vec2 m_mouseDelta{ 0.0f };

		std::array<u8, SDL_NUM_SCANCODES> m_current{};
		std::array<u8, SDL_NUM_SCANCODES> m_previous{};
	};
}