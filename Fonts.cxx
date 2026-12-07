#include "Fonts.h"

#include <algorithm>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>

Fonts::Fonts() {}

void Fonts::init(const FontCreateInfo &createInfo) {
  vkContext = createInfo.vkContext;
  ft = createInfo.ft;
  pixelHeight = createInfo.pixelHeight;

  MeshCreateInfo meshInfo{};
  meshInfo.vkContext = vkContext;
  meshInfo.vertexCapacity = MAX_TEXT_CHARS * 4;
  meshInfo.indexCapacity = MAX_TEXT_CHARS * 6;
  mesh.init(meshInfo);

  createAtlas(createInfo);
}

// ─────────────────────────────────────────────────────────────────────────────
// createAtlas
// the glyphs are blitted straight into the texture's staging memory, so there
// is no cpu side copy of the atlas
// ─────────────────────────────────────────────────────────────────────────────
void Fonts::createAtlas(const FontCreateInfo &createInfo) {
  // ── 1. Load face ─────────────────────────────────────────────────────────
  FT_Face face;
  if (FT_New_Face(ft, createInfo.fontPath, 0, &face))
    throw std::runtime_error(std::string("FreeType: failed to load font: ") +
                             createInfo.fontPath);

  FT_Set_Pixel_Sizes(face, 0, pixelHeight);

  // ── 2. First pass: measure atlas ─────────────────────────────────────────
  uint32_t totalWidth = 0;
  uint32_t maxHeight = 0;

  for (uint32_t c = FIRST_CHAR; c <= LAST_CHAR; ++c) {
    if (FT_Load_Char(face, c, FT_LOAD_RENDER)) {
      std::cerr << "FreeType: failed to load glyph '" << (char)c << "'\n";
      continue;
    }
    totalWidth += face->glyph->bitmap.width + 1;
    maxHeight = std::max(maxHeight, face->glyph->bitmap.rows);
  }

  atlasW = totalWidth;
  atlasH = maxHeight;

  // ── 3. Blank R8 texture, the R channel is swizzled into all four channels
  // so sampling .r in the shader returns the greyscale coverage
  TextureCreateInfo textureInfo{};
  textureInfo.vkContext = vkContext;
  textureInfo.width = atlasW;
  textureInfo.height = atlasH;
  textureInfo.format = VK_FORMAT_R8_UNORM;
  textureInfo.bytesPerPixel = 1;
  textureInfo.filter = createInfo.filter;
  textureInfo.components.r = VK_COMPONENT_SWIZZLE_R;
  textureInfo.components.g = VK_COMPONENT_SWIZZLE_R;
  textureInfo.components.b = VK_COMPONENT_SWIZZLE_R;
  textureInfo.components.a = VK_COMPONENT_SWIZZLE_R;
  texture.init(textureInfo);

  uint8_t *atlasPixels = static_cast<uint8_t *>(texture.getUploadPointer());

  // ── 4. Second pass: blit + record metrics ─────────────────────────────────
  uint32_t penX = 0;

  for (uint32_t c = FIRST_CHAR; c <= LAST_CHAR; ++c) {
    if (FT_Load_Char(face, c, FT_LOAD_RENDER))
      continue;

    FT_GlyphSlot g = face->glyph;
    uint32_t bw = g->bitmap.width;
    uint32_t bh = g->bitmap.rows;
    int pitch = g->bitmap.pitch;

    for (uint32_t row = 0; row < bh; ++row) {
      uint8_t *src = g->bitmap.buffer + row * pitch;
      uint8_t *dest = atlasPixels + row * atlasW + penX;
      memcpy(dest, src, bw);
    }

    GlyphInfo &info = glyphs[c - FIRST_CHAR];
    info.bitmapW = bw;
    info.bitmapH = bh;
    info.bearingX = g->bitmap_left;
    info.bearingY = g->bitmap_top;
    info.advanceX = static_cast<int32_t>(g->advance.x);

    info.u0 = static_cast<float>(penX) / static_cast<float>(atlasW);
    info.v0 = 0.0f;
    info.u1 = static_cast<float>(penX + bw) / static_cast<float>(atlasW);
    info.v1 = static_cast<float>(bh) / static_cast<float>(atlasH);

    penX += bw + 1;
  }

  FT_Done_Face(face);

  // ── 5. Upload ─────────────────────────────────────────────────────────────
  texture.submitUpload();
}

// ─────────────────────────────────────────────────────────────────────────────
// buildTextMesh
// ─────────────────────────────────────────────────────────────────────────────
float Fonts::buildTextMesh(const char *text, float screenScale) {
  const float px2ws = screenScale / static_cast<float>(pixelHeight);
  // Line height: full pixel height plus a small gap, converted to world space
  const float lineHeight = static_cast<float>(pixelHeight) * px2ws * 1.2f;

  uint32_t vertexCount = 0;
  uint32_t indexCount = 0;

  float penX = 0.0f;
  float penY = 0.0f;    // advances downward on each \n
  float maxPenX = 0.0f; // track the widest line for the return value

  for (const char *it = text; *it != '\0'; ++it) {
    uint32_t c = static_cast<unsigned char>(*it);

    if (c == '\n') {
      maxPenX = std::max(maxPenX, penX);
      penX = 0.0f;
      penY += lineHeight;
      continue;
    }

    if (c < FIRST_CHAR || c > LAST_CHAR)
      continue;

    const GlyphInfo &g = glyphs[c - FIRST_CHAR];

    if (g.bitmapW == 0 || g.bitmapH == 0) {
      penX += static_cast<float>(g.advanceX) / 64.0f * px2ws;
      continue;
    }

    if (vertexCount + 4 > vertices.size())
      break; // out of room (raise MAX_TEXT_CHARS)

    float x0 = penX + static_cast<float>(g.bearingX) * px2ws;
    float x1 = x0 + static_cast<float>(g.bitmapW) * px2ws;

    float y0 = penY + (-static_cast<float>(g.bearingY) * px2ws);
    float y1 = penY + (static_cast<float>(g.bitmapH - g.bearingY) * px2ws);

    uint32_t base = vertexCount;

    vertices[vertexCount++] = FontVertex{{x0, y0, 0.f}, {g.u0, g.v0}}; // TL
    vertices[vertexCount++] = FontVertex{{x1, y0, 0.f}, {g.u1, g.v0}}; // TR
    vertices[vertexCount++] = FontVertex{{x1, y1, 0.f}, {g.u1, g.v1}}; // BR
    vertices[vertexCount++] = FontVertex{{x0, y1, 0.f}, {g.u0, g.v1}}; // BL

    indices[indexCount++] = base + 0;
    indices[indexCount++] = base + 1;
    indices[indexCount++] = base + 2;
    indices[indexCount++] = base + 2;
    indices[indexCount++] = base + 3;
    indices[indexCount++] = base + 0;

    penX += static_cast<float>(g.advanceX) / 64.0f * px2ws;
  }

  maxPenX = std::max(maxPenX, penX); // account for the last (or only) line

  mesh.upload(std::span<const FontVertex>(vertices.data(), vertexCount),
              std::span<const uint32_t>(indices.data(), indexCount));

  return maxPenX;
}

void Fonts::draw(const DrawInfo &drawInfo, PushConstantC1 &c1) {
  mesh.draw(drawInfo, &c1, sizeof(PushConstantC1), VK_SHADER_STAGE_VERTEX_BIT);
}

// ─────────────────────────────────────────────────────────────────────────────
void Fonts::cleanup() {
  mesh.cleanup();
  texture.cleanup();
}

Fonts::~Fonts() {}
