#pragma once

#include "Core/Handle.h"
#include "Scene/Transform.h"
#include <glm/glm.hpp>

#include <string>

namespace Third
{
	struct ModelResource;
	struct MaterialResource;

	struct Entity
	{
		std::string name = "Unnamed Entity";
		TransformComponent transform;

		Handle<ModelResource> model{};

		u32 generation = 0;
		bool isActive = false;
	};
}