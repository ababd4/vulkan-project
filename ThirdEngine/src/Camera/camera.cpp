#include "Camera.h"

#include <../vendor/include/glm/glm.hpp>
#include <../vendor/include/glm/gtx/transform.hpp>
#include <../vendor/include/glm/gtx/quaternion.hpp>

namespace Third
{
	void Camera::Init(glm::vec3 position, glm::vec3 velocity)
	{
		SetPosition(position);
		SetVelocity(velocity);
	}

	void Camera::Update(f32 dt, const Input& input)
	{
		// 1. Updates rotation by amount of movement
		const glm::vec2 mouseDelta = input.GetMouseDelta();
		const Third::f32 sensitivity = 0.005f;

		yaw += mouseDelta.x * sensitivity;
		pitch -= mouseDelta.y * sensitivity;

		// set limit to prevent inverting
		const Third::f32 maxPitch = glm::radians(89.0f);
		if (pitch > maxPitch) pitch = maxPitch;
		if (pitch < -maxPitch) pitch = -maxPitch;

		// 2. decide move direction by key inputs
		glm::vec3 moveDir{ 0.0f };
		if (input.IsDown(SDL_SCANCODE_W)) moveDir.z -= 1.0f;
		if (input.IsDown(SDL_SCANCODE_S)) moveDir.z += 1.0f;
		if (input.IsDown(SDL_SCANCODE_A)) moveDir.x -= 1.0f;
		if (input.IsDown(SDL_SCANCODE_D)) moveDir.x += 1.0f;
		if (input.IsDown(SDL_SCANCODE_E)) moveDir.y += 1.0f;
		if (input.IsDown(SDL_SCANCODE_Q)) moveDir.y -= 1.0f;

		if (glm::length(moveDir) > 0.0f) {
			const Third::f32 moveSpeed = 10.0f;
			glm::mat4 cameraRotation = GetRotationMatrix();
			glm::vec3 worldMove = glm::vec3(cameraRotation * glm::vec4(glm::normalize(moveDir), 0.0f));
			m_position += worldMove * moveSpeed * dt;
		}
	}

	glm::mat4 Camera::GetViewMatrix() const
	{
		// to create a correct model view, we need to move the world in opposite
		// direction to the camera
		//  so we will create the camera model matrix and invert
		glm::mat4 cameraTranslation = glm::translate(glm::mat4(1.f), m_position);
		glm::mat4 cameraRotation = GetRotationMatrix();
		return glm::inverse(cameraTranslation * cameraRotation);
	}

	glm::mat4 Camera::GetProjectionMatrix(f32 aspect) const
	{
		glm::mat4 proj = glm::perspective(glm::radians(fov), aspect, nearPlane, farPlane);
		proj[1][1] *= -1;

		return proj;
	}

	glm::mat4 Camera::GetRotationMatrix() const
	{
		// fairly typical FPS style camera. we join the pitch and yaw rotations into
		// the final rotation matrix

		glm::quat pitchRotation = glm::angleAxis(static_cast<float>(pitch), glm::vec3{ 1.f, 0.f, 0.f });
		glm::quat yawRotation = glm::angleAxis(yaw, glm::vec3{ 0.f, -1.f, 0.f });

		return glm::toMat4(yawRotation) * glm::toMat4(pitchRotation);
	}
}
