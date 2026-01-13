#pragma once
#include <vulkan/vulkan.h>
#include <cstdint>

struct VulkanContext {
  VkInstance instance = VK_NULL_HANDLE;

  VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
  VkDevice device = VK_NULL_HANDLE;

  uint32_t graphicsFamily = UINT32_MAX;
  uint32_t presentFamily  = UINT32_MAX;

  VkQueue graphicsQueue = VK_NULL_HANDLE;
  VkQueue presentQueue  = VK_NULL_HANDLE;

  void init(VkInstance inst, VkSurfaceKHR surface);
  void shutdown();

private:
  void pickPhysicalDevice(VkSurfaceKHR surface);
  void createLogicalDevice();
};
