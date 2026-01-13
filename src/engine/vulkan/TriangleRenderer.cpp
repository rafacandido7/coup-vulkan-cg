#include "TriangleRenderer.hpp"
#include "core/FileIO.hpp"
#include "core/Log.hpp"

#include <algorithm>
#include <cstdlib>
#include <vector>

static void requireVk(VkResult r, const char *msg) {
  if (r != VK_SUCCESS) {
    LOGE("%s (VkResult=%d)", msg, (int)r);
    std::abort();
  }
}

static VkSurfaceFormatKHR
chooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR> &formats) {
  for (auto &f : formats) {
    if (f.format == VK_FORMAT_B8G8R8A8_UNORM &&
        f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
      return f;
  }
  return formats[0];
}

static VkPresentModeKHR
choosePresentMode(const std::vector<VkPresentModeKHR> &modes) {
  for (auto m : modes) {
    if (m == VK_PRESENT_MODE_MAILBOX_KHR)
      return m;
  }
  return VK_PRESENT_MODE_FIFO_KHR;
}

static VkExtent2D chooseExtent(const VkSurfaceCapabilitiesKHR &caps, uint32_t w,
                               uint32_t h) {
  if (caps.currentExtent.width != UINT32_MAX)
    return caps.currentExtent;
  VkExtent2D e;
  e.width = std::clamp(w, caps.minImageExtent.width, caps.maxImageExtent.width);
  e.height =
      std::clamp(h, caps.minImageExtent.height, caps.maxImageExtent.height);
  return e;
}

VkShaderModule TriangleRenderer::createShaderModule(VulkanContext &vk,
                                                    const char *path) {
  auto bytes = fio::readAll(path);
  if (bytes.empty()) {
    LOGE("Failed to read shader: %s", path);
    std::abort();
  }

  VkShaderModuleCreateInfo ci{};
  ci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
  ci.codeSize = bytes.size();
  ci.pCode = reinterpret_cast<const uint32_t *>(bytes.data());

  VkShaderModule mod = VK_NULL_HANDLE;
  requireVk(vkCreateShaderModule(vk.device, &ci, nullptr, &mod),
            "vkCreateShaderModule failed");
  return mod;
}

void TriangleRenderer::init(VulkanContext &vk, VkSurfaceKHR surf, uint32_t w,
                            uint32_t h) {
  surface = surf;

  VkSurfaceCapabilitiesKHR caps{};
  requireVk(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(vk.physicalDevice,
                                                      surface, &caps),
            "vkGetPhysicalDeviceSurfaceCapabilitiesKHR failed");

  uint32_t fmtCount = 0;
  requireVk(vkGetPhysicalDeviceSurfaceFormatsKHR(vk.physicalDevice, surface,
                                                 &fmtCount, nullptr),
            "vkGetPhysicalDeviceSurfaceFormatsKHR(count) failed");
  std::vector<VkSurfaceFormatKHR> formats(fmtCount);
  requireVk(vkGetPhysicalDeviceSurfaceFormatsKHR(vk.physicalDevice, surface,
                                                 &fmtCount, formats.data()),
            "vkGetPhysicalDeviceSurfaceFormatsKHR(list) failed");

  uint32_t pmCount = 0;
  requireVk(vkGetPhysicalDeviceSurfacePresentModesKHR(
                vk.physicalDevice, surface, &pmCount, nullptr),
            "vkGetPhysicalDeviceSurfacePresentModesKHR(count) failed");
  std::vector<VkPresentModeKHR> modes(pmCount);
  requireVk(vkGetPhysicalDeviceSurfacePresentModesKHR(
                vk.physicalDevice, surface, &pmCount, modes.data()),
            "vkGetPhysicalDeviceSurfacePresentModesKHR(list) failed");

  VkSurfaceFormatKHR chosenFormat = chooseSurfaceFormat(formats);
  VkPresentModeKHR chosenPresent = choosePresentMode(modes);
  VkExtent2D extent = chooseExtent(caps, w, h);

  uint32_t imageCount = caps.minImageCount + 1;
  if (caps.maxImageCount > 0 && imageCount > caps.maxImageCount)
    imageCount = caps.maxImageCount;

  swapchainFormat = chosenFormat.format;
  swapchainExtent = extent;

  VkSwapchainCreateInfoKHR sci{};
  sci.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
  sci.surface = surface;
  sci.minImageCount = imageCount;
  sci.imageFormat = chosenFormat.format;
  sci.imageColorSpace = chosenFormat.colorSpace;
  sci.imageExtent = extent;
  sci.imageArrayLayers = 1;
  sci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

  uint32_t qIndices[] = {vk.graphicsFamily, vk.presentFamily};
  if (vk.graphicsFamily != vk.presentFamily) {
    sci.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
    sci.queueFamilyIndexCount = 2;
    sci.pQueueFamilyIndices = qIndices;
  } else {
    sci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
  }

  sci.preTransform = caps.currentTransform;
  sci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  sci.presentMode = chosenPresent;
  sci.clipped = VK_TRUE;

  requireVk(vkCreateSwapchainKHR(vk.device, &sci, nullptr, &swapchain),
            "vkCreateSwapchainKHR failed");

  uint32_t scImgCount = 0;
  requireVk(vkGetSwapchainImagesKHR(vk.device, swapchain, &scImgCount, nullptr),
            "vkGetSwapchainImagesKHR(count) failed");
  images.resize(scImgCount);
  requireVk(
      vkGetSwapchainImagesKHR(vk.device, swapchain, &scImgCount, images.data()),
      "vkGetSwapchainImagesKHR(list) failed");

  imageViews.resize(images.size());
  for (size_t i = 0; i < images.size(); ++i) {
    VkImageViewCreateInfo iv{};
    iv.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    iv.image = images[i];
    iv.viewType = VK_IMAGE_VIEW_TYPE_2D;
    iv.format = swapchainFormat;
    iv.components = {
        VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
        VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY};
    iv.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    iv.subresourceRange.baseMipLevel = 0;
    iv.subresourceRange.levelCount = 1;
    iv.subresourceRange.baseArrayLayer = 0;
    iv.subresourceRange.layerCount = 1;

    requireVk(vkCreateImageView(vk.device, &iv, nullptr, &imageViews[i]),
              "vkCreateImageView failed");
  }

  VkAttachmentDescription color{};
  color.format = swapchainFormat;
  color.samples = VK_SAMPLE_COUNT_1_BIT;
  color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
  color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
  color.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
  color.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  color.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

  VkAttachmentReference colorRef{};
  colorRef.attachment = 0;
  colorRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

  VkSubpassDescription subpass{};
  subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
  subpass.colorAttachmentCount = 1;
  subpass.pColorAttachments = &colorRef;

  VkSubpassDependency dep{};
  dep.srcSubpass = VK_SUBPASS_EXTERNAL;
  dep.dstSubpass = 0;
  dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  dep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  dep.srcAccessMask = 0;
  dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

  VkRenderPassCreateInfo rpci{};
  rpci.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
  rpci.attachmentCount = 1;
  rpci.pAttachments = &color;
  rpci.subpassCount = 1;
  rpci.pSubpasses = &subpass;
  rpci.dependencyCount = 1;
  rpci.pDependencies = &dep;

  requireVk(vkCreateRenderPass(vk.device, &rpci, nullptr, &renderPass),
            "vkCreateRenderPass failed");

  VkShaderModule vert =
      createShaderModule(vk, "shaders/compiled/triangle.vert.spv");
  VkShaderModule frag =
      createShaderModule(vk, "shaders/compiled/triangle.frag.spv");

  VkPipelineShaderStageCreateInfo vs{};
  vs.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  vs.stage = VK_SHADER_STAGE_VERTEX_BIT;
  vs.module = vert;
  vs.pName = "main";

  VkPipelineShaderStageCreateInfo fs{};
  fs.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  fs.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
  fs.module = frag;
  fs.pName = "main";

  VkPipelineShaderStageCreateInfo stages[] = {vs, fs};

  VkPipelineVertexInputStateCreateInfo vi{};
  vi.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

  VkPipelineInputAssemblyStateCreateInfo ia{};
  ia.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
  ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  ia.primitiveRestartEnable = VK_FALSE;

  VkViewport viewport{};
  viewport.x = 0.0f;
  viewport.y = 0.0f;
  viewport.width = (float)swapchainExtent.width;
  viewport.height = (float)swapchainExtent.height;
  viewport.minDepth = 0.0f;
  viewport.maxDepth = 1.0f;

  VkRect2D scissor{};
  scissor.offset = {0, 0};
  scissor.extent = swapchainExtent;

  VkPipelineViewportStateCreateInfo vp{};
  vp.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
  vp.viewportCount = 1;
  vp.pViewports = &viewport;
  vp.scissorCount = 1;
  vp.pScissors = &scissor;

  VkPipelineRasterizationStateCreateInfo rs{};
  rs.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
  rs.depthClampEnable = VK_FALSE;
  rs.rasterizerDiscardEnable = VK_FALSE;
  rs.polygonMode = VK_POLYGON_MODE_FILL;
  rs.lineWidth = 1.0f;
  rs.cullMode = VK_CULL_MODE_BACK_BIT;
  rs.frontFace = VK_FRONT_FACE_CLOCKWISE;
  rs.depthBiasEnable = VK_FALSE;

  VkPipelineMultisampleStateCreateInfo ms{};
  ms.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
  ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

  VkPipelineColorBlendAttachmentState cbAtt{};
  cbAtt.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                         VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
  cbAtt.blendEnable = VK_FALSE;

  VkPipelineColorBlendStateCreateInfo cb{};
  cb.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
  cb.logicOpEnable = VK_FALSE;
  cb.attachmentCount = 1;
  cb.pAttachments = &cbAtt;

  VkPipelineLayoutCreateInfo plci{};
  plci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
  requireVk(vkCreatePipelineLayout(vk.device, &plci, nullptr, &pipelineLayout),
            "vkCreatePipelineLayout failed");

  VkGraphicsPipelineCreateInfo gpci{};
  gpci.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
  gpci.stageCount = 2;
  gpci.pStages = stages;
  gpci.pVertexInputState = &vi;
  gpci.pInputAssemblyState = &ia;
  gpci.pViewportState = &vp;
  gpci.pRasterizationState = &rs;
  gpci.pMultisampleState = &ms;
  gpci.pColorBlendState = &cb;
  gpci.layout = pipelineLayout;
  gpci.renderPass = renderPass;
  gpci.subpass = 0;

  requireVk(vkCreateGraphicsPipelines(vk.device, VK_NULL_HANDLE, 1, &gpci,
                                      nullptr, &pipeline),
            "vkCreateGraphicsPipelines failed");

  vkDestroyShaderModule(vk.device, frag, nullptr);
  vkDestroyShaderModule(vk.device, vert, nullptr);

  framebuffers.resize(imageViews.size());
  for (size_t i = 0; i < imageViews.size(); ++i) {
    VkImageView attachments[] = {imageViews[i]};
    VkFramebufferCreateInfo fbi{};
    fbi.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    fbi.renderPass = renderPass;
    fbi.attachmentCount = 1;
    fbi.pAttachments = attachments;
    fbi.width = swapchainExtent.width;
    fbi.height = swapchainExtent.height;
    fbi.layers = 1;

    requireVk(vkCreateFramebuffer(vk.device, &fbi, nullptr, &framebuffers[i]),
              "vkCreateFramebuffer failed");
  }

  VkCommandPoolCreateInfo cp{};
  cp.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  cp.queueFamilyIndex = vk.graphicsFamily;
  cp.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
  requireVk(vkCreateCommandPool(vk.device, &cp, nullptr, &commandPool),
            "vkCreateCommandPool failed");

  commandBuffers.resize(framebuffers.size());
  VkCommandBufferAllocateInfo cba{};
  cba.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  cba.commandPool = commandPool;
  cba.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  cba.commandBufferCount = (uint32_t)commandBuffers.size();
  requireVk(vkAllocateCommandBuffers(vk.device, &cba, commandBuffers.data()),
            "vkAllocateCommandBuffers failed");

  VkSemaphoreCreateInfo sciSem{};
  sciSem.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

  requireVk(vkCreateSemaphore(vk.device, &sciSem, nullptr, &imageAvailable),
            "vkCreateSemaphore(imageAvailable) failed");
  requireVk(vkCreateSemaphore(vk.device, &sciSem, nullptr, &renderFinished),
            "vkCreateSemaphore(renderFinished) failed");

  VkFenceCreateInfo fci{};
  fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
  fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;

  requireVk(vkCreateFence(vk.device, &fci, nullptr, &inFlight),
            "vkCreateFence failed");

  LOGI("TriangleRenderer initialized (swapchain %ux%u, images=%zu)",
       swapchainExtent.width, swapchainExtent.height, images.size());
}

void TriangleRenderer::drawFrame(VulkanContext &vk, float r, float g, float b,
                                 float a) {
  requireVk(vkWaitForFences(vk.device, 1, &inFlight, VK_TRUE, UINT64_MAX),
            "vkWaitForFences failed");
  requireVk(vkResetFences(vk.device, 1, &inFlight), "vkResetFences failed");

  uint32_t imageIndex = 0;
  VkResult acq =
      vkAcquireNextImageKHR(vk.device, swapchain, UINT64_MAX, imageAvailable,
                            VK_NULL_HANDLE, &imageIndex);
  requireVk(acq, "vkAcquireNextImageKHR failed");

  VkCommandBuffer cmd = commandBuffers[imageIndex];
  requireVk(vkResetCommandBuffer(cmd, 0), "vkResetCommandBuffer failed");

  VkCommandBufferBeginInfo bi{};
  bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  requireVk(vkBeginCommandBuffer(cmd, &bi), "vkBeginCommandBuffer failed");

  VkClearValue clear{};
  clear.color.float32[0] = r;
  clear.color.float32[1] = g;
  clear.color.float32[2] = b;
  clear.color.float32[3] = a;

  VkRenderPassBeginInfo rbi{};
  rbi.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
  rbi.renderPass = renderPass;
  rbi.framebuffer = framebuffers[imageIndex];
  rbi.renderArea.offset = {0, 0};
  rbi.renderArea.extent = swapchainExtent;
  rbi.clearValueCount = 1;
  rbi.pClearValues = &clear;

  vkCmdBeginRenderPass(cmd, &rbi, VK_SUBPASS_CONTENTS_INLINE);

  vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
  vkCmdDraw(cmd, 3, 1, 0, 0);

  vkCmdEndRenderPass(cmd);

  requireVk(vkEndCommandBuffer(cmd), "vkEndCommandBuffer failed");

  VkPipelineStageFlags waitStage =
      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

  VkSubmitInfo si{};
  si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  si.waitSemaphoreCount = 1;
  si.pWaitSemaphores = &imageAvailable;
  si.pWaitDstStageMask = &waitStage;
  si.commandBufferCount = 1;
  si.pCommandBuffers = &cmd;
  si.signalSemaphoreCount = 1;
  si.pSignalSemaphores = &renderFinished;

  requireVk(vkQueueSubmit(vk.graphicsQueue, 1, &si, inFlight),
            "vkQueueSubmit failed");

  VkPresentInfoKHR pi{};
  pi.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
  pi.waitSemaphoreCount = 1;
  pi.pWaitSemaphores = &renderFinished;
  pi.swapchainCount = 1;
  pi.pSwapchains = &swapchain;
  pi.pImageIndices = &imageIndex;

  requireVk(vkQueuePresentKHR(vk.presentQueue, &pi),
            "vkQueuePresentKHR failed");
}

void TriangleRenderer::shutdown(VulkanContext &vk) {
  if (vk.device == VK_NULL_HANDLE)
    return;

  if (inFlight)
    vkDestroyFence(vk.device, inFlight, nullptr);
  inFlight = VK_NULL_HANDLE;

  if (renderFinished)
    vkDestroySemaphore(vk.device, renderFinished, nullptr);
  renderFinished = VK_NULL_HANDLE;

  if (imageAvailable)
    vkDestroySemaphore(vk.device, imageAvailable, nullptr);
  imageAvailable = VK_NULL_HANDLE;

  if (pipeline)
    vkDestroyPipeline(vk.device, pipeline, nullptr);
  pipeline = VK_NULL_HANDLE;

  if (pipelineLayout)
    vkDestroyPipelineLayout(vk.device, pipelineLayout, nullptr);
  pipelineLayout = VK_NULL_HANDLE;

  for (auto fb : framebuffers)
    vkDestroyFramebuffer(vk.device, fb, nullptr);
  framebuffers.clear();

  if (renderPass)
    vkDestroyRenderPass(vk.device, renderPass, nullptr);
  renderPass = VK_NULL_HANDLE;

  for (auto iv : imageViews)
    vkDestroyImageView(vk.device, iv, nullptr);
  imageViews.clear();

  if (commandPool)
    vkDestroyCommandPool(vk.device, commandPool, nullptr);
  commandPool = VK_NULL_HANDLE;

  if (swapchain)
    vkDestroySwapchainKHR(vk.device, swapchain, nullptr);
  swapchain = VK_NULL_HANDLE;

  images.clear();

  LOGI("TriangleRenderer shutdown");
}
