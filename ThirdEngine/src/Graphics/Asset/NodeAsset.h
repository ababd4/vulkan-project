#pragma once

#include "Core/Types.h"

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace Third
{
    struct NodeAsset
    {
        std::string name;

        glm::mat4 localTransform{ 1.0f };

        u32 meshIndex = InvalidIndex;

        std::vector<u32> children;
    };
}