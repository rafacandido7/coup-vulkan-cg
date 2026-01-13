#include "engine/window/Window.hpp"
#include "engine/vulkan/VulkanContext.hpp"
#include "engine/vulkan/Renderer2D.hpp"
#include "core/Log.hpp"
#include "core/Types.hpp"

#include "game/SceneCoup.hpp"

#include <GLFW/glfw3.h>
#include <vulkan/vulkan.h>
#include <cstdlib>

static void requireVk(VkResult r, const char* msg) {
  if (r != VK_SUCCESS) {
    LOGE("%s (VkResult=%d)", msg, (int)r);
    std::abort();
  }
}

static VkInstance createInstance() {
  VkApplicationInfo app{};
  app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  app.pApplicationName = "coup-vulkan";
  app.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
  app.pEngineName = "coup";
  app.engineVersion = VK_MAKE_VERSION(1, 0, 0);
  app.apiVersion = VK_API_VERSION_1_0;

  uint32_t extCount = 0;
  const char** exts = glfwGetRequiredInstanceExtensions(&extCount);
  if (!exts || extCount == 0) {
    LOGE("glfwGetRequiredInstanceExtensions returned none");
    std::abort();
  }

  VkInstanceCreateInfo ci{};
  ci.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  ci.pApplicationInfo = &app;
  ci.enabledExtensionCount = extCount;
  ci.ppEnabledExtensionNames = exts;

  VkInstance inst = VK_NULL_HANDLE;
  requireVk(vkCreateInstance(&ci, nullptr, &inst), "vkCreateInstance failed");
  LOGI("Vulkan instance created");
  return inst;
}

static void waitValidFramebuffer(Window& win, u32& fbW, u32& fbH) {
  fbW = 0; fbH = 0;
  while (fbW == 0 || fbH == 0) {
    win.poll();
    win.getFramebufferSize(fbW, fbH);
  }
}

int main() {
  Window win;
  win.init(1440, 900, "coup-vulkan");

  u32 fbW = 0, fbH = 0;
  waitValidFramebuffer(win, fbW, fbH);

  VkInstance instance = createInstance();
  VkSurfaceKHR surface = win.createSurface(instance);

  VulkanContext vk;
  vk.init(instance, surface);

  Renderer2D r2d;
  r2d.init(vk, surface, (uint32_t)fbW, (uint32_t)fbH);

  SceneCoup scene;
  scene.init(vk);

  double lastT = glfwGetTime();

  while (!win.shouldClose()) {
    win.poll();

    win.getFramebufferSize(fbW, fbH);
    if (fbW == 0 || fbH == 0) continue;

    const double now = glfwGetTime();
    const float dt = (float)(now - lastT);
    lastT = now;

    scene.update(win, dt);
    scene.render(r2d, vk, (uint32_t)fbW, (uint32_t)fbH);
  }

  vkDeviceWaitIdle(vk.device);

  scene.shutdown(vk);
  r2d.shutdown(vk);
  vk.shutdown();

  vkDestroySurfaceKHR(instance, surface, nullptr);
  vkDestroyInstance(instance, nullptr);

  win.shutdown();
  return 0;
}
