#pragma once

#include "Core/Types.h"
#include "Graphics/Backend/Vulkan/VkContext.h"
#include "Graphics/Asset/Vertex.h"
#include "Graphics/Resource/ModelResource.h"

#include <span>
#include <functional>

namespace Third
{
	class Uploader
	{
	public:
		void Init(const VulkanContext* context);
		void Cleanup();

		void ImmediateSubmit(std::function<void(VkCommandBuffer cmd)>&& function);

		// send vertex data to GPU Memory
		GPUMeshBuffers UploadMesh(std::span<const u32> indices, std::span<const Vertex> vertices);

	private:
		const VulkanContext* m_pContext;

		// Immediate SyncObjects to copy CPU Memory to GPU
		VkFence m_immFence;
		VkCommandBuffer m_immCommandBuffer;
		VkCommandPool m_immCommandPool;

		void CreateSubmitStructures();
	};
}