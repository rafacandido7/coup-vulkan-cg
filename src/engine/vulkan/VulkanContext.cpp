#include "engine/vulkan/VulkanContext.hpp"
#include "core/Log.hpp"

#include <vector>
#include <cstdlib>

static void requireVk(VkResult r, const char* msg) {
  if (r != VK_SUCCESS) {
    LOGE("%s (VkResult=%d)", msg, (int)r);
    std::abort();
  }
}

static bool checkDeviceSuitable(VkPhysicalDevice dev, VkSurfaceKHR surface,
                                uint32_t& outGraphics, uint32_t& outPresent) {
  uint32_t count = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(dev, &count, nullptr);
  if (count == 0) return false;

  std::vector<VkQueueFamilyProperties> props(count);
  vkGetPhysicalDeviceQueueFamilyProperties(dev, &count, props.data());

  bool hasGraphics = false;
  bool hasPresent  = false;

  for (uint32_t i = 0; i < count; ++i) {
    if (props[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
      outGraphics = i;
      hasGraphics = true;
    }

    VkBool32 presentSupport = VK_FALSE;
    vkGetPhysicalDeviceSurfaceSupportKHR(dev, i, surface, &presentSupport);
    if (presentSupport) {
      outPresent = i;
      hasPresent = true;
    }

    if (hasGraphics && hasPresent) return true;
  }
  return false;
}

void VulkanContext::init(VkInstance inst, VkSurfaceKHR surface) {
  instance = inst;

  pickPhysicalDevice(surface);
  createLogicalDevice();

  vkGetDeviceQueue(device, graphicsFamily, 0, &graphicsQueue);
  vkGetDeviceQueue(device, presentFamily, 0, &presentQueue);

  LOGI("Device created. graphicsFamily=%u presentFamily=%u", graphicsFamily, presentFamily);
}

void VulkanContext::pickPhysicalDevice(VkSurfaceKHR surface) {
  uint32_t devCount = 0;
  requireVk(vkEnumeratePhysicalDevices(instance, &devCount, nullptr),
            "vkEnumeratePhysicalDevices(count) failed");
  if (devCount == 0) {
    LOGE("No Vulkan physical devices found");
    std::abort();
  }

  std::vector<VkPhysicalDevice> devs(devCount);
  requireVk(vkEnumeratePhysicalDevices(instance, &devCount, devs.data()),
            "vkEnumeratePhysicalDevices(list) failed");

  for (auto dev : devs) {
    uint32_t g = UINT32_MAX, p = UINT32_MAX;
    if (!checkDeviceSuitable(dev, surface, g, p)) continue;

    VkPhysicalDeviceProperties pr{};
    vkGetPhysicalDeviceProperties(dev, &pr);

    physicalDevice = dev;
    graphicsFamily = g;
    presentFamily  = p;

    LOGI("Selected GPU: %s", pr.deviceName);
    return;
  }

  LOGE("No suitable GPU found (needs graphics + present)");
  std::abort();
}

void VulkanContext::createLogicalDevice() {
  float prio = 1.0f;

  std::vector<VkDeviceQueueCreateInfo> qcis;
  qcis.reserve(2);

  VkDeviceQueueCreateInfo q0{};
  q0.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
  q0.queueFamilyIndex = graphicsFamily;
  q0.queueCount = 1;
  q0.pQueuePriorities = &prio;
  qcis.push_back(q0);

  if (presentFamily != graphicsFamily) {
    VkDeviceQueueCreateInfo q1{};
    q1.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    q1.queueFamilyIndex = presentFamily;
    q1.queueCount = 1;
    q1.pQueuePriorities = &prio;
    qcis.push_back(q1);
  }

  const char* exts[] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

  VkPhysicalDeviceFeatures feats{};

  VkDeviceCreateInfo ci{};
  ci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  ci.queueCreateInfoCount = (uint32_t)qcis.size();
  ci.pQueueCreateInfos = qcis.data();
  ci.enabledExtensionCount = 1;
  ci.ppEnabledExtensionNames = exts;
  ci.pEnabledFeatures = &feats;

  requireVk(vkCreateDevice(physicalDevice, &ci, nullptr, &device),
            "vkCreateDevice failed");
}

void VulkanContext::shutdown() {
  if (device) {
    vkDestroyDevice(device, nullptr);
    device = VK_NULL_HANDLE;
  }
}
