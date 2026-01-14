#pragma once
#include <cstdint>
#include <vulkan/vulkan.h>

struct VulkanContext;

namespace vkhelpers {

uint32_t findMemoryType(VulkanContext &vk, uint32_t typeFilter,
                        VkMemoryPropertyFlags props);

void createBuffer(VulkanContext &vk, VkDeviceSize size,
                  VkBufferUsageFlags usage, VkMemoryPropertyFlags props,
                  VkBuffer &outBuffer, VkDeviceMemory &outMemory);

VkCommandBuffer beginSingleTimeCommands(VulkanContext &vk, VkCommandPool pool);
void endSingleTimeCommands(VulkanContext &vk, VkCommandPool pool, VkQueue queue,
                           VkCommandBuffer cmd);

void copyBuffer(VulkanContext &vk, VkCommandPool pool, VkQueue queue,
                VkBuffer src, VkBuffer dst, VkDeviceSize size);

void createImage(VulkanContext &vk, uint32_t width, uint32_t height,
                 VkFormat format, VkImageTiling tiling, VkImageUsageFlags usage,
                 VkMemoryPropertyFlags props, VkImage &outImage,
                 VkDeviceMemory &outMemory);

VkImageView createImageView(VulkanContext &vk, VkImage img, VkFormat format);

void transitionImageLayout(VulkanContext &vk, VkCommandPool pool, VkQueue queue,
                           VkImage image, VkFormat format,
                           VkImageLayout oldLayout, VkImageLayout newLayout);

void copyBufferToImage(VulkanContext &vk, VkCommandPool pool, VkQueue queue,
                       VkBuffer buffer, VkImage image, uint32_t width,
                       uint32_t height);

} // namespace vkhelpers
