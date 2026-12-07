#pragma once

#include <glm/glm.hpp>

namespace Third
{
	struct Bounds {
		glm::vec3 origin;
		float sphereRadius;
		glm::vec3 extents;
	};
}