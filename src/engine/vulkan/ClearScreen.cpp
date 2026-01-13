#include "engine/vulkan/ClearScreen.hpp"
#include "core/Log.hpp"
#include "engine/vulkan/VulkanContext.hpp"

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

  for (const auto &f : formats) {
    if (f.format == VK_FORMAT_B8G8R8A8_SRGB &&
        f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
      return f;
    if (f.format == VK_FORMAT_R8G8B8A8_SRGB &&
        f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
      return f;
  }
  return formats.empty() ? VkSurfaceFormatKHR{VK_FORMAT_B8G8R8A8_UNORM,
                                              VK_COLOR_SPACE_SRGB_NONLINEAR_KHR}
                         : formats[0];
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
  VkExtent2D e{};
  e.width = std::clamp(w, caps.minImageExtent.width, caps.maxImageExtent.width);
  e.height =
      std::clamp(h, caps.minImageExtent.height, caps.maxImageExtent.height);
  return e;
}

static uint32_t findGraphicsFamily(VulkanContext &vk) {
  return vk.graphicsFamily;
}

void ClearScreenRenderer::init(VulkanContext &vk, VkSurfaceKHR surf, uint32_t w,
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
  std::vector<VkPresentModeKHR> presentModes(pmCount);
  requireVk(vkGetPhysicalDeviceSurfacePresentModesKHR(
                vk.physicalDevice, surface, &pmCount, presentModes.data()),
            "vkGetPhysicalDeviceSurfacePresentModesKHR(list) failed");

  VkSurfaceFormatKHR chosenFmt = chooseSurfaceFormat(formats);
  VkPresentModeKHR chosenPm = choosePresentMode(presentModes);
  extent = chooseExtent(caps, w, h);
  swapchainFormat = chosenFmt.format;

  uint32_t imageCount = caps.minImageCount + 1;
  if (caps.maxImageCount > 0 && imageCount > caps.maxImageCount)
    imageCount = caps.maxImageCount;

  VkSwapchainCreateInfoKHR sci{};
  sci.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
  sci.surface = surface;
  sci.minImageCount = imageCount;
  sci.imageFormat = chosenFmt.format;
  sci.imageColorSpace = chosenFmt.colorSpace;
  sci.imageExtent = extent;
  sci.imageArrayLayers = 1;
  sci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

  uint32_t qIndices[2] = {vk.graphicsFamily, vk.presentFamily};
  if (vk.graphicsFamily != vk.presentFamily) {
    sci.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
    sci.queueFamilyIndexCount = 2;
    sci.pQueueFamilyIndices = qIndices;
  } else {
    sci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
  }

  sci.preTransform = caps.currentTransform;
  sci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  sci.presentMode = chosenPm;
  sci.clipped = VK_TRUE;
  sci.oldSwapchain = VK_NULL_HANDLE;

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
    VkImageViewCreateInfo ivci{};
    ivci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    ivci.image = images[i];
    ivci.viewType = VK_IMAGE_VIEW_TYPE_2D;
    ivci.format = swapchainFormat;
    ivci.components = {
        VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
        VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY};
    ivci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    ivci.subresourceRange.baseMipLevel = 0;
    ivci.subresourceRange.levelCount = 1;
    ivci.subresourceRange.baseArrayLayer = 0;
    ivci.subresourceRange.layerCount = 1;
    requireVk(vkCreateImageView(vk.device, &ivci, nullptr, &imageViews[i]),
              "vkCreateImageView failed");
  }

  VkAttachmentDescription colorAtt{};
  colorAtt.format = swapchainFormat;
  colorAtt.samples = VK_SAMPLE_COUNT_1_BIT;
  colorAtt.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
  colorAtt.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
  colorAtt.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  colorAtt.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
  colorAtt.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  colorAtt.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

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
  rpci.pAttachments = &colorAtt;
  rpci.subpassCount = 1;
  rpci.pSubpasses = &subpass;
  rpci.dependencyCount = 1;
  rpci.pDependencies = &dep;

  requireVk(vkCreateRenderPass(vk.device, &rpci, nullptr, &renderPass),
            "vkCreateRenderPass failed");

  framebuffers.resize(imageViews.size());
  for (size_t i = 0; i < imageViews.size(); ++i) {
    VkImageView attachments[] = {imageViews[i]};
    VkFramebufferCreateInfo fbci{};
    fbci.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    fbci.renderPass = renderPass;
    fbci.attachmentCount = 1;
    fbci.pAttachments = attachments;
    fbci.width = extent.width;
    fbci.height = extent.height;
    fbci.layers = 1;
    requireVk(vkCreateFramebuffer(vk.device, &fbci, nullptr, &framebuffers[i]),
              "vkCreateFramebuffer failed");
  }

  VkCommandPoolCreateInfo cpci{};
  cpci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  cpci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
  cpci.queueFamilyIndex = findGraphicsFamily(vk);
  requireVk(vkCreateCommandPool(vk.device, &cpci, nullptr, &commandPool),
            "vkCreateCommandPool failed");

  commandBuffers.resize(framebuffers.size());
  VkCommandBufferAllocateInfo cbai{};
  cbai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  cbai.commandPool = commandPool;
  cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  cbai.commandBufferCount = (uint32_t)commandBuffers.size();
  requireVk(vkAllocateCommandBuffers(vk.device, &cbai, commandBuffers.data()),
            "vkAllocateCommandBuffers failed");

  imageAvailable.resize(MAX_FRAMES_IN_FLIGHT);
  renderFinished.resize(MAX_FRAMES_IN_FLIGHT);
  inFlightFences.resize(MAX_FRAMES_IN_FLIGHT);

  VkSemaphoreCreateInfo sciSem{};
  sciSem.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
  sciSem.pNext = nullptr;

  VkFenceCreateInfo fci{};
  fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
  fci.pNext = nullptr;
  fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;

  for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
    requireVk(
        vkCreateSemaphore(vk.device, &sciSem, nullptr, &imageAvailable[i]),
        "vkCreateSemaphore(imageAvailable) failed");
    requireVk(
        vkCreateSemaphore(vk.device, &sciSem, nullptr, &renderFinished[i]),
        "vkCreateSemaphore(renderFinished) failed");
    requireVk(vkCreateFence(vk.device, &fci, nullptr, &inFlightFences[i]),
              "vkCreateFence failed");
  }

  frameIndex = 0;
  LOGI("ClearScreenRenderer initialized (%ux%u)", extent.width, extent.height);
}

void ClearScreenRenderer::drawFrame(VulkanContext &vk, float r, float g,
                                    float b, float a) {
  const uint32_t fi = frameIndex % MAX_FRAMES_IN_FLIGHT;

  requireVk(
      vkWaitForFences(vk.device, 1, &inFlightFences[fi], VK_TRUE, UINT64_MAX),
      "vkWaitForFences failed");
  requireVk(vkResetFences(vk.device, 1, &inFlightFences[fi]),
            "vkResetFences failed");

  uint32_t imageIndex = 0;
  VkResult acq =
      vkAcquireNextImageKHR(vk.device, swapchain, UINT64_MAX,
                            imageAvailable[fi], VK_NULL_HANDLE, &imageIndex);
  if (acq == VK_ERROR_OUT_OF_DATE_KHR)
    return;
  requireVk(acq, "vkAcquireNextImageKHR failed");

  VkCommandBuffer cb = commandBuffers[imageIndex];
  requireVk(vkResetCommandBuffer(cb, 0), "vkResetCommandBuffer failed");

  VkCommandBufferBeginInfo bi{};
  bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  requireVk(vkBeginCommandBuffer(cb, &bi), "vkBeginCommandBuffer failed");

  VkClearValue clear{};
  clear.color = {{r, g, b, a}};

  VkRenderPassBeginInfo rpbi{};
  rpbi.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
  rpbi.renderPass = renderPass;
  rpbi.framebuffer = framebuffers[imageIndex];
  rpbi.renderArea.offset = {0, 0};
  rpbi.renderArea.extent = extent;
  rpbi.clearValueCount = 1;
  rpbi.pClearValues = &clear;

  vkCmdBeginRenderPass(cb, &rpbi, VK_SUBPASS_CONTENTS_INLINE);

  vkCmdEndRenderPass(cb);

  requireVk(vkEndCommandBuffer(cb), "vkEndCommandBuffer failed");

  VkPipelineStageFlags waitStage =
      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

  VkSubmitInfo si{};
  si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  si.waitSemaphoreCount = 1;
  si.pWaitSemaphores = &imageAvailable[fi];
  si.pWaitDstStageMask = &waitStage;
  si.commandBufferCount = 1;
  si.pCommandBuffers = &cb;
  si.signalSemaphoreCount = 1;
  si.pSignalSemaphores = &renderFinished[fi];

  requireVk(vkQueueSubmit(vk.graphicsQueue, 1, &si, inFlightFences[fi]),
            "vkQueueSubmit failed");

  VkPresentInfoKHR pi{};
  pi.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
  pi.waitSemaphoreCount = 1;
  pi.pWaitSemaphores = &renderFinished[fi];
  pi.swapchainCount = 1;
  pi.pSwapchains = &swapchain;
  pi.pImageIndices = &imageIndex;

  VkResult pres = vkQueuePresentKHR(vk.presentQueue, &pi);
  if (pres == VK_ERROR_OUT_OF_DATE_KHR || pres == VK_SUBOPTIMAL_KHR) {

  } else {
    requireVk(pres, "vkQueuePresentKHR failed");
  }

  frameIndex++;
}

void ClearScreenRenderer::shutdown(VulkanContext &vk) {
  if (!vk.device)
    return;

  vkDeviceWaitIdle(vk.device);

  for (auto f : inFlightFences)
    if (f)
      vkDestroyFence(vk.device, f, nullptr);
  for (auto s : renderFinished)
    if (s)
      vkDestroySemaphore(vk.device, s, nullptr);
  for (auto s : imageAvailable)
    if (s)
      vkDestroySemaphore(vk.device, s, nullptr);

  inFlightFences.clear();
  renderFinished.clear();
  imageAvailable.clear();

  if (commandPool) {
    vkDestroyCommandPool(vk.device, commandPool, nullptr);
    commandPool = VK_NULL_HANDLE;
  }

  for (auto fb : framebuffers)
    if (fb)
      vkDestroyFramebuffer(vk.device, fb, nullptr);
  framebuffers.clear();

  if (renderPass) {
    vkDestroyRenderPass(vk.device, renderPass, nullptr);
    renderPass = VK_NULL_HANDLE;
  }

  for (auto v : imageViews)
    if (v)
      vkDestroyImageView(vk.device, v, nullptr);
  imageViews.clear();
  images.clear();

  if (swapchain) {
    vkDestroySwapchainKHR(vk.device, swapchain, nullptr);
    swapchain = VK_NULL_HANDLE;
  }

  surface = VK_NULL_HANDLE;
  swapchainFormat = VK_FORMAT_UNDEFINED;
  extent = {};

  LOGI("ClearScreenRenderer shutdown");
}
