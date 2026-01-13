#include "Window.hpp"
#include "../../core/Log.hpp"
#include <cstdlib>
#include <cstring>

static void require(bool ok, const char *msg) {
  if (!ok) {
    LOGE("%s", msg);
    std::abort();
  }
}

void Window::framebufferResizeCallback(GLFWwindow *window, int w, int h) {
  auto *self = reinterpret_cast<Window *>(glfwGetWindowUserPointer(window));
  if (!self)
    return;

  self->fbWidth = (u32)((w > 0) ? w : 0);
  self->fbHeight = (u32)((h > 0) ? h : 0);
  self->resized = true;
}

void Window::init(u32 w, u32 h, const char *title) {
  width = w;
  height = h;

  require(glfwInit(), "GLFW init failed");
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

  handle = glfwCreateWindow((int)width, (int)height, title, nullptr, nullptr);
  require(handle != nullptr, "GLFW window create failed");

  glfwSetWindowUserPointer(handle, this);

  int fbw = 0, fbh = 0;
  glfwGetFramebufferSize(handle, &fbw, &fbh);
  fbWidth = (u32)fbw;
  fbHeight = (u32)fbh;

  glfwSetFramebufferSizeCallback(handle, &Window::framebufferResizeCallback);

  std::memset(mouseBtn, 0, sizeof(mouseBtn));
  std::memset(mousePrev, 0, sizeof(mousePrev));
  glfwGetCursorPos(handle, &cursorX, &cursorY);

  int ww = 0, wh = 0;
  glfwGetWindowSize(handle, &ww, &wh);

  float sx = (ww > 0) ? (float)fbWidth / (float)ww : 1.0f;
  float sy = (wh > 0) ? (float)fbHeight / (float)wh : 1.0f;

  cursorFbX = (float)cursorX * sx;

  cursorFbY = (float)fbHeight - (float)cursorY * sy;
}

void Window::poll() {
  std::memcpy(mousePrev, mouseBtn, sizeof(mouseBtn));

  glfwPollEvents();

  if (!handle)
    return;

  glfwGetCursorPos(handle, &cursorX, &cursorY);

  mouseBtn[GLFW_MOUSE_BUTTON_LEFT] =
      (glfwGetMouseButton(handle, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
  mouseBtn[GLFW_MOUSE_BUTTON_RIGHT] =
      (glfwGetMouseButton(handle, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS);

  int ww = 0, wh = 0;
  int fbw = 0, fbh = 0;
  glfwGetWindowSize(handle, &ww, &wh);
  glfwGetFramebufferSize(handle, &fbw, &fbh);

  float sx = (ww > 0) ? (float)fbw / (float)ww : 1.0f;
  float sy = (wh > 0) ? (float)fbh / (float)wh : 1.0f;

  cursorFbX = (float)cursorX * sx;

  cursorFbY = (float)fbh - (float)cursorY * sy;
}

bool Window::shouldClose() const { return glfwWindowShouldClose(handle); }

bool Window::keyDown(int key) const {
  if (!handle)
    return false;
  return glfwGetKey(handle, key) == GLFW_PRESS;
}

void Window::getMousePosFb(float &outX, float &outY) const {
  outX = cursorFbX;
  outY = cursorFbY;
}

bool Window::mouseDown(int button) const {
  if (button < 0 || button >= 8)
    return false;
  return mouseBtn[button];
}

bool Window::mousePressed(int button) const {
  if (button < 0 || button >= 8)
    return false;
  return mouseBtn[button] && !mousePrev[button];
}

bool Window::mouseReleased(int button) const {
  if (button < 0 || button >= 8)
    return false;
  return !mouseBtn[button] && mousePrev[button];
}

void Window::getFramebufferSize(u32 &outW, u32 &outH) const {
  if (!handle) {
    outW = 0;
    outH = 0;
    return;
  }
  int w = 0, h = 0;
  glfwGetFramebufferSize(handle, &w, &h);
  outW = (u32)((w > 0) ? w : 0);
  outH = (u32)((h > 0) ? h : 0);
}

VkSurfaceKHR Window::createSurface(VkInstance instance) const {
  VkSurfaceKHR surface{};
  VkResult r = glfwCreateWindowSurface(instance, handle, nullptr, &surface);
  require(r == VK_SUCCESS, "glfwCreateWindowSurface failed");
  return surface;
}

void Window::shutdown() {
  if (handle) {
    glfwDestroyWindow(handle);
    handle = nullptr;
  }
  glfwTerminate();
}
