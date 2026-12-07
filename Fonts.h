#ifndef FONT_H
#define FONT_H

#include "Mesh.h"
#include "PassInfo.hpp"
#include "Textures.hpp"
#include "Vertex.h"

// ── Per-glyph metrics + atlas UV coords
// ───────────────────────────────────────
struct GlyphInfo {
  // Pixel dimensions of the glyph bitmap
  uint32_t bitmapW = 0, bitmapH = 0;

  // Bearing: offset from the pen origin to the top-left of the bitmap (px)
  int32_t bearingX = 0, bearingY = 0;

  // How far to advance the pen after drawing this glyph (px, in 1/64 units
  // → divide by 64)
  int32_t advanceX = 0;

  // UV coordinates inside the atlas texture  [0..1]
  float u0 = 0, v0 = 0; // top-left
  float u1 = 0, v1 = 0; // bottom-right
};

class Fonts {
private:
  VulkanContext vkContext{};
  FT_Library ft{};

  static constexpr uint32_t FIRST_CHAR = 32; // space
  static constexpr uint32_t LAST_CHAR = 126; // '~'
  static constexpr uint32_t NUM_CHARS = LAST_CHAR - FIRST_CHAR + 1;

  // Pixel size used when rasterising glyphs
  uint32_t pixelHeight{64};

  Mesh<FontVertex> mesh;
  Texture texture;
  std::array<GlyphInfo, NUM_CHARS> glyphs{};
  uint32_t atlasW = 0, atlasH = 0;

  // cpu side text geometry lives here, no allocations per text
  std::array<FontVertex, MAX_TEXT_CHARS * 4> vertices{};
  std::array<uint32_t, MAX_TEXT_CHARS * 6> indices{};

  void createAtlas(const FontCreateInfo &createInfo);

public:
  Fonts();

  void init(const FontCreateInfo &createInfo);

  // returns the width of the widest line (same units as screenScale)
  float buildTextMesh(const char *text, float screenScale);

  void draw(const DrawInfo &drawInfo, PushConstantC1 &c1);

  VkImageView getImageView() { return texture.getImageView(); }
  VkSampler getSampler() { return texture.getSampler(); }

  void cleanup();
  ~Fonts();
};

#endif // !FONT_H
