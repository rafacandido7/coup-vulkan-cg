#pragma once
#include <vulkan/vulkan.h>
#include <cstdint>
#include <string>

struct VulkanContext;

struct Texture2D {
  VkImage image = VK_NULL_HANDLE;
  VkDeviceMemory memory = VK_NULL_HANDLE;
  VkImageView view = VK_NULL_HANDLE;
  VkSampler sampler = VK_NULL_HANDLE;

  uint32_t width = 0;
  uint32_t height = 0;

  bool loadFromFile(VulkanContext& vk, const std::string& path);
  void destroy(VulkanContext& vk);
};
