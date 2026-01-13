#pragma once
#include <vulkan/vulkan.h>
#include <vector>
#include <cstdint>

struct VulkanContext;

struct ClearScreenRenderer {
  // swapchain
  VkSurfaceKHR surface = VK_NULL_HANDLE;
  VkSwapchainKHR swapchain = VK_NULL_HANDLE;
  VkFormat swapchainFormat = VK_FORMAT_UNDEFINED;
  VkExtent2D extent{};

  std::vector<VkImage> images;
  std::vector<VkImageView> imageViews;
  std::vector<VkFramebuffer> framebuffers;

  // renderpass + commands
  VkRenderPass renderPass = VK_NULL_HANDLE;
  VkCommandPool commandPool = VK_NULL_HANDLE;
  std::vector<VkCommandBuffer> commandBuffers;

  // sync
  static constexpr int MAX_FRAMES_IN_FLIGHT = 2;
  std::vector<VkSemaphore> imageAvailable;
  std::vector<VkSemaphore> renderFinished;
  std::vector<VkFence> inFlightFences;
  uint32_t frameIndex = 0;

  void init(VulkanContext& vk, VkSurfaceKHR surf, uint32_t w, uint32_t h);
  void drawFrame(VulkanContext& vk, float r, float g, float b, float a);
  void shutdown(VulkanContext& vk);
};
