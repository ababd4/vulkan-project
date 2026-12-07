#pragma once

#include "Core/Types.h"
#include "Core/Handle.h"
#include "Graphics/Common/MaterialPass.h"

#include <glm/glm.hpp>

#include <string>

namespace Third
{
    struct TextureResource;

    struct MaterialConstants
    {
        //
        // 0: red
        // 1: green
        // 2: blue
        // 3: alpha
        //
        glm::vec4 colorFactors;

        //
        // 0: metallic factor
        // 1: roughness factor
        // 2: null
        // 3: null
        //
        glm::vec4 metalRoughFactors;

        //
        // 0: alphaCutoff
        // 1: alphaMode
        // 2: normalScale
        // 3: occulusionStrength
        //
        glm::vec4 extraData;

        //padding, we need it anyway for uniform buffers
        glm::vec4 extra[13];
    };

    enum class AlphaMode : u8
    {
        Opaque,
        Mask,
        Blend
    };

    struct MaterialAsset
    {
        std::string name;

        ShadingType type;
        MaterialPass pass;

        MaterialConstants constants{};

        u32 baseColorTexture = InvalidIndex;
        u32 metallicRoughnessTexture = InvalidIndex;
        u32 normalTexture = InvalidIndex;
        u32 occlusionTexture = InvalidIndex;
        u32 emissiveTexture = InvalidIndex;
    };
}