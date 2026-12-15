#include "Input.h"

namespace Third
{
	void Input::BeginFrame()
	{
		m_mouseDelta = glm::vec2(0.0f);
	}

	void Input::ProcessMouseEvent(const SDL_Event& e)
	{
		if (e.type == SDL_MOUSEMOTION) {
			m_mouseDelta.x += static_cast<float>(e.motion.xrel);
			m_mouseDelta.y += static_cast<float>(e.motion.yrel);
		}
	}

	glm::vec2 Input::GetMouseDelta() const
	{
		return m_mouseDelta;
	}

	void Input::UpdateKeyboard()
	{
		m_previous = m_current;
		int numKeys = 0;
		const u8* state = SDL_GetKeyboardState(&numKeys);
		std::memcpy(m_current.data(), state, numKeys);
	}

	bool Input::IsDown(SDL_Scancode key) const
	{
		// returns true while the key is pressed
		return m_current[key] != 0;
	}

	bool Input::IsPressed(SDL_Scancode key) const
	{
		// returns true only for the first frame that the button is pressed
		return m_current[key] != 0 && m_previous[key] == 0;
	}

	bool Input::IsReleased(SDL_Scancode key) const
	{
		// returns true only for the first frame that the button is released
		return m_current[key] == 0 && m_previous[key] != 0;
	}
}