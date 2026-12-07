#pragma once

#include "Graphics/Backend/Vulkan/VkCommon.h"


namespace Third
{
	struct AllocatedBuffer {
		VkBuffer buffer;
		VmaAllocation allocation;
		VmaAllocationInfo info;
	};

	AllocatedBuffer CreateBuffer(VmaAllocator allocator, size_t allocSize, VkBufferUsageFlags usage, VmaMemoryUsage memoryUsage, bool debug, const char* name);
	void DestroyBuffer(VmaAllocator allocator, AllocatedBuffer buffer, bool debug, const char* name);
	AllocatedBuffer CreateStagingBuffer(VmaAllocator allocator, size_t);
}