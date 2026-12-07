#pragma once

#include "Core/Types.h"
#include "Graphics/Backend/Vulkan/VkCommon.h"

#include <cstddef>
#include <string>
#include <vector>

namespace Third
{
    enum class TextureColorSpace : u8
    {
        Linear,
        SRGB
    };

    struct ImageAsset
    {
        std::string name;

        u32 width = 0;
        u32 height = 0;
        u32 channels = 4;

        std::vector<std::byte> pixels;
    };

    struct SamplerAsset
    {
        VkFilter magFilter;
        VkFilter minFilter;
        VkSamplerMipmapMode mode;
    };

    struct TextureAsset
    {
        std::string name;

        u32 imageIndex = InvalidIndex;
        u32 samplerIndex = InvalidIndex;

        TextureColorSpace colorSpace = TextureColorSpace::Linear;
    };
}