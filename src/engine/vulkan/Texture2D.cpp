#include "engine/vulkan/Texture2D.hpp"
#include "core/Log.hpp"
#include "engine/vulkan/VkHelpers.hpp"
#include "engine/vulkan/VulkanContext.hpp"

#include <cstdlib>
#include <cstring>
#include <stb_image.h>

static void requireVk(VkResult r, const char *msg) {
  if (r != VK_SUCCESS) {
    LOGE("%s (VkResult=%d)", msg, (int)r);
    std::abort();
  }
}

bool Texture2D::loadFromFile(VulkanContext &vk, const std::string &path) {
  int w = 0, h = 0, n = 0;
  stbi_uc *pixels = stbi_load(path.c_str(), &w, &h, &n, STBI_rgb_alpha);
  if (!pixels) {
    LOGE("stbi_load failed: %s | file=%s", stbi_failure_reason(), path.c_str());
    return false;
  }

  width = (uint32_t)w;
  height = (uint32_t)h;

  VkDeviceSize imageSize = (VkDeviceSize)width * (VkDeviceSize)height * 4;

  VkBuffer staging = VK_NULL_HANDLE;
  VkDeviceMemory stagingMem = VK_NULL_HANDLE;
  vkhelpers::createBuffer(vk, imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                          VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                              VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                          staging, stagingMem);

  void *mapped = nullptr;
  requireVk(vkMapMemory(vk.device, stagingMem, 0, imageSize, 0, &mapped),
            "vkMapMemory failed");
  std::memcpy(mapped, pixels, (size_t)imageSize);
  vkUnmapMemory(vk.device, stagingMem);

  stbi_image_free(pixels);

  vkhelpers::createImage(
      vk, width, height, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_TILING_OPTIMAL,
      VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
      VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, image, memory);

  VkCommandPool pool = VK_NULL_HANDLE;
  VkCommandPoolCreateInfo cpci{};
  cpci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  cpci.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
  cpci.queueFamilyIndex = vk.graphicsFamily;
  requireVk(vkCreateCommandPool(vk.device, &cpci, nullptr, &pool),
            "vkCreateCommandPool failed");

  vkhelpers::transitionImageLayout(
      vk, pool, vk.graphicsQueue, image, VK_FORMAT_R8G8B8A8_SRGB,
      VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

  vkhelpers::copyBufferToImage(vk, pool, vk.graphicsQueue, staging, image,
                               width, height);

  vkhelpers::transitionImageLayout(vk, pool, vk.graphicsQueue, image,
                                   VK_FORMAT_R8G8B8A8_SRGB,
                                   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                   VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

  vkDestroyCommandPool(vk.device, pool, nullptr);
  vkDestroyBuffer(vk.device, staging, nullptr);
  vkFreeMemory(vk.device, stagingMem, nullptr);

  view = vkhelpers::createImageView(vk, image, VK_FORMAT_R8G8B8A8_SRGB);

  VkSamplerCreateInfo sci{};
  sci.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
  sci.magFilter = VK_FILTER_LINEAR;
  sci.minFilter = VK_FILTER_LINEAR;
  sci.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
  sci.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
  sci.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
  sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
  sci.maxAnisotropy = 1.0f;
  sci.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
  sci.unnormalizedCoordinates = VK_FALSE;
  sci.compareEnable = VK_FALSE;
  sci.minLod = 0.0f;
  sci.maxLod = 0.0f;

  requireVk(vkCreateSampler(vk.device, &sci, nullptr, &sampler),
            "vkCreateSampler failed");

  LOGI("Texture uploaded OK (GPU): %s (%ux%u)", path.c_str(), width, height);
  return true;
}

void Texture2D::destroy(VulkanContext &vk) {
  if (sampler)
    vkDestroySampler(vk.device, sampler, nullptr);
  if (view)
    vkDestroyImageView(vk.device, view, nullptr);
  if (image)
    vkDestroyImage(vk.device, image, nullptr);
  if (memory)
    vkFreeMemory(vk.device, memory, nullptr);

  sampler = VK_NULL_HANDLE;
  view = VK_NULL_HANDLE;
  image = VK_NULL_HANDLE;
  memory = VK_NULL_HANDLE;
  width = 0;
  height = 0;
}
