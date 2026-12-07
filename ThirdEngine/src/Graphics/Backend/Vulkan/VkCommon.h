#pragma once

#define VMA_DEBUG_INITIALIZE_ALLOCATIONS 1
#define VMA_STATS_STRING_ENABLED 1

#include <vulkan/vulkan.h>
#include <vulkan/vulkan_core.h>
#include <vma/vk_mem_alloc.h>
#include <vulkan/vk_enum_string_helper.h>

#include <fmt/core.h>

// macro to check for errors
#define VK_CHECK(x)                                                     \
    do {                                                                \
        VkResult err = x;                                               \
        if (err) {                                                      \
             fmt::print("Detected Vulkan error: {}", string_VkResult(err)); \
            abort();                                                    \
        }                                                               \
    } while (0)