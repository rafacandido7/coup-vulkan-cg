
#pragma once
#include <cstdint>

struct VulkanContext;
struct Renderer2D;
struct Window;

struct Scene {
  virtual ~Scene() = default;

  virtual void init(VulkanContext &vk) = 0;
  virtual void shutdown(VulkanContext &vk) = 0;

  virtual void update(Window &win, float dt) = 0;

  virtual void render(Renderer2D &r2d, VulkanContext &vk, uint32_t fbW,
                      uint32_t fbH) = 0;
};
