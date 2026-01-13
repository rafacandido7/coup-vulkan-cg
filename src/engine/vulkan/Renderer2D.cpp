#include "engine/vulkan/Renderer2D.hpp"
#include "core/Log.hpp"
#include "engine/vulkan/Texture2D.hpp"
#include "engine/vulkan/VkHelpers.hpp"
#include "engine/vulkan/VulkanContext.hpp"

#include <cstdlib>
#include <cstring>
#include <fstream>
#include <vector>

static void requireVk(VkResult r, const char *msg) {
  if (r != VK_SUCCESS) {
    LOGE("%s (VkResult=%d)", msg, (int)r);
    std::abort();
  }
}

static std::vector<char> readFile(const char *path) {
  std::ifstream file(path, std::ios::ate | std::ios::binary);
  if (!file) {
    LOGE("Failed to open file: %s", path);
    std::abort();
  }
  size_t size = (size_t)file.tellg();
  std::vector<char> buf(size);
  file.seekg(0);
  file.read(buf.data(), size);
  return buf;
}

static VkShaderModule createShader(VulkanContext &vk, const char *path) {
  auto code = readFile(path);
  VkShaderModuleCreateInfo ci{};
  ci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
  ci.codeSize = code.size();
  ci.pCode = reinterpret_cast<const uint32_t *>(code.data());
  VkShaderModule mod = VK_NULL_HANDLE;
  requireVk(vkCreateShaderModule(vk.device, &ci, nullptr, &mod),
            "vkCreateShaderModule failed");
  return mod;
}

static VkSurfaceFormatKHR
chooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR> &fmts) {
  for (auto &f : fmts)
    if (f.format == VK_FORMAT_B8G8R8A8_SRGB)
      return f;
  for (auto &f : fmts)
    if (f.format == VK_FORMAT_B8G8R8A8_UNORM)
      return f;
  return fmts[0];
}

static VkExtent2D chooseExtent(const VkSurfaceCapabilitiesKHR &caps, uint32_t w,
                               uint32_t h) {
  if (caps.currentExtent.width != UINT32_MAX)
    return caps.currentExtent;
  VkExtent2D e{};
  e.width = w;
  e.height = h;
  if (e.width < caps.minImageExtent.width)
    e.width = caps.minImageExtent.width;
  if (e.width > caps.maxImageExtent.width)
    e.width = caps.maxImageExtent.width;
  if (e.height < caps.minImageExtent.height)
    e.height = caps.minImageExtent.height;
  if (e.height > caps.maxImageExtent.height)
    e.height = caps.maxImageExtent.height;
  return e;
}

static VkImageView createImageViewRaw(VulkanContext &vk, VkImage img,
                                      VkFormat fmt) {
  VkImageViewCreateInfo vi{};
  vi.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
  vi.image = img;
  vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
  vi.format = fmt;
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

namespace {

struct Vertex {
  float x, y;
  float u, v;
};

struct Instance {
  float posSize[4];
  float rotPad[4];
  float uvRect[4];
  float color[4];
};

struct Push {
  float screen[4];
};

} // namespace

void Renderer2D::createSwap(VulkanContext &vk, uint32_t width,
                            uint32_t height) {
  VkSurfaceCapabilitiesKHR caps{};
  requireVk(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(vk.physicalDevice,
                                                      m_surface, &caps),
            "vkGetPhysicalDeviceSurfaceCapabilitiesKHR failed");

  uint32_t fmtCount = 0;
  requireVk(vkGetPhysicalDeviceSurfaceFormatsKHR(vk.physicalDevice, m_surface,
                                                 &fmtCount, nullptr),
            "vkGetPhysicalDeviceSurfaceFormatsKHR(count) failed");
  if (fmtCount == 0) {
    LOGE("No surface formats");
    std::abort();
  }

  std::vector<VkSurfaceFormatKHR> fmts(fmtCount);
  requireVk(vkGetPhysicalDeviceSurfaceFormatsKHR(vk.physicalDevice, m_surface,
                                                 &fmtCount, fmts.data()),
            "vkGetPhysicalDeviceSurfaceFormatsKHR(list) failed");

  VkSurfaceFormatKHR sfmt = chooseSurfaceFormat(fmts);
  VkExtent2D extent = chooseExtent(caps, width, height);

  uint32_t minImages = caps.minImageCount + 1;
  if (caps.maxImageCount > 0 && minImages > caps.maxImageCount)
    minImages = caps.maxImageCount;

  VkSwapchainCreateInfoKHR sci{};
  sci.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
  sci.surface = m_surface;
  sci.minImageCount = minImages;
  sci.imageFormat = sfmt.format;
  sci.imageColorSpace = sfmt.colorSpace;
  sci.imageExtent = extent;
  sci.imageArrayLayers = 1;
  sci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  sci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
  sci.preTransform = caps.currentTransform;
  sci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  sci.presentMode = VK_PRESENT_MODE_FIFO_KHR;
  sci.clipped = VK_TRUE;
  sci.oldSwapchain = VK_NULL_HANDLE;

  requireVk(vkCreateSwapchainKHR(vk.device, &sci, nullptr, &m_swapchain),
            "vkCreateSwapchainKHR failed");
  m_swapFormat = sfmt.format;
  m_extent = extent;

  uint32_t imgCount = 0;
  requireVk(vkGetSwapchainImagesKHR(vk.device, m_swapchain, &imgCount, nullptr),
            "vkGetSwapchainImagesKHR(count) failed");
  m_images.resize(imgCount);
  requireVk(vkGetSwapchainImagesKHR(vk.device, m_swapchain, &imgCount,
                                    m_images.data()),
            "vkGetSwapchainImagesKHR(list) failed");

  m_views.resize(imgCount);
  for (uint32_t i = 0; i < imgCount; ++i)
    m_views[i] = createImageViewRaw(vk, m_images[i], m_swapFormat);
}

void Renderer2D::destroySwap(VulkanContext &vk) {
  if (!m_cmds.empty()) {
    vkFreeCommandBuffers(vk.device, m_cmdPool, (uint32_t)m_cmds.size(),
                         m_cmds.data());
    m_cmds.clear();
  }

  for (auto fb : m_fbs)
    vkDestroyFramebuffer(vk.device, fb, nullptr);
  m_fbs.clear();

  for (auto v : m_views)
    vkDestroyImageView(vk.device, v, nullptr);
  m_views.clear();
  m_images.clear();

  if (m_swapchain)
    vkDestroySwapchainKHR(vk.device, m_swapchain, nullptr);
  m_swapchain = VK_NULL_HANDLE;
  m_swapFormat = VK_FORMAT_UNDEFINED;
  m_extent = {};
}

void Renderer2D::createRenderPass(VulkanContext &vk) {
  VkAttachmentDescription color{};
  color.format = m_swapFormat;
  color.samples = VK_SAMPLE_COUNT_1_BIT;
  color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
  color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
  color.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  color.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

  VkAttachmentReference colorRef{};
  colorRef.attachment = 0;
  colorRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

  VkSubpassDescription sub{};
  sub.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
  sub.colorAttachmentCount = 1;
  sub.pColorAttachments = &colorRef;

  VkSubpassDependency dep{};
  dep.srcSubpass = VK_SUBPASS_EXTERNAL;
  dep.dstSubpass = 0;
  dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  dep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

  VkRenderPassCreateInfo rpci{};
  rpci.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
  rpci.attachmentCount = 1;
  rpci.pAttachments = &color;
  rpci.subpassCount = 1;
  rpci.pSubpasses = &sub;
  rpci.dependencyCount = 1;
  rpci.pDependencies = &dep;

  requireVk(vkCreateRenderPass(vk.device, &rpci, nullptr, &m_renderPass),
            "vkCreateRenderPass failed");
}

void Renderer2D::createCommandPool(VulkanContext &vk) {
  VkCommandPoolCreateInfo cpci{};
  cpci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  cpci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
  cpci.queueFamilyIndex = vk.graphicsFamily;
  requireVk(vkCreateCommandPool(vk.device, &cpci, nullptr, &m_cmdPool),
            "vkCreateCommandPool failed");
}

void Renderer2D::createSync(VulkanContext &vk) {
  VkSemaphoreCreateInfo sem{};
  sem.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

  VkFenceCreateInfo fci{};
  fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
  fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;

  requireVk(vkCreateSemaphore(vk.device, &sem, nullptr, &m_imageAvailable),
            "vkCreateSemaphore imageAvailable");
  requireVk(vkCreateSemaphore(vk.device, &sem, nullptr, &m_renderFinished),
            "vkCreateSemaphore renderFinished");
  requireVk(vkCreateFence(vk.device, &fci, nullptr, &m_inFlight),
            "vkCreateFence inFlight");
}

void Renderer2D::recreateFramebuffersAndCmds(VulkanContext &vk) {
  for (auto fb : m_fbs)
    vkDestroyFramebuffer(vk.device, fb, nullptr);
  m_fbs.clear();

  if (!m_cmds.empty()) {
    vkFreeCommandBuffers(vk.device, m_cmdPool, (uint32_t)m_cmds.size(),
                         m_cmds.data());
    m_cmds.clear();
  }

  m_fbs.resize(m_views.size());
  for (size_t i = 0; i < m_views.size(); ++i) {
    VkImageView att = m_views[i];

    VkFramebufferCreateInfo fci{};
    fci.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    fci.renderPass = m_renderPass;
    fci.attachmentCount = 1;
    fci.pAttachments = &att;
    fci.width = m_extent.width;
    fci.height = m_extent.height;
    fci.layers = 1;

    requireVk(vkCreateFramebuffer(vk.device, &fci, nullptr, &m_fbs[i]),
              "vkCreateFramebuffer failed");
  }

  m_cmds.resize(m_views.size());
  VkCommandBufferAllocateInfo ai{};
  ai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  ai.commandPool = m_cmdPool;
  ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  ai.commandBufferCount = (uint32_t)m_cmds.size();

  requireVk(vkAllocateCommandBuffers(vk.device, &ai, m_cmds.data()),
            "vkAllocateCommandBuffers failed");
}

void Renderer2D::createQuad(VulkanContext &vk) {
  const Vertex verts[6] = {
      {0.0f, 0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 1.0f, 1.0f},
      {1.0f, 1.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f},
      {1.0f, 1.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f},
  };

  VkDeviceSize size = sizeof(verts);

  VkBuffer staging = VK_NULL_HANDLE;
  VkDeviceMemory stagingMem = VK_NULL_HANDLE;
  vkhelpers::createBuffer(vk, size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                          VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                              VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                          staging, stagingMem);

  void *mapped = nullptr;
  requireVk(vkMapMemory(vk.device, stagingMem, 0, size, 0, &mapped),
            "vkMapMemory failed");
  std::memcpy(mapped, verts, (size_t)size);
  vkUnmapMemory(vk.device, stagingMem);

  vkhelpers::createBuffer(vk, size,
                          VK_BUFFER_USAGE_TRANSFER_DST_BIT |
                              VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                          VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, m_vbo, m_vboMem);

  vkhelpers::copyBuffer(vk, m_cmdPool, vk.graphicsQueue, staging, m_vbo, size);

  vkDestroyBuffer(vk.device, staging, nullptr);
  vkFreeMemory(vk.device, stagingMem, nullptr);
}

void Renderer2D::createInstanceBuffer(VulkanContext &vk) {
  VkDeviceSize size = (VkDeviceSize)m_maxInstances * sizeof(Instance);

  vkhelpers::createBuffer(vk, size, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                          VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                              VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                          m_ibo, m_iboMem);

  requireVk(vkMapMemory(vk.device, m_iboMem, 0, size, 0, &m_iboMapped),
            "vkMapMemory(ibo) failed");
}

VkDescriptorSet Renderer2D::getOrCreateSet(VulkanContext &vk,
                                           const Texture2D &tex) {
  for (auto &c : m_cache) {
    if (c.tex == &tex)
      return c.set;
  }

  VkDescriptorSetAllocateInfo ai{};
  ai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
  ai.descriptorPool = m_descPool;
  ai.descriptorSetCount = 1;
  ai.pSetLayouts = &m_setLayout;

  VkDescriptorSet set = VK_NULL_HANDLE;
  requireVk(vkAllocateDescriptorSets(vk.device, &ai, &set),
            "vkAllocateDescriptorSets failed");

  VkDescriptorImageInfo ii{};
  ii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  ii.imageView = tex.view;
  ii.sampler = tex.sampler;

  VkWriteDescriptorSet w{};
  w.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
  w.dstSet = set;
  w.dstBinding = 0;
  w.descriptorCount = 1;
  w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
  w.pImageInfo = &ii;

  vkUpdateDescriptorSets(vk.device, 1, &w, 0, nullptr);

  m_cache.push_back({&tex, set});
  return set;
}

void Renderer2D::createPipeline(VulkanContext &vk) {
  VkDescriptorSetLayoutBinding b0{};
  b0.binding = 0;
  b0.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
  b0.descriptorCount = 1;
  b0.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

  VkDescriptorSetLayoutCreateInfo slci{};
  slci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
  slci.bindingCount = 1;
  slci.pBindings = &b0;

  requireVk(
      vkCreateDescriptorSetLayout(vk.device, &slci, nullptr, &m_setLayout),
      "vkCreateDescriptorSetLayout failed");

  VkPushConstantRange pcr{};
  pcr.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
  pcr.offset = 0;
  pcr.size = sizeof(Push);

  VkPipelineLayoutCreateInfo plci{};
  plci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
  plci.setLayoutCount = 1;
  plci.pSetLayouts = &m_setLayout;
  plci.pushConstantRangeCount = 1;
  plci.pPushConstantRanges = &pcr;

  requireVk(
      vkCreatePipelineLayout(vk.device, &plci, nullptr, &m_pipelineLayout),
      "vkCreatePipelineLayout failed");

  VkShaderModule vs = createShader(vk, "shaders/compiled/sprite.vert.spv");
  VkShaderModule fs = createShader(vk, "shaders/compiled/sprite.frag.spv");

  VkPipelineShaderStageCreateInfo stages[2]{};
  stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
  stages[0].module = vs;
  stages[0].pName = "main";
  stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
  stages[1].module = fs;
  stages[1].pName = "main";

  VkVertexInputBindingDescription binds[2]{};
  binds[0].binding = 0;
  binds[0].stride = sizeof(Vertex);
  binds[0].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

  binds[1].binding = 1;
  binds[1].stride = sizeof(Instance);
  binds[1].inputRate = VK_VERTEX_INPUT_RATE_INSTANCE;

  VkVertexInputAttributeDescription attrs[6]{};
  attrs[0] = {0, 0, VK_FORMAT_R32G32_SFLOAT, (uint32_t)offsetof(Vertex, x)};
  attrs[1] = {1, 0, VK_FORMAT_R32G32_SFLOAT, (uint32_t)offsetof(Vertex, u)};

  attrs[2] = {2, 1, VK_FORMAT_R32G32B32A32_SFLOAT,
              (uint32_t)offsetof(Instance, posSize)};
  attrs[3] = {3, 1, VK_FORMAT_R32G32B32A32_SFLOAT,
              (uint32_t)offsetof(Instance, rotPad)};
  attrs[4] = {4, 1, VK_FORMAT_R32G32B32A32_SFLOAT,
              (uint32_t)offsetof(Instance, uvRect)};
  attrs[5] = {5, 1, VK_FORMAT_R32G32B32A32_SFLOAT,
              (uint32_t)offsetof(Instance, color)};

  VkPipelineVertexInputStateCreateInfo vi{};
  vi.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
  vi.vertexBindingDescriptionCount = 2;
  vi.pVertexBindingDescriptions = binds;
  vi.vertexAttributeDescriptionCount = 6;
  vi.pVertexAttributeDescriptions = attrs;

  VkPipelineInputAssemblyStateCreateInfo ia{};
  ia.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
  ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

  VkPipelineViewportStateCreateInfo vpci{};
  vpci.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
  vpci.viewportCount = 1;
  vpci.scissorCount = 1;

  VkPipelineRasterizationStateCreateInfo rs{};
  rs.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
  rs.polygonMode = VK_POLYGON_MODE_FILL;
  rs.lineWidth = 1.0f;
  rs.cullMode = VK_CULL_MODE_NONE;
  rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;

  VkPipelineMultisampleStateCreateInfo ms{};
  ms.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
  ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

  VkPipelineColorBlendAttachmentState cb{};
  cb.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                      VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
  cb.blendEnable = VK_TRUE;
  cb.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
  cb.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
  cb.colorBlendOp = VK_BLEND_OP_ADD;
  cb.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
  cb.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
  cb.alphaBlendOp = VK_BLEND_OP_ADD;

  VkPipelineColorBlendStateCreateInfo cbci{};
  cbci.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
  cbci.attachmentCount = 1;
  cbci.pAttachments = &cb;

  VkDynamicState dynStates[] = {VK_DYNAMIC_STATE_VIEWPORT,
                                VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo ds{};
  ds.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
  ds.dynamicStateCount = 2;
  ds.pDynamicStates = dynStates;

  VkGraphicsPipelineCreateInfo gpci{};
  gpci.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
  gpci.stageCount = 2;
  gpci.pStages = stages;
  gpci.pVertexInputState = &vi;
  gpci.pInputAssemblyState = &ia;
  gpci.pViewportState = &vpci;
  gpci.pRasterizationState = &rs;
  gpci.pMultisampleState = &ms;
  gpci.pColorBlendState = &cbci;
  gpci.pDynamicState = &ds;
  gpci.layout = m_pipelineLayout;
  gpci.renderPass = m_renderPass;

  requireVk(vkCreateGraphicsPipelines(vk.device, VK_NULL_HANDLE, 1, &gpci,
                                      nullptr, &m_pipeline),
            "vkCreateGraphicsPipelines failed");

  vkDestroyShaderModule(vk.device, vs, nullptr);
  vkDestroyShaderModule(vk.device, fs, nullptr);

  VkDescriptorPoolSize ps{};
  ps.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
  ps.descriptorCount = 256;

  VkDescriptorPoolCreateInfo dpci{};
  dpci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
  dpci.maxSets = 256;
  dpci.poolSizeCount = 1;
  dpci.pPoolSizes = &ps;

  requireVk(vkCreateDescriptorPool(vk.device, &dpci, nullptr, &m_descPool),
            "vkCreateDescriptorPool failed");
}

void Renderer2D::init(VulkanContext &vk, VkSurfaceKHR surface, uint32_t width,
                      uint32_t height) {
  m_surface = surface;

  createSwap(vk, width, height);
  createRenderPass(vk);
  createCommandPool(vk);
  createSync(vk);
  createPipeline(vk);
  createQuad(vk);
  createInstanceBuffer(vk);
  recreateFramebuffersAndCmds(vk);

  LOGI("Renderer2D initialized (%ux%u, images=%zu)", m_extent.width,
       m_extent.height, m_images.size());
}

void Renderer2D::resize(VulkanContext &vk, uint32_t width, uint32_t height) {
  if (width == 0 || height == 0)
    return;

  vkDeviceWaitIdle(vk.device);

  destroySwap(vk);
  createSwap(vk, width, height);
  recreateFramebuffersAndCmds(vk);

  m_needRecreate = false;

  LOGI("Renderer2D resized (%ux%u, images=%zu)", m_extent.width,
       m_extent.height, m_images.size());
}

bool Renderer2D::beginFrame(VulkanContext &vk, uint32_t fbW, uint32_t fbH) {
  if (fbW == 0 || fbH == 0)
    return false;
  if (m_extent.width != fbW || m_extent.height != fbH) {
    resize(vk, fbW, fbH);
    return false;
  }

  requireVk(vkWaitForFences(vk.device, 1, &m_inFlight, VK_TRUE, UINT64_MAX),
            "vkWaitForFences failed");
  requireVk(vkResetFences(vk.device, 1, &m_inFlight), "vkResetFences failed");

  VkResult ar =
      vkAcquireNextImageKHR(vk.device, m_swapchain, UINT64_MAX,
                            m_imageAvailable, VK_NULL_HANDLE, &m_imageIndex);
  if (ar == VK_ERROR_OUT_OF_DATE_KHR) {
    resize(vk, fbW, fbH);
    return false;
  }
  if (ar == VK_SUBOPTIMAL_KHR) {
    m_needRecreate = true;
  } else if (ar != VK_SUCCESS) {
    requireVk(ar, "vkAcquireNextImageKHR failed");
  }

  VkCommandBuffer cmd = m_cmds[m_imageIndex];
  requireVk(vkResetCommandBuffer(cmd, 0), "vkResetCommandBuffer failed");

  VkCommandBufferBeginInfo bi{};
  bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  requireVk(vkBeginCommandBuffer(cmd, &bi), "vkBeginCommandBuffer failed");

  VkClearValue clear{};
  clear.color.float32[0] = 0.45f;
  clear.color.float32[1] = 0.45f;
  clear.color.float32[2] = 0.48f;
  clear.color.float32[3] = 1.0f;

  VkRenderPassBeginInfo rbi{};
  rbi.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
  rbi.renderPass = m_renderPass;
  rbi.framebuffer = m_fbs[m_imageIndex];
  rbi.renderArea.extent = m_extent;
  rbi.clearValueCount = 1;
  rbi.pClearValues = &clear;

  vkCmdBeginRenderPass(cmd, &rbi, VK_SUBPASS_CONTENTS_INLINE);

  VkViewport vp{};
  vp.width = (float)m_extent.width;
  vp.height = (float)m_extent.height;
  vp.minDepth = 0.0f;
  vp.maxDepth = 1.0f;
  vkCmdSetViewport(cmd, 0, 1, &vp);

  VkRect2D sc{};
  sc.extent = m_extent;
  vkCmdSetScissor(cmd, 0, 1, &sc);

  vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline);

  VkDeviceSize offs[2] = {0, 0};
  VkBuffer bufs[2] = {m_vbo, m_ibo};
  vkCmdBindVertexBuffers(cmd, 0, 2, bufs, offs);

  m_batches.clear();
  m_instanceCount = 0;

  Push pc{};
  pc.screen[0] = (float)m_extent.width;
  pc.screen[1] = (float)m_extent.height;
  pc.screen[2] = 0.0f;
  pc.screen[3] = 0.0f;
  vkCmdPushConstants(cmd, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0,
                     sizeof(Push), &pc);

  return true;
}

void Renderer2D::submit(const Texture2D &tex, const SpriteDraw &d) {
  if (m_instanceCount >= m_maxInstances)
    return;

  Batch *batch = nullptr;
  if (!m_batches.empty() && m_batches.back().tex == &tex) {
    batch = &m_batches.back();
  }

  if (!batch) {
    Batch nb{};
    nb.tex = &tex;
    nb.first = m_instanceCount;
    nb.count = 0;
    m_batches.push_back(nb);
    batch = &m_batches.back();
  }

  auto *inst = reinterpret_cast<Instance *>(m_iboMapped);
  Instance &I = inst[m_instanceCount];

  I.posSize[0] = d.x;
  I.posSize[1] = d.y;
  I.posSize[2] = d.w;
  I.posSize[3] = d.h;

  I.rotPad[0] = d.rotRad;
  I.rotPad[1] = 0.0f;
  I.rotPad[2] = 0.0f;
  I.rotPad[3] = 0.0f;

  I.uvRect[0] = d.u0;
  I.uvRect[1] = d.v0;
  I.uvRect[2] = d.u1;
  I.uvRect[3] = d.v1;

  I.color[0] = d.r;
  I.color[1] = d.g;
  I.color[2] = d.b;
  I.color[3] = d.a;

  m_instanceCount++;
  batch->count++;
}

void Renderer2D::drawSprite(VulkanContext &, const Texture2D &tex,
                            const SpriteDraw &d) {
  submit(tex, d);
}

bool Renderer2D::endFrame(VulkanContext &vk, uint32_t fbW, uint32_t fbH) {
  VkCommandBuffer cmd = m_cmds[m_imageIndex];

  for (auto &b : m_batches) {
    if (!b.tex || b.count == 0)
      continue;

    VkDescriptorSet set = getOrCreateSet(vk, *b.tex);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                            m_pipelineLayout, 0, 1, &set, 0, nullptr);
    vkCmdDraw(cmd, 6, b.count, 0, b.first);
  }

  vkCmdEndRenderPass(cmd);
  requireVk(vkEndCommandBuffer(cmd), "vkEndCommandBuffer failed");

  VkPipelineStageFlags waitStage =
      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

  VkSubmitInfo si{};
  si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  si.waitSemaphoreCount = 1;
  si.pWaitSemaphores = &m_imageAvailable;
  si.pWaitDstStageMask = &waitStage;
  si.commandBufferCount = 1;
  si.pCommandBuffers = &cmd;
  si.signalSemaphoreCount = 1;
  si.pSignalSemaphores = &m_renderFinished;

  requireVk(vkQueueSubmit(vk.graphicsQueue, 1, &si, m_inFlight),
            "vkQueueSubmit failed");

  VkPresentInfoKHR pi{};
  pi.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
  pi.waitSemaphoreCount = 1;
  pi.pWaitSemaphores = &m_renderFinished;
  pi.swapchainCount = 1;
  pi.pSwapchains = &m_swapchain;
  pi.pImageIndices = &m_imageIndex;

  VkResult pr = vkQueuePresentKHR(vk.presentQueue, &pi);
  if (pr == VK_ERROR_OUT_OF_DATE_KHR || pr == VK_SUBOPTIMAL_KHR ||
      m_needRecreate) {
    m_needRecreate = false;
    resize(vk, fbW, fbH);
    return false;
  }
  if (pr != VK_SUCCESS) {
    requireVk(pr, "vkQueuePresentKHR failed");
  }

  return true;
}

void Renderer2D::shutdown(VulkanContext &vk) {
  vkDeviceWaitIdle(vk.device);

  destroySwap(vk);

  if (m_descPool)
    vkDestroyDescriptorPool(vk.device, m_descPool, nullptr);
  m_descPool = VK_NULL_HANDLE;
  m_cache.clear();

  if (m_iboMapped) {
    vkUnmapMemory(vk.device, m_iboMem);
    m_iboMapped = nullptr;
  }
  if (m_ibo)
    vkDestroyBuffer(vk.device, m_ibo, nullptr);
  if (m_iboMem)
    vkFreeMemory(vk.device, m_iboMem, nullptr);
  m_ibo = VK_NULL_HANDLE;
  m_iboMem = VK_NULL_HANDLE;

  if (m_vbo)
    vkDestroyBuffer(vk.device, m_vbo, nullptr);
  if (m_vboMem)
    vkFreeMemory(vk.device, m_vboMem, nullptr);
  m_vbo = VK_NULL_HANDLE;
  m_vboMem = VK_NULL_HANDLE;

  if (m_imageAvailable)
    vkDestroySemaphore(vk.device, m_imageAvailable, nullptr);
  if (m_renderFinished)
    vkDestroySemaphore(vk.device, m_renderFinished, nullptr);
  if (m_inFlight)
    vkDestroyFence(vk.device, m_inFlight, nullptr);
  m_imageAvailable = VK_NULL_HANDLE;
  m_renderFinished = VK_NULL_HANDLE;
  m_inFlight = VK_NULL_HANDLE;

  if (m_pipeline)
    vkDestroyPipeline(vk.device, m_pipeline, nullptr);
  if (m_pipelineLayout)
    vkDestroyPipelineLayout(vk.device, m_pipelineLayout, nullptr);
  if (m_setLayout)
    vkDestroyDescriptorSetLayout(vk.device, m_setLayout, nullptr);
  if (m_renderPass)
    vkDestroyRenderPass(vk.device, m_renderPass, nullptr);
  if (m_cmdPool)
    vkDestroyCommandPool(vk.device, m_cmdPool, nullptr);

  m_pipeline = VK_NULL_HANDLE;
  m_pipelineLayout = VK_NULL_HANDLE;
  m_setLayout = VK_NULL_HANDLE;
  m_renderPass = VK_NULL_HANDLE;
  m_cmdPool = VK_NULL_HANDLE;

  LOGI("Renderer2D shutdown");
}
