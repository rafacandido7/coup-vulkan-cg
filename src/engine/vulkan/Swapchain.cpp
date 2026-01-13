#include "Swapchain.hpp"
#include "VulkanContext.hpp"
#include "core/Log.hpp"

#include <algorithm>
#include <cstdlib>
#include <vector>

static void requireVk(VkResult r, const char* msg) {
  if (r != VK_SUCCESS) {
    LOGE("%s (VkResult=%d)", msg, (int)r);
    std::abort();
  }
}

static VkSurfaceFormatKHR chooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats) {
  for (const auto& f : formats) {
    if (f.format == VK_FORMAT_B8G8R8A8_SRGB && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
      return f;
  }
  return formats[0];
}

static VkPresentModeKHR choosePresentMode(const std::vector<VkPresentModeKHR>& modes) {
  for (auto m : modes) if (m == VK_PRESENT_MODE_MAILBOX_KHR) return m;
  return VK_PRESENT_MODE_FIFO_KHR;
}

static VkExtent2D chooseExtent(const VkSurfaceCapabilitiesKHR& caps, uint32_t w, uint32_t h) {
  if (caps.currentExtent.width != UINT32_MAX) return caps.currentExtent;

  VkExtent2D e;
  e.width  = std::clamp(w, caps.minImageExtent.width,  caps.maxImageExtent.width);
  e.height = std::clamp(h, caps.minImageExtent.height, caps.maxImageExtent.height);
  return e;
}

void Swapchain::create(VulkanContext& vk, VkSurfaceKHR surface, uint32_t w, uint32_t h) {
  destroy(vk);

  VkSurfaceCapabilitiesKHR caps{};
  requireVk(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(vk.physicalDevice, surface, &caps),
            "vkGetPhysicalDeviceSurfaceCapabilitiesKHR failed");

  uint32_t formatCount = 0;
  requireVk(vkGetPhysicalDeviceSurfaceFormatsKHR(vk.physicalDevice, surface, &formatCount, nullptr),
            "vkGetPhysicalDeviceSurfaceFormatsKHR(count) failed");
  std::vector<VkSurfaceFormatKHR> formats(formatCount);
  requireVk(vkGetPhysicalDeviceSurfaceFormatsKHR(vk.physicalDevice, surface, &formatCount, formats.data()),
            "vkGetPhysicalDeviceSurfaceFormatsKHR(list) failed");

  uint32_t pmCount = 0;
  requireVk(vkGetPhysicalDeviceSurfacePresentModesKHR(vk.physicalDevice, surface, &pmCount, nullptr),
            "vkGetPhysicalDeviceSurfacePresentModesKHR(count) failed");
  std::vector<VkPresentModeKHR> pms(pmCount);
  requireVk(vkGetPhysicalDeviceSurfacePresentModesKHR(vk.physicalDevice, surface, &pmCount, pms.data()),
            "vkGetPhysicalDeviceSurfacePresentModesKHR(list) failed");

  VkSurfaceFormatKHR sf = chooseSurfaceFormat(formats);
  VkPresentModeKHR pm = choosePresentMode(pms);
  VkExtent2D ex = chooseExtent(caps, w, h);

  uint32_t imageCount = caps.minImageCount + 1;
  if (caps.maxImageCount > 0 && imageCount > caps.maxImageCount) imageCount = caps.maxImageCount;

  VkSwapchainCreateInfoKHR ci{};
  ci.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
  ci.surface = surface;
  ci.minImageCount = imageCount;
  ci.imageFormat = sf.format;
  ci.imageColorSpace = sf.colorSpace;
  ci.imageExtent = ex;
  ci.imageArrayLayers = 1;
  ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

  uint32_t qfi[] = { vk.graphicsFamily, vk.presentFamily };
  if (vk.graphicsFamily != vk.presentFamily) {
    ci.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
    ci.queueFamilyIndexCount = 2;
    ci.pQueueFamilyIndices = qfi;
  } else {
    ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
  }

  ci.preTransform = caps.currentTransform;
  ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  ci.presentMode = pm;
  ci.clipped = VK_TRUE;
  ci.oldSwapchain = VK_NULL_HANDLE;

  requireVk(vkCreateSwapchainKHR(vk.device, &ci, nullptr, &swapchain),
            "vkCreateSwapchainKHR failed");

  format = sf.format;
  extent = ex;

  uint32_t imgCount2 = 0;
  requireVk(vkGetSwapchainImagesKHR(vk.device, swapchain, &imgCount2, nullptr),
            "vkGetSwapchainImagesKHR(count) failed");
  images.resize(imgCount2);
  requireVk(vkGetSwapchainImagesKHR(vk.device, swapchain, &imgCount2, images.data()),
            "vkGetSwapchainImagesKHR(list) failed");

  imageViews.resize(images.size(), VK_NULL_HANDLE);
  for (size_t i = 0; i < images.size(); ++i) {
    VkImageViewCreateInfo vi{};
    vi.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    vi.image = images[i];
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = format;
    vi.components = { VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
                      VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY };
    vi.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    vi.subresourceRange.baseMipLevel = 0;
    vi.subresourceRange.levelCount = 1;
    vi.subresourceRange.baseArrayLayer = 0;
    vi.subresourceRange.layerCount = 1;

    requireVk(vkCreateImageView(vk.device, &vi, nullptr, &imageViews[i]),
              "vkCreateImageView failed");
  }

  LOGI("Swapchain created (%ux%u, images=%zu, format=%d)",
       extent.width, extent.height, images.size(), (int)format);
}

void Swapchain::destroy(VulkanContext& vk) {
  for (auto v : imageViews) {
    if (v) vkDestroyImageView(vk.device, v, nullptr);
  }
  imageViews.clear();
  images.clear();

  if (swapchain) {
    vkDestroySwapchainKHR(vk.device, swapchain, nullptr);
    swapchain = VK_NULL_HANDLE;
  }
  format = VK_FORMAT_UNDEFINED;
  extent = {0, 0};
}
