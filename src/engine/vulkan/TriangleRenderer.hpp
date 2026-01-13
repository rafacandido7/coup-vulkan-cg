#pragma once
#include <vulkan/vulkan.h>
#include <vector>
#include "engine/vulkan/VulkanContext.hpp"

struct TriangleRenderer {
  VkSurfaceKHR surface = VK_NULL_HANDLE;

  VkSwapchainKHR swapchain = VK_NULL_HANDLE;
  VkFormat swapchainFormat{};
  VkExtent2D swapchainExtent{};

  VkRenderPass renderPass = VK_NULL_HANDLE;
  VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
  VkPipeline pipeline = VK_NULL_HANDLE;

  std::vector<VkImage> images;
  std::vector<VkImageView> imageViews;
  std::vector<VkFramebuffer> framebuffers;

  VkCommandPool commandPool = VK_NULL_HANDLE;
  std::vector<VkCommandBuffer> commandBuffers;

  VkSemaphore imageAvailable = VK_NULL_HANDLE;
  VkSemaphore renderFinished = VK_NULL_HANDLE;
  VkFence inFlight = VK_NULL_HANDLE;

  void init(VulkanContext& vk, VkSurfaceKHR surf, uint32_t w, uint32_t h);
  void drawFrame(VulkanContext& vk, float r, float g, float b, float a);
  void shutdown(VulkanContext& vk);

private:
  VkShaderModule createShaderModule(VulkanContext& vk, const char* path);
};
