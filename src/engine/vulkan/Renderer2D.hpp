#pragma once
#include <cstdint>
#include <vector>
#include <vulkan/vulkan.h>

struct VulkanContext;
struct Texture2D;

struct SpriteDraw {
  float x, y;
  float w, h;
  float rotRad;
  float r, g, b, a;

  // UV rect (atlas). Default 0..1
  float u0 = 0.0f, v0 = 0.0f;
  float u1 = 1.0f, v1 = 1.0f;
};

struct Renderer2D {
  void init(VulkanContext &vk, VkSurfaceKHR surface, uint32_t width,
            uint32_t height);
  void shutdown(VulkanContext &vk);

  void resize(VulkanContext &vk, uint32_t width, uint32_t height);

  bool beginFrame(VulkanContext &vk, uint32_t fbW, uint32_t fbH);

  void drawSprite(VulkanContext &vk, const Texture2D &tex, const SpriteDraw &d);

  void submit(const Texture2D &tex, const SpriteDraw &d);

  bool endFrame(VulkanContext &vk, uint32_t fbW, uint32_t fbH);

private:
  VkSurfaceKHR m_surface = VK_NULL_HANDLE;

  VkRenderPass m_renderPass = VK_NULL_HANDLE;
  VkDescriptorSetLayout m_setLayout = VK_NULL_HANDLE;
  VkPipelineLayout m_pipelineLayout = VK_NULL_HANDLE;
  VkPipeline m_pipeline = VK_NULL_HANDLE;

  VkSwapchainKHR m_swapchain = VK_NULL_HANDLE;
  VkFormat m_swapFormat = VK_FORMAT_UNDEFINED;
  VkExtent2D m_extent{};
  std::vector<VkImage> m_images;
  std::vector<VkImageView> m_views;
  std::vector<VkFramebuffer> m_fbs;

  VkCommandPool m_cmdPool = VK_NULL_HANDLE;
  std::vector<VkCommandBuffer> m_cmds;

  VkSemaphore m_imageAvailable = VK_NULL_HANDLE;
  VkSemaphore m_renderFinished = VK_NULL_HANDLE;
  VkFence m_inFlight = VK_NULL_HANDLE;

  uint32_t m_imageIndex = 0;
  bool m_needRecreate = false;

  VkBuffer m_vbo = VK_NULL_HANDLE;
  VkDeviceMemory m_vboMem = VK_NULL_HANDLE;

  VkBuffer m_ibo = VK_NULL_HANDLE;
  VkDeviceMemory m_iboMem = VK_NULL_HANDLE;
  void *m_iboMapped = nullptr;
  uint32_t m_maxInstances = 2048;

  VkDescriptorPool m_descPool = VK_NULL_HANDLE;
  struct CachedSet {
    const Texture2D *tex;
    VkDescriptorSet set;
  };
  std::vector<CachedSet> m_cache;

  struct Batch {
    const Texture2D *tex = nullptr;
    uint32_t first = 0;
    uint32_t count = 0;
  };
  std::vector<Batch> m_batches;
  uint32_t m_instanceCount = 0;

  void createSwap(VulkanContext &vk, uint32_t width, uint32_t height);
  void destroySwap(VulkanContext &vk);

  void createRenderPass(VulkanContext &vk);
  void createCommandPool(VulkanContext &vk);
  void createSync(VulkanContext &vk);

  void recreateFramebuffersAndCmds(VulkanContext &vk);

  void createPipeline(VulkanContext &vk);
  void createQuad(VulkanContext &vk);
  void createInstanceBuffer(VulkanContext &vk);

  VkDescriptorSet getOrCreateSet(VulkanContext &vk, const Texture2D &tex);
};
