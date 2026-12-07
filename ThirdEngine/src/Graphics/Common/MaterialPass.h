#pragma once

#include "Core/Types.h"

namespace Third
{
	enum class MaterialPass : u8 {
		MainColor,
		Transparent,
		Other
	};

	enum class GPUAlphaMode : u8 {
		Opaque = 0,
		Mask   = 1,
		Blend  = 2
	};

	enum class ShadingType : u8 {
		Phong,
		PBR,
		Debug
	};
}