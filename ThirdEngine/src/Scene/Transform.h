#pragma once

#include "Core/Handle.h"
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>

namespace Third
{
	struct Entity;

	struct TransformComponent
	{
		glm::vec3 position{ 0.0f };
		glm::quat rotation{ 1.0f, 0.0f, 0.0f, 0.0f };
		glm::vec3 scale{ 1.0f };

		glm::mat4 localTransform{ 1.0f };
		glm::mat4 worldTransform{ 1.0f };

		Handle<Entity> parent{};
		std::vector<Handle<Entity>> children;

		void UpdateLocalMatrix()
		{
			glm::mat4 T = glm::translate(glm::mat4(1.0f), position);
			glm::mat4 R = glm::mat4_cast(rotation);
			glm::mat4 S = glm::scale(glm::mat4(1.0f), scale);
			localTransform = T * R * S;
		}
	};
}