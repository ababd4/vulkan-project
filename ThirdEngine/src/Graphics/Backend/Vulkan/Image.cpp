#include "Image.h"

#include "Graphics/Backend/Vulkan/Init.h"
#include "Graphics/Backend/Vulkan/VkContext.h"
#include "Graphics/Backend/Vulkan/VkCommon.h"
#include "Graphics/Backend/Vulkan/Uploader.h"
#include "Graphics/Backend/Vulkan/Buffer.h"
#include "Graphics/Backend/Vulkan/ImageUtils.h"

namespace Third 
{
	AllocatedImage CreateImageData(const VulkanContext* context, VkExtent3D size, VkFormat format, VkImageUsageFlags usage, bool mipmapped)
	{
		AllocatedImage newImage;
		newImage.imageFormat = format;
		newImage.imageExtent = size;

		VkImageCreateInfo img_info = vkinit::CreateImageCreateInfo(format, usage, size);
		if (mipmapped) {
			img_info.mipLevels = static_cast<uint32_t>(std::floor(std::log2(std::max(size.width, size.height)))) + 1;
		}

		// always allocate images on dedicated GPU memory
		VmaAllocationCreateInfo allocinfo = {};
		allocinfo.usage = VMA_MEMORY_USAGE_GPU_ONLY;
		allocinfo.requiredFlags = VkMemoryPropertyFlags(VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

		// allocate and create the image
		VK_CHECK(vmaCreateImage(context->GetAllocator(), &img_info, &allocinfo, &newImage.image, &newImage.allocation, nullptr));

		// if the format is a depth format, we will need to have it use the correct
		// aspect flag
		VkImageAspectFlags aspectFlag = VK_IMAGE_ASPECT_COLOR_BIT;
		if (format == VK_FORMAT_D32_SFLOAT) {
			aspectFlag = VK_IMAGE_ASPECT_DEPTH_BIT;
		}

		// build a image-view for the image
		VkImageViewCreateInfo view_info = vkinit::CreateImageviewCreateInfo(format, newImage.image, aspectFlag);
		view_info.subresourceRange.levelCount = img_info.mipLevels;

		VK_CHECK(vkCreateImageView(context->GetDevice(), &view_info, nullptr, &newImage.imageView));

		return newImage;
	}

	AllocatedImage CreateImage(const VulkanContext* context, Uploader* uploader, const void* data, VkExtent3D size, VkFormat format, VkImageUsageFlags usage, bool mipmapped)
	{
		size_t data_size = size.depth * size.width * size.height * 4;
		AllocatedBuffer uploadbuffer = CreateBuffer(context->GetAllocator(), data_size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_CPU_TO_GPU, false, "image");

		memcpy(uploadbuffer.info.pMappedData, data, data_size);

		AllocatedImage new_image = CreateImageData(context, size, format, usage | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, mipmapped);

		uploader->ImmediateSubmit([&](VkCommandBuffer cmd) {
			util::TransitionImage(cmd, new_image.image, new_image.imageFormat, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

			VkBufferImageCopy copyRegion = {};
			copyRegion.bufferOffset = 0;
			copyRegion.bufferRowLength = 0;
			copyRegion.bufferImageHeight = 0;

			copyRegion.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
			copyRegion.imageSubresource.mipLevel = 0;
			copyRegion.imageSubresource.baseArrayLayer = 0;
			copyRegion.imageSubresource.layerCount = 1;
			copyRegion.imageExtent = size;

			// copy the buffer into the image
			vkCmdCopyBufferToImage(cmd, uploadbuffer.buffer, new_image.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1,
				&copyRegion);

			if (mipmapped) {
				util::GenerateMipmaps(cmd, new_image.image, new_image.imageFormat, VkExtent2D{ new_image.imageExtent.width, new_image.imageExtent.height });
			}
			else {
				util::TransitionImage(cmd, new_image.image, new_image.imageFormat, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
			}
			});

		//vmaDestroyBuffer(
		// GetAllocator(), uploadbuffer.buffer, uploadbuffer.allocation);
		DestroyBuffer(context->GetAllocator(), uploadbuffer, false, "image");

		//std::cout << "[CREATE IMAGE] " << new_image.image << std::endl;

		return new_image;
	}



	void DestroyImage(const VulkanContext* context, const AllocatedImage& img)
	{
		vkDestroyImageView(context->GetDevice(), img.imageView, nullptr);
		vmaDestroyImage(context->GetAllocator(), img.image, img.allocation);
	}
}
