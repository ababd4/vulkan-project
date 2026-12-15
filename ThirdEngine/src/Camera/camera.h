#pragma once

#include <glm/glm.hpp>
#include <../../vendor/include/SDL/SDL_events.h>
#include "Core/Types.h"
#include "Input/Input.h"

namespace Third
{
	class Camera {

	public:

		void Init(glm::vec3 position, glm::vec3 velocity);

		void SetPosition(glm::vec3 position) { m_position = position; }
		void SetVelocity(glm::vec3 velocity) { m_velocity = velocity; }
		void SetRotation(f32 pitch, f32 yaw) { pitch = pitch; yaw = yaw; }

		glm::mat4 GetViewMatrix() const;
		glm::mat4 GetProjectionMatrix(f32 aspect) const;
		glm::mat4 GetRotationMatrix() const;
		glm::vec3 GetPosition() const { return m_position; }

		void Update(f32 dt, const Input& input);

	private:
		glm::vec3 m_velocity;
		glm::vec3 m_position;

		// projection
		f32 fov = 70;
		f32 nearPlane = 0.1f;
		f32 farPlane = 1000.0f;

		// vertical rotation
		f32 pitch{ 0.f };
		// horizontal rotation
		f32 yaw{ 0.f };
	};
}
