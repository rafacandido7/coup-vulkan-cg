#pragma once
#include <vulkan/vulkan.h>

#include <vector>
#include <cstdint>

struct VulkanContext;

struct Swapchain {
  VkSwapchainKHR swapchain = VK_NULL_HANDLE;
  VkFormat format = VK_FORMAT_UNDEFINED;
  VkExtent2D extent{0, 0};

  std::vector<VkImage> images;
  std::vector<VkImageView> imageViews;

  void create(VulkanContext& vk, VkSurfaceKHR surface, uint32_t width, uint32_t height);
  void destroy(VulkanContext& vk);

  void shutdown(VulkanContext& vk) { destroy(vk); }

  uint32_t width() const { return extent.width; }
  uint32_t height() const { return extent.height; }
};
