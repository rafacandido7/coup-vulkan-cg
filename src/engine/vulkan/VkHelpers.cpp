#include "engine/vulkan/VkHelpers.hpp"
#include "core/Log.hpp"
#include "engine/vulkan/VulkanContext.hpp"
#include <cstdlib>
#include <cstring>
#include <vector>

static void requireVk(VkResult r, const char *msg) {
  if (r != VK_SUCCESS) {
    LOGE("%s (VkResult=%d)", msg, (int)r);
    std::abort();
  }
}

namespace vkhelpers {

uint32_t findMemoryType(VulkanContext &vk, uint32_t typeFilter,
                        VkMemoryPropertyFlags props) {
  VkPhysicalDeviceMemoryProperties memProps{};
  vkGetPhysicalDeviceMemoryProperties(vk.physicalDevice, &memProps);
  for (uint32_t i = 0; i < memProps.memoryTypeCount; ++i) {
    if ((typeFilter & (1u << i)) &&
        (memProps.memoryTypes[i].propertyFlags & props) == props)
      return i;
  }
  LOGE("findMemoryType failed");
  std::abort();
}

void createBuffer(VulkanContext &vk, VkDeviceSize size,
                  VkBufferUsageFlags usage, VkMemoryPropertyFlags props,
                  VkBuffer &outBuffer, VkDeviceMemory &outMemory) {
  VkBufferCreateInfo bi{};
  bi.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  bi.size = size;
  bi.usage = usage;
  bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

  requireVk(vkCreateBuffer(vk.device, &bi, nullptr, &outBuffer),
            "vkCreateBuffer failed");

  VkMemoryRequirements req{};
  vkGetBufferMemoryRequirements(vk.device, outBuffer, &req);

  VkMemoryAllocateInfo ai{};
  ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
  ai.allocationSize = req.size;
  ai.memoryTypeIndex = findMemoryType(vk, req.memoryTypeBits, props);

  requireVk(vkAllocateMemory(vk.device, &ai, nullptr, &outMemory),
            "vkAllocateMemory failed");
  requireVk(vkBindBufferMemory(vk.device, outBuffer, outMemory, 0),
            "vkBindBufferMemory failed");
}

VkCommandBuffer beginSingleTimeCommands(VulkanContext &vk, VkCommandPool pool) {
  VkCommandBufferAllocateInfo ai{};
  ai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  ai.commandPool = pool;
  ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  ai.commandBufferCount = 1;

  VkCommandBuffer cmd = VK_NULL_HANDLE;
  requireVk(vkAllocateCommandBuffers(vk.device, &ai, &cmd),
            "vkAllocateCommandBuffers failed");

  VkCommandBufferBeginInfo bi{};
  bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  requireVk(vkBeginCommandBuffer(cmd, &bi), "vkBeginCommandBuffer failed");

  return cmd;
}

void endSingleTimeCommands(VulkanContext &vk, VkCommandPool pool, VkQueue queue,
                           VkCommandBuffer cmd) {
  requireVk(vkEndCommandBuffer(cmd), "vkEndCommandBuffer failed");

  VkSubmitInfo si{};
  si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  si.commandBufferCount = 1;
  si.pCommandBuffers = &cmd;

  requireVk(vkQueueSubmit(queue, 1, &si, VK_NULL_HANDLE),
            "vkQueueSubmit failed");
  requireVk(vkQueueWaitIdle(queue), "vkQueueWaitIdle failed");

  vkFreeCommandBuffers(vk.device, pool, 1, &cmd);
}

void copyBuffer(VulkanContext &vk, VkCommandPool pool, VkQueue queue,
                VkBuffer src, VkBuffer dst, VkDeviceSize size) {
  VkCommandBuffer cmd = beginSingleTimeCommands(vk, pool);

  VkBufferCopy region{};
  region.size = size;
  vkCmdCopyBuffer(cmd, src, dst, 1, &region);

  endSingleTimeCommands(vk, pool, queue, cmd);
}

void createImage(VulkanContext &vk, uint32_t width, uint32_t height,
                 VkFormat format, VkImageTiling tiling, VkImageUsageFlags usage,
                 VkMemoryPropertyFlags props, VkImage &outImage,
                 VkDeviceMemory &outMemory) {
  VkImageCreateInfo ii{};
  ii.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
  ii.imageType = VK_IMAGE_TYPE_2D;
  ii.extent.width = width;
  ii.extent.height = height;
  ii.extent.depth = 1;
  ii.mipLevels = 1;
  ii.arrayLayers = 1;
  ii.format = format;
  ii.tiling = tiling;
  ii.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  ii.usage = usage;
  ii.samples = VK_SAMPLE_COUNT_1_BIT;
  ii.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

  requireVk(vkCreateImage(vk.device, &ii, nullptr, &outImage),
            "vkCreateImage failed");

  VkMemoryRequirements req{};
  vkGetImageMemoryRequirements(vk.device, outImage, &req);

  VkMemoryAllocateInfo ai{};
  ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
  ai.allocationSize = req.size;
  ai.memoryTypeIndex = findMemoryType(vk, req.memoryTypeBits, props);

  requireVk(vkAllocateMemory(vk.device, &ai, nullptr, &outMemory),
            "vkAllocateMemory failed");
  requireVk(vkBindImageMemory(vk.device, outImage, outMemory, 0),
            "vkBindImageMemory failed");
}

VkImageView createImageView(VulkanContext &vk, VkImage img, VkFormat format) {
  VkImageViewCreateInfo vi{};
  vi.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
  vi.image = img;
  vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
  vi.format = format;
  vi.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  vi.subresourceRange.baseMipLevel = 0;
  vi.subresourceRange.levelCount = 1;
  vi.subresourceRange.baseArrayLayer = 0;
  vi.subresourceRange.layerCount = 1;

  VkImageView view = VK_NULL_HANDLE;
  requireVk(vkCreateImageView(vk.device, &vi, nullptr, &view),
            "vkCreateImageView failed");
  return view;
}

static void barrierForLayout(VkCommandBuffer cmd, VkImage image,
                             VkImageLayout oldLayout, VkImageLayout newLayout,
                             VkPipelineStageFlags &srcStage,
                             VkPipelineStageFlags &dstStage,
                             VkImageMemoryBarrier &b) {
  (void)cmd;
  b = {};
  b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
  b.oldLayout = oldLayout;
  b.newLayout = newLayout;
  b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  b.image = image;
  b.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  b.subresourceRange.baseMipLevel = 0;
  b.subresourceRange.levelCount = 1;
  b.subresourceRange.baseArrayLayer = 0;
  b.subresourceRange.layerCount = 1;

  if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED &&
      newLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) {
    b.srcAccessMask = 0;
    b.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    srcStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    dstStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
  } else if (oldLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL &&
             newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
    b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    srcStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    dstStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
  } else {
    LOGE("Unsupported layout transition (%d -> %d)", (int)oldLayout,
         (int)newLayout);
    std::abort();
  }
}

void transitionImageLayout(VulkanContext &vk, VkCommandPool pool, VkQueue queue,
                           VkImage image, VkFormat, VkImageLayout oldLayout,
                           VkImageLayout newLayout) {
  VkCommandBuffer cmd = beginSingleTimeCommands(vk, pool);

  VkPipelineStageFlags srcStage{}, dstStage{};
  VkImageMemoryBarrier b{};
  barrierForLayout(cmd, image, oldLayout, newLayout, srcStage, dstStage, b);

  vkCmdPipelineBarrier(cmd, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1,
                       &b);
  endSingleTimeCommands(vk, pool, queue, cmd);
}

void copyBufferToImage(VulkanContext &vk, VkCommandPool pool, VkQueue queue,
                       VkBuffer buffer, VkImage image, uint32_t width,
                       uint32_t height) {
  VkCommandBuffer cmd = beginSingleTimeCommands(vk, pool);

  VkBufferImageCopy region{};
  region.bufferOffset = 0;
  region.bufferRowLength = 0;
  region.bufferImageHeight = 0;
  region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  region.imageSubresource.mipLevel = 0;
  region.imageSubresource.baseArrayLayer = 0;
  region.imageSubresource.layerCount = 1;
  region.imageOffset = {0, 0, 0};
  region.imageExtent = {width, height, 1};

  vkCmdCopyBufferToImage(cmd, buffer, image,
                         VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
  endSingleTimeCommands(vk, pool, queue, cmd);
}

} // namespace vkhelpers
