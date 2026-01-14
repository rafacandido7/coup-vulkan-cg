#pragma once
#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>
#include "../../core/Types.hpp"

struct Window
{
  GLFWwindow *handle = nullptr;
  u32 width = 1280;
  u32 height = 720;

  
  u32 fbWidth = 1280;
  u32 fbHeight = 720;

  
  bool resized = false;

  
  
  
  double cursorX = 0.0; 
  double cursorY = 0.0; 

  float cursorFbX = 0.0f; 
  float cursorFbY = 0.0f; 

  bool mouseBtn[8] = {};
  bool mousePrev[8] = {};

  void init(u32 w, u32 h, const char *title);
  void poll();
  bool shouldClose() const;

  bool keyDown(int key) const;

  
  void getFramebufferSize(u32 &outW, u32 &outH) const;

  
  void getMousePosFb(float &outX, float &outY) const;
  bool mouseDown(int button) const;
  bool mousePressed(int button) const;  
  bool mouseReleased(int button) const; 

  VkSurfaceKHR createSurface(VkInstance instance) const;

  void shutdown();

private:
  static void framebufferResizeCallback(GLFWwindow *window, int w, int h);
};
