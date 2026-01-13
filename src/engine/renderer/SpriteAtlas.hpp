#pragma once
#include <cstdint>

struct UVRect {
  float u0, v0, u1, v1;
};

struct SpriteAtlas {
  uint32_t W = 1;
  uint32_t H = 1;

  SpriteAtlas() = default;
  SpriteAtlas(uint32_t w, uint32_t h) : W(w), H(h) {}

  UVRect uvFromPixels(uint32_t x, uint32_t y, uint32_t w, uint32_t h) const {
    const float invW = (W > 0) ? (1.0f / (float)W) : 1.0f;
    const float invH = (H > 0) ? (1.0f / (float)H) : 1.0f;

    UVRect r{};
    r.u0 = (float)x * invW;
    r.v0 = (float)y * invH;
    r.u1 = (float)(x + w) * invW;
    r.v1 = (float)(y + h) * invH;
    return r;
  }

  // Use SOMENTE se o atlas ficar invertido no eixo Y.
  UVRect uvFromPixels_FlipV(uint32_t x, uint32_t y, uint32_t w, uint32_t h) const {
    const float invW = (W > 0) ? (1.0f / (float)W) : 1.0f;
    const float invH = (H > 0) ? (1.0f / (float)H) : 1.0f;

    UVRect r{};
    r.u0 = (float)x * invW;
    r.u1 = (float)(x + w) * invW;

    const float vTop = (float)y * invH;
    const float vBottom = (float)(y + h) * invH;

    r.v0 = 1.0f - vBottom;
    r.v1 = 1.0f - vTop;
    return r;
  }
};
