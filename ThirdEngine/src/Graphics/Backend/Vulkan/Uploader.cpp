#include "Uploader.h"

#include "Graphics/Backend/Vulkan/Init.h"
#include "Graphics/Backend/Vulkan/Buffer.h"

namespace Third
{
	void Uploader::Init(const VulkanContext* context)
	{
		m_pContext = context;

		CreateSubmitStructures();
	}

	void Uploader::Cleanup()
	{
		vkDestroyCommandPool(m_pContext->GetDevice(), m_immCommandPool, nullptr);
		vkDestroyFence(m_pContext->GetDevice(), m_immFence, nullptr);
	}

	GPUMeshBuffers Uploader::UploadMesh(std::span<const u32> indices, std::span<const Vertex> vertices)
	{
		const size_t vertexBufferSize = vertices.size() * sizeof(Vertex);
		const size_t indexBufferSize = indices.size() * sizeof(uint32_t);

		GPUMeshBuffers meshBuffers{};

		//create vertex buffer
		meshBuffers.vertexBuffer = CreateBuffer(
			m_pContext->GetAllocator(),
			vertexBufferSize,
			VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
			VK_BUFFER_USAGE_TRANSFER_DST_BIT |
			VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
			VMA_MEMORY_USAGE_GPU_ONLY,
			false,
			"VertexBuffer"
		);

		//find the adress of the vertex buffer
		VkBufferDeviceAddressInfo deviceAddressInfo{ .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,.buffer = meshBuffers.vertexBuffer.buffer };
		meshBuffers.vertexBufferAddress = vkGetBufferDeviceAddress(m_pContext->GetDevice(), &deviceAddressInfo);

		//create index buffer
		meshBuffers.indexBuffer = CreateBuffer(
			m_pContext->GetAllocator(),
			indexBufferSize,
			VK_BUFFER_USAGE_INDEX_BUFFER_BIT |
			VK_BUFFER_USAGE_TRANSFER_DST_BIT,
			VMA_MEMORY_USAGE_GPU_ONLY,
			false,
			"IndexBuffer"
		);

		AllocatedBuffer staging = CreateStagingBuffer(m_pContext->GetAllocator(), vertexBufferSize + indexBufferSize);

		void* data;
		vmaMapMemory(m_pContext->GetAllocator(), staging.allocation, &data);

		// copy vertex buffer
		memcpy(data, vertices.data(), vertexBufferSize);
		// copy index buffer
		memcpy((char*)data + vertexBufferSize, indices.data(), indexBufferSize);

		ImmediateSubmit([&](VkCommandBuffer cmd) {
			VkBufferCopy vertexCopy{ 0 };
			vertexCopy.dstOffset = 0;
			vertexCopy.srcOffset = 0;
			vertexCopy.size = vertexBufferSize;

			vkCmdCopyBuffer(cmd, staging.buffer, meshBuffers.vertexBuffer.buffer, 1, &vertexCopy);

			VkBufferCopy indexCopy{ 0 };
			indexCopy.dstOffset = 0;
			indexCopy.srcOffset = vertexBufferSize;
			indexCopy.size = indexBufferSize;

			vkCmdCopyBuffer(cmd, staging.buffer, meshBuffers.indexBuffer.buffer, 1, &indexCopy);
			});

		vmaUnmapMemory(m_pContext->GetAllocator(), staging.allocation);

		//vmaDestroyBuffer(m_pContext->GetAllocator(), staging.buffer, staging.allocation);
		DestroyBuffer(m_pContext->GetAllocator(), staging, false, "staging");

		return meshBuffers;
	}

	void Uploader::CreateSubmitStructures()
	{
		VkCommandPoolCreateInfo immCommandPoolCreateInfo{};
		immCommandPoolCreateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		immCommandPoolCreateInfo.pNext = nullptr;
		immCommandPoolCreateInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
		immCommandPoolCreateInfo.queueFamilyIndex = m_pContext->GetGraphicsQueueFamilyIndex();
		VK_CHECK(vkCreateCommandPool(m_pContext->GetDevice(), &immCommandPoolCreateInfo, nullptr, &m_immCommandPool));

		VkCommandBufferAllocateInfo immAllocInfo{};
		immAllocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		immAllocInfo.commandPool = m_immCommandPool;
		immAllocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		immAllocInfo.commandBufferCount = 1;
		VK_CHECK(vkAllocateCommandBuffers(m_pContext->GetDevice(), &immAllocInfo, &m_immCommandBuffer));

		VkSemaphoreCreateInfo semaphoreInfo{};
		semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

		VkFenceCreateInfo fenceInfo{};
		fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
		fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

		VK_CHECK(vkCreateFence(m_pContext->GetDevice(), &fenceInfo, nullptr, &m_immFence));
	}

	void Uploader::ImmediateSubmit(std::function<void(VkCommandBuffer cmd)>&& function)
	{
		VK_CHECK(vkResetFences(m_pContext->GetDevice(), 1, &m_immFence));
		VK_CHECK(vkResetCommandBuffer(m_immCommandBuffer, 0));

		VkCommandBuffer cmd = m_immCommandBuffer;

		VkCommandBufferBeginInfo cmdBeginInfo = vkinit::CreateCommandBufferBeginInfo(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);

		VK_CHECK(vkBeginCommandBuffer(cmd, &cmdBeginInfo));

		function(cmd);

		VK_CHECK(vkEndCommandBuffer(cmd));

		VkCommandBufferSubmitInfo cmdinfo = vkinit::CreateCommandBufferSubmitInfo(cmd);
		VkSubmitInfo2 submit = vkinit::CreateSubmitInfo(&cmdinfo, nullptr, nullptr);

		// submit command buffer to the queue and execute it.
		//  m_immFence will now block until the graphic commands finish execution
		VK_CHECK(vkQueueSubmit2(m_pContext->GetGraphicsQueue(), 1, &submit, m_immFence));

		VK_CHECK(vkWaitForFences(m_pContext->GetDevice(), 1, &m_immFence, true, 9999999999));
	}
}
