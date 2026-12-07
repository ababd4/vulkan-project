#pragma once

#include "Core/Types.h"

namespace Third
{
	template<typename T>
	struct Handle
	{
		u32 index = InvalidIndex;
		u32 generation = 0;

		bool IsValid() const
		{
			return index != InvalidIndex;
		}

		bool operator == (const Handle&) const = default;
	};
}