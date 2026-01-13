#pragma once
#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>
#include "../../core/Types.hpp"

struct Window
{
  GLFWwindow *handle = nullptr;
  u32 width = 1280;
  u32 height = 720;

  // framebuffer (retina: pode ser diferente de width/height)
  u32 fbWidth = 1280;
  u32 fbHeight = 720;

  // flag de resize
  bool resized = false;

  // -------------------------
  // Mouse (framebuffer coords)
  // -------------------------
  double cursorX = 0.0; // window coords
  double cursorY = 0.0; // window coords

  float cursorFbX = 0.0f; // framebuffer coords
  float cursorFbY = 0.0f; // framebuffer coords

  bool mouseBtn[8] = {};
  bool mousePrev[8] = {};

  void init(u32 w, u32 h, const char *title);
  void poll();
  bool shouldClose() const;

  bool keyDown(int key) const;

  // retorna framebuffer size atual (pixels reais)
  void getFramebufferSize(u32 &outW, u32 &outH) const;

  // mouse helpers (framebuffer coords, retina-safe)
  void getMousePosFb(float &outX, float &outY) const;
  bool mouseDown(int button) const;
  bool mousePressed(int button) const;  // down now, was up
  bool mouseReleased(int button) const; // up now, was down

  VkSurfaceKHR createSurface(VkInstance instance) const;

  void shutdown();

private:
  static void framebufferResizeCallback(GLFWwindow *window, int w, int h);
};
