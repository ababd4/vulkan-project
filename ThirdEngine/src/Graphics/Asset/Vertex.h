#pragma once

#include <glm/glm.hpp>

namespace Third
{
	struct Vertex {
		glm::vec3 position;
		float uv_x;
		glm::vec3 normal;
		float uv_y;
		glm::vec4 color;
		glm::vec4 tangent;
	};
}