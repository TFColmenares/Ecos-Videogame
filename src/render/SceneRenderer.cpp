#include "ecos/render/SceneRenderer.hpp"

#include <SFML/OpenGL.hpp>
#include <SFML/Window/Window.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>

#include "ecos/core/Leaderboard.hpp"
#include "ecos/render/EchoPulse.hpp"
#include "ecos/world/Levels.hpp"
#include "ecos/world/TileMap.hpp"

namespace ecos {
namespace {

constexpr float kCameraHalfHeight = 315.f;
constexpr float kCameraMinHalfWidth = 235.f;
constexpr float kCameraTilt = 32.f;
constexpr float kWallHeight = 30.f;
constexpr float kTile = TileMap::kTileSize;
constexpr float kTau = 6.283185307f;

void setColor(sf::Color color, float light = 1.f) {
    glColor4ub(static_cast<GLubyte>(color.r * light),
               static_cast<GLubyte>(color.g * light),
               static_cast<GLubyte>(color.b * light), color.a);
}

void vertex(sf::Vector2f point, float height) {
    // El eje Y del mapa crece hacia el sur. OpenGL lo proyecta hacia abajo.
    glVertex3f(point.x, -point.y, height);
}

sf::Color floorColor(bool alternate) {
    return alternate ? sf::Color(39, 49, 57) : sf::Color(35, 45, 53);
}

sf::Color revealColor(sf::Color base, sf::Color target, float visibility) {
    return {
        static_cast<std::uint8_t>(base.r + visibility * (target.r - base.r)),
        static_cast<std::uint8_t>(base.g + visibility * (target.g - base.g)),
        static_cast<std::uint8_t>(base.b + visibility * (target.b - base.b)),
        static_cast<std::uint8_t>(255.f * visibility)
    };
}

void pushModelTransform(sf::Vector2f position, sf::Vector2f facing) {
    // Los modelos miran hacia +Y del mapa y OpenGL invierte ese eje.
    constexpr float degreesPerRadian = 360.f / kTau;
    const float angle = std::atan2(facing.x, facing.y) * degreesPerRadian;
    glPushMatrix();
    glTranslatef(position.x, -position.y, 0.f);
    glRotatef(angle, 0.f, 0.f, 1.f);
}

using Corners = std::array<sf::Vector2f, 4>;

Corners rectangle(sf::Vector2f center, sf::Vector2f size) {
    const sf::Vector2f half = size * 0.5f;
    return {center - half, center + sf::Vector2f{half.x, -half.y},
            center + half, center + sf::Vector2f{-half.x, half.y}};
}

void plate(sf::Vector2f center, sf::Vector2f size, float elevation, sf::Color color) {
    glBegin(GL_QUADS);
    setColor(color);
    for (const sf::Vector2f point : rectangle(center, size)) vertex(point, elevation);
    glEnd();
}

void solid(sf::Vector2f center, sf::Vector2f baseSize, float baseHeight,
           float height, sf::Color color, float topScale = 1.f) {
    const auto base = rectangle(center, baseSize);
    const auto top = rectangle(center, baseSize * topScale);
    const float topHeight = baseHeight + height;
    const std::array<float, 4> sideLight{0.58f, 0.72f, 0.80f, 0.66f};

    glBegin(GL_QUADS);
    setColor(color);
    for (const sf::Vector2f point : top) vertex(point, topHeight);

    for (std::size_t i = 0; i < base.size(); ++i) {
        const std::size_t next = (i + 1) % base.size();
        setColor(color, sideLight[i]);
        vertex(base[i], baseHeight);
        vertex(base[next], baseHeight);
        vertex(top[next], topHeight);
        vertex(top[i], topHeight);
    }
    glEnd();
}

struct Glyph {
    char32_t letter;
    std::array<std::uint8_t, 7> rows;
};

// Fuente de 5 por 7 para los textos de la interfaz.
constexpr Glyph kGlyphs[] = {
    {'0', {0b01110, 0b10001, 0b10011, 0b10101, 0b11001, 0b10001, 0b01110}},
    {'-', {0b00000, 0b00000, 0b00000, 0b11111, 0b00000, 0b00000, 0b00000}},
    {':', {0b00000, 0b00100, 0b00100, 0b00000, 0b00100, 0b00100, 0b00000}},
    {'.', {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00100, 0b00100}},
    {'K', {0b10001, 0b10010, 0b10100, 0b11000, 0b10100, 0b10010, 0b10001}},
    {'Z', {0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b11111}},
    {U'\u00c1', {0b00110, 0b01000, 0b01110, 0b10001, 0b11111, 0b10001, 0b10001}},
    {U'\u00c9', {0b00110, 0b01000, 0b11111, 0b10000, 0b11110, 0b10000, 0b11111}},
    {U'\u00cd', {0b00110, 0b01000, 0b11111, 0b00100, 0b00100, 0b00100, 0b11111}},
    {U'\u00d3', {0b00110, 0b01000, 0b01110, 0b10001, 0b10001, 0b10001, 0b01110}},
    {U'\u00da', {0b00110, 0b01000, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110}},
    {U'\u00dc', {0b01010, 0b00000, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110}},
    {U'\u00d1', {0b01010, 0b10100, 0b10001, 0b11001, 0b10101, 0b10011, 0b10001}},
    {'1', {0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110}},
    {'2', {0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b01000, 0b11111}},
    {'3', {0b11110, 0b00001, 0b00001, 0b01110, 0b00001, 0b00001, 0b11110}},
    {'4', {0b10010, 0b10010, 0b10010, 0b11111, 0b00010, 0b00010, 0b00010}},
    {'5', {0b11111, 0b10000, 0b10000, 0b11110, 0b00001, 0b00001, 0b11110}},
    {'6', {0b01110, 0b10000, 0b10000, 0b11110, 0b10001, 0b10001, 0b01110}},
    {'7', {0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b01000, 0b01000}},
    {'8', {0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110}},
    {'9', {0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00001, 0b01110}},
    {'A', {0b01110, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001}},
    {'B', {0b11110, 0b10001, 0b10001, 0b11110, 0b10001, 0b10001, 0b11110}},
    {'C', {0b01111, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b01111}},
    {'D', {0b11110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b11110}},
    {'E', {0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b11111}},
    {'F', {0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b10000}},
    {'G', {0b01111, 0b10000, 0b10000, 0b10011, 0b10001, 0b10001, 0b01111}},
    {'H', {0b10001, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001}},
    {'I', {0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b11111}},
    {'J', {0b00111, 0b00010, 0b00010, 0b00010, 0b00010, 0b10010, 0b01100}},
    {'L', {0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b11111}},
    {'M', {0b10001, 0b11011, 0b10101, 0b10101, 0b10001, 0b10001, 0b10001}},
    {'N', {0b10001, 0b11001, 0b11001, 0b10101, 0b10011, 0b10011, 0b10001}},
    {'O', {0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110}},
    {'P', {0b11110, 0b10001, 0b10001, 0b11110, 0b10000, 0b10000, 0b10000}},
    {'Q', {0b01110, 0b10001, 0b10001, 0b10001, 0b10101, 0b10010, 0b01101}},
    {'R', {0b11110, 0b10001, 0b10001, 0b11110, 0b10100, 0b10010, 0b10001}},
    {'S', {0b01111, 0b10000, 0b10000, 0b01110, 0b00001, 0b00001, 0b11110}},
    {'T', {0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100}},
    {'U', {0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110}},
    {'V', {0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01010, 0b00100}},
    {'W', {0b10001, 0b10001, 0b10001, 0b10101, 0b10101, 0b11011, 0b10001}},
    {'X', {0b10001, 0b10001, 0b01010, 0b00100, 0b01010, 0b10001, 0b10001}},
    {'Y', {0b10001, 0b10001, 0b01010, 0b00100, 0b00100, 0b00100, 0b00100}}
};

template <typename Character>
void drawGlyphs(std::basic_string_view<Character> text, float top, float pixelSize,
                sf::Color color, float centerX) {
    float x = centerX -(static_cast<float>(text.size()) * 6.f - 1.f) * pixelSize * 0.5f;
    glBegin(GL_QUADS);
    setColor(color);
    for (const char32_t letter : text) {
        for (const Glyph& glyph : kGlyphs) {
            if (glyph.letter != letter) continue;
            for (std::size_t row = 0; row < glyph.rows.size(); ++row) {
                for (int column = 0; column < 5; ++column) {
                    if ((glyph.rows[row] & (0b10000 >> column)) == 0) continue;
                    const sf::Vector2f center{x + (column + 0.5f) * pixelSize,
                                              top + (row + 0.5f) * pixelSize};
                    for (const auto corner : rectangle(center, {pixelSize, pixelSize})) {
                        vertex(corner, 0.f);
                    }
                }
            }
            break;
        }
        x += pixelSize * 6.f;
    }
    glEnd();
}

void drawText(std::string_view text, float top, float pixelSize, sf::Color color,
              float centerX = 0.f) {
    drawGlyphs(text, top, pixelSize, color, centerX);
}

void drawText(std::u32string_view text, float top, float pixelSize, sf::Color color,
              float centerX = 0.f) {
    drawGlyphs(text, top, pixelSize, color, centerX);
}

sf::Vector2f sceneHalfSize(sf::Vector2u windowSize) {
    const float aspect = static_cast<float>(windowSize.x) / windowSize.y;
    const float halfHeight = std::max(kCameraHalfHeight, kCameraMinHalfWidth / aspect);
    return {halfHeight * aspect, halfHeight};
}

void beginForeground(sf::Vector2f halfSize) {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(-halfSize.x, halfSize.x, -halfSize.y, halfSize.y, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

sf::Vector2f beginOverlay(sf::Vector2u windowSize) {
    const float scale = std::min(windowSize.x / 720.f, windowSize.y / 440.f);
    const sf::Vector2f halfSize{windowSize.x / (2.f * scale), windowSize.y / (2.f * scale)};
    beginForeground(halfSize);
    return halfSize;
}

void endOverlay() {
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

}  // namespace

bool SceneRenderer::beginFrame(sf::Window& window, sf::Vector2f cameraTarget) const {
    const auto size = window.getSize();
    if (size.x == 0 || size.y == 0 || !window.setActive()) return false;

    glViewport(0, 0, static_cast<GLsizei>(size.x), static_cast<GLsizei>(size.y));
    glClearColor(0.035f, 0.043f, 0.057f, 1.f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const auto halfSize = sceneHalfSize(size);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-halfSize.x, halfSize.x, -halfSize.y, halfSize.y, 1.0, 4000.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.f, 0.f, -1800.f);
    glRotatef(-kCameraTilt, 1.f, 0.f, 0.f);
    glTranslatef(-cameraTarget.x, cameraTarget.y, 0.f);
    return true;
}

void SceneRenderer::drawFloor(sf::Vector2f center, bool alternate) const {
    plate(center, {kTile - 1.f, kTile - 1.f}, 0.f, floorColor(alternate));
}

void SceneRenderer::drawWall(sf::Vector2f center, bool alternate, float visibility) const {
    if (visibility < 1.f) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    const auto floor = floorColor(alternate);
    const float baseHeight = (kWallHeight - 4.f) * visibility;
    solid(center, {kTile, kTile}, 0.f, baseHeight,
          revealColor(floor, {75, 115, 138}, visibility));
    solid(center, {kTile - 1.f, kTile - 1.f}, baseHeight, 4.f * visibility,
          revealColor(floor, {137, 206, 226}, visibility), 0.93f);
    if (visibility < 1.f) glDisable(GL_BLEND);
}

void SceneRenderer::drawDoor(sf::Vector2f center, bool open, bool alternate, float visibility) const {
    if (visibility < 1.f) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    const auto floor = floorColor(alternate);
    const auto color = [&](sf::Color target) { return revealColor(floor, target, visibility); };
    const sf::Color signal = open ? sf::Color(82, 211, 156) : color({230, 154, 62});
    plate(center, {kTile, 22.f}, 0.3f, color({61, 73, 80}));

    for (const float side : {-1.f, 1.f}) {
        const sf::Vector2f post = center + sf::Vector2f{side * 28.f, 0.f};
        solid(post, {7.f, 18.f}, 0.f, 29.f * visibility, color({88, 104, 113}));
        plate(post, {5.f, 13.f}, 29.f * visibility + 0.1f, signal);
    }

    if (open) {
        plate(center, {47.f, 3.f}, 0.5f, signal);
    } else {
        solid(center, {50.f, 13.f}, 0.f, 25.f * visibility, color({141, 103, 61}));
        for (const float offset : {-17.f, -8.5f, 0.f, 8.5f, 17.f}) {
            plate(center + sf::Vector2f{offset, 0.f}, {3.5f, 11.f},
                  25.f * visibility + 0.1f, signal);
        }
    }
    if (visibility < 1.f) glDisable(GL_BLEND);
}

void SceneRenderer::drawExit(sf::Vector2f center) const {
    const sf::Color light(118, 229, 223);
    plate(center, {46.f, 40.f}, 0.25f, {38, 114, 120});
    plate(center + sf::Vector2f{0.f, -14.f}, {32.f, 3.f}, 0.5f, light);
    plate(center + sf::Vector2f{0.f, 14.f}, {32.f, 3.f}, 0.5f, light);
    glBegin(GL_TRIANGLES);
    setColor(light);
    vertex(center + sf::Vector2f{-10.f, -7.f}, 0.5f);
    vertex(center + sf::Vector2f{10.f, -7.f}, 0.5f);
    vertex(center + sf::Vector2f{0.f, 8.f}, 0.5f);
    glEnd();
}

void SceneRenderer::drawPlayer(sf::Vector2f position, sf::Vector2f facing, MovementPose pose) const {
    const sf::Color suit(82, 162, 209);
    const sf::Color boots(42, 78, 114);
    pushModelTransform(position, facing);
    plate({}, {28.f, 22.f}, 0.2f, {24, 33, 43});

    for (const float side : {-1.f, 1.f}) {
        const float stride = side * pose.swing;
        solid({side * 6.f, 2.f + stride}, {8.f, 12.f}, std::max(0.f, stride) * 0.32f, 10.f, boots);
        solid({side * 11.f, pose.lean - stride * 0.7f}, {6.f, 11.f},
              7.f + pose.lift, 14.f, suit);
    }

    solid({0.f, pose.lean}, {18.f, 13.f}, 9.f + pose.lift, 15.f, suit);
    solid({0.f, -8.f + pose.lean}, {15.f, 7.f}, 9.f + pose.lift, 14.f, boots, 0.9f);
    solid({0.f, pose.lean}, {14.f, 13.f}, 24.f + pose.lift, 10.f, {145, 203, 231}, 0.78f);
    solid({0.f, 6.5f + pose.lean}, {11.f, 3.f}, 27.f + pose.lift, 5.f, {45, 96, 136});
    plate({0.f, 7.f + pose.lean}, {8.f, 1.5f}, 32.1f + pose.lift, {162, 231, 249});
    glPopMatrix();
}

void SceneRenderer::drawCreature(sf::Vector2f position, sf::Vector2f facing,
                                 sf::Color stateColor, float echoVisibility, MovementPose pose) const {
    const auto alpha = static_cast<std::uint8_t>(255.f * echoVisibility);
    if (alpha == 0) return;
    const sf::Color body(100, 88, 105, alpha);
    const sf::Color limbs(80, 71, 86, alpha);
    stateColor.a = alpha;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    pushModelTransform(position, facing);
    plate({}, {34.f, 33.f}, 0.25f, {23, 25, 34, alpha});

    for (const float side : {-1.f, 1.f}) {
        const float stride = side * pose.swing;
        solid({side * 13.f, 9.f + stride}, {7.f, 10.f},
              std::max(0.f, stride) * 0.32f, 18.f, limbs, 0.75f);
        solid({side * 8.f, -11.f - stride}, {8.f, 10.f},
              std::max(0.f, -stride) * 0.32f, 16.f, limbs, 0.8f);
        solid({side * 11.f, 2.f + pose.lean}, {10.f, 11.f}, 15.f + pose.lift, 8.f, body, 0.85f);
    }

    solid({0.f, pose.lean}, {19.f, 24.f}, 12.f + pose.lift, 15.f, body, 0.72f);
    solid({0.f, 12.f + pose.lean}, {12.f, 11.f}, 13.f + pose.lift, 9.f, {188, 177, 203, alpha}, 0.83f);
    solid({0.f, -3.f + pose.lean}, {8.f, 16.f}, 26.f + pose.lift, 5.f, stateColor, 0.63f);
    glPopMatrix();
    glDisable(GL_BLEND);
}

void SceneRenderer::drawKey(sf::Vector2f position, float visibility) const {
    const auto alpha = static_cast<std::uint8_t>(255.f * visibility);
    if (alpha == 0) return;
    if (alpha < 255) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    const sf::Color brass(244, 194, 78, alpha);
    plate(position, {25.f, 14.f}, 0.2f, {43, 39, 31, alpha});
    solid(position + sf::Vector2f{-8.f, -4.f}, {9.f, 2.5f}, 3.f, 4.f, brass);
    solid(position + sf::Vector2f{-8.f, 4.f}, {9.f, 2.5f}, 3.f, 4.f, brass);
    solid(position + sf::Vector2f{-13.f, 0.f}, {2.5f, 10.f}, 3.f, 4.f, brass);
    solid(position + sf::Vector2f{3.f, 0.f}, {19.f, 3.5f}, 3.f, 4.f, brass);
    solid(position + sf::Vector2f{10.f, 4.f}, {4.f, 5.f}, 3.f, 4.f, brass);
    if (alpha < 255) glDisable(GL_BLEND);
}

void SceneRenderer::drawSwitch(sf::Vector2f position, bool pressed, int id, float visibility) const {
    const auto alpha = static_cast<std::uint8_t>(255.f * visibility);
    if (alpha == 0) return;
    if (alpha < 255) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    const auto signal = pressed ? sf::Color(76, 217, 156, alpha) : sf::Color(222, 176, 97, alpha);
    const float buttonHeight = pressed ? 2.f : 5.f;
    solid(position, {27.f, 25.f}, 0.f, 5.f, {102, 115, 124, alpha}, 0.9f);
    solid(position, {16.f, 15.f}, 5.f, buttonHeight, signal, 0.83f);

    // Los trazos indican el orden aunque los botones esten separados.
    if (id >= 0 && id <= 4) {
        const float spacing = id < 3 ? 4.f : 2.6f;
        for (int mark = 0; mark <= id; ++mark) {
            const float offset = (mark - id * 0.5f) * spacing;
            plate(position + sf::Vector2f{offset, 0.f}, {id < 3 ? 2.f : 1.5f, 7.f}, 5.1f + buttonHeight,
                  {42, 48, 56, alpha});
        }
    }
    if (alpha < 255) glDisable(GL_BLEND);
}

void SceneRenderer::drawFog(sf::Vector2u windowSize, float elapsedTime, float viewRange) const {
    if (windowSize.x == 0 || windowSize.y == 0) return;

    const auto halfSize = sceneHalfSize(windowSize);
    const float slope = std::cos(kCameraTilt * kTau / 360.f);
    const float edge = std::hypot(halfSize.x, halfSize.y / slope) * 1.2f;
    const float phase = elapsedTime * 0.45f;
    struct FogBand {
        float radius;
        sf::Color color;
    };
    const std::array<FogBand, 7> bands{{
        {0.f, {11, 16, 25, 58}},
        {viewRange * 0.22f, {14, 20, 30, 85}},
        {viewRange * 0.45f, {21, 30, 43, 130}},
        {viewRange * 0.69f, {26, 37, 50, 172}},
        {viewRange * 0.85f, {22, 32, 44, 210}},
        {viewRange, {17, 26, 37, 255}},
        {edge, {9, 13, 20, 255}}
    }};

    beginForeground(halfSize);
    constexpr int segments = 96;
    for (std::size_t band = 1; band < bands.size(); ++band) {
        glBegin(GL_QUAD_STRIP);
        for (int segment = 0; segment <= segments; ++segment) {
            const float angle = kTau * static_cast<float>(segment) / segments;
            const sf::Vector2f direction{std::cos(angle), std::sin(angle) * slope};
            const float drift = 1.f + 0.07f * std::sin(3.f * angle + phase) +
                                      0.035f * std::cos(5.f * angle - phase);
            const auto paintEdge = [&](const FogBand& edgeBand) {
                const float radius = edgeBand.radius < viewRange
                                         ? edgeBand.radius * drift : edgeBand.radius;
                setColor(edgeBand.color);
                vertex(direction * radius, 0.f);
            };
            paintEdge(bands[band - 1]);
            paintEdge(bands[band]);
        }
        glEnd();
    }
    endOverlay();
}

void SceneRenderer::drawEcho(sf::Vector2f origin, float radius, float opacity) const {
    if (radius <= 0.f || opacity <= 0.f) return;

    constexpr int segments = 96;
    const float inner = std::max(0.f, radius - 3.f);
    const auto alpha = static_cast<std::uint8_t>(190.f * opacity);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glBegin(GL_QUAD_STRIP);
    setColor({117, 203, 255, alpha});
    for (int i = 0; i <= segments; ++i) {
        const float angle = kTau * static_cast<float>(i) / segments;
        const sf::Vector2f direction{std::cos(angle), std::sin(angle)};
        vertex(origin + direction * radius, 0.7f);
        vertex(origin + direction * inner, 0.7f);
    }
    glEnd();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void SceneRenderer::drawNameEntry(sf::Vector2u windowSize, std::u32string_view name,
                                  bool required) const {
    if (windowSize.x == 0 || windowSize.y == 0) return;
    const sf::Color accent(122, 230, 183);
    const sf::Color primary(224, 234, 240);
    const sf::Color secondary(168, 187, 200);
    const auto halfSize = beginOverlay(windowSize);

    plate({}, halfSize * 2.f, 0.f, {11, 16, 24});
    plate({}, {520.f, 272.f}, 0.f, {52, 64, 74});
    plate({}, {517.f, 269.f}, 0.f, {17, 22, 31});
    drawText("ECOS", -107.f, 7.f, accent);
    drawText("ESCRIBE TU NOMBRE", -34.f, 3.f, primary);
    plate({0.f, 31.f}, {408.f, 47.f}, 0.f, {31, 48, 59});
    plate({0.f, 54.f}, {408.f, 2.f}, 0.f, accent);
    drawText(name.empty() ? U"TU NOMBRE" : name, 21.f, 3.05f, name.empty() ? secondary : primary);
    drawText(required ? "INGRESA UN NOMBRE PARA CONTINUAR" : "ENTER PARA CONTINUAR",
             81.f, 2.3f, required ? sf::Color(255, 133, 131) : accent);
    endOverlay();
}

void SceneRenderer::drawMainMenu(sf::Vector2u windowSize, std::u32string_view name,
                                 std::size_t level, std::size_t page,
                                 const std::vector<LevelTime>& times) const {
    if (windowSize.x == 0 || windowSize.y == 0) return;
    const sf::Color accent(122, 230, 183);
    const sf::Color primary(224, 234, 240);
    const sf::Color secondary(168, 187, 200);
    const auto halfSize = beginOverlay(windowSize);

    plate({}, halfSize * 2.f, 0.f, {11, 16, 24});
    plate({}, {658.f, 408.f}, 0.f, {52, 64, 74});
    plate({}, {655.f, 405.f}, 0.f, {17, 22, 31});
    plate({0.f, -203.f}, {88.f, 3.f}, 0.f, accent);
    drawText("ECOS", -179.f, 6.f, accent, -231.f);
    drawText(name, -166.f, 2.6f, primary, 125.f);
    drawText("MEJORES TIEMPOS", -116.f, 3.5f, primary);
    drawText(levels::kLabels[level], -80.f, 2.7f, accent);
    plate({0.f, -46.f}, {576.f, 22.f}, 0.f, {31, 48, 59});
    drawText("POS", -53.f, 1.9f, secondary, -247.f);
    drawText("JUGADOR", -53.f, 1.9f, secondary, -75.f);
    drawText("TIEMPO", -53.f, 1.9f, secondary, 179.f);

    const auto first = page * kTimesPerPage;
    const auto last = std::min(first + kTimesPerPage, times.size());
    for (std::size_t i = first; i < last; ++i) {
        const auto& time = times[i];
        const float y = -19.f + static_cast<float>(i - first) * 24.f;
        const bool currentPlayer = time.player == name;
        const auto color = currentPlayer ? accent : primary;
        plate({0.f, y}, {576.f, 22.f}, 0.f,
              currentPlayer ? sf::Color(36, 62, 64) : sf::Color(24, 32, 43));
        drawText(std::to_string(i + 1), y - 7.f, 2.f, color, -247.f);
        drawText(time.player, y - 7.f, 2.f, color, -75.f);
        drawText(formatLevelTime(time.elapsed), y - 7.f, 2.f, color, 179.f);
    }
    if (times.empty()) drawText("SIN TIEMPOS REGISTRADOS", 30.f, 2.7f, secondary);
    const auto pages = (times.size() + kTimesPerPage - 1) / kTimesPerPage;
    if (pages > 1) {
        const auto pageLabel = "PAGINA " + std::to_string(page + 1) + " DE " + std::to_string(pages);
        drawText(pageLabel, 119.f, 1.9f, secondary);
        drawText("ARRIBA - ABAJO PARA PAGINA", 150.f, 1.9f, secondary, 148.f);
    }
    drawText("IZQ - DER PARA NIVEL", 150.f, 1.9f, secondary, -145.f);
    drawText("ENTER PARA ELEGIR NIVEL", 176.f, 2.5f, accent);
    endOverlay();
}

void SceneRenderer::drawLevelMenu(sf::Vector2u windowSize, std::size_t selected,
                                  std::size_t unlocked) const {
    if (windowSize.x == 0 || windowSize.y == 0) return;

    constexpr const auto& labels = levels::kLabels;
    constexpr std::size_t pageSize = 3;
    constexpr std::size_t pages = (labels.size() + pageSize - 1) / pageSize;
    const std::size_t firstIndex = selected / pageSize * pageSize;
    const std::size_t lastIndex = std::min(labels.size(), firstIndex + pageSize);
    const sf::Color accent(122, 230, 183);
    const sf::Color primary(224, 234, 240);
    const sf::Color secondary(168, 187, 200);
    const sf::Color muted(112, 128, 140);
    const auto halfSize = beginOverlay(windowSize);

    plate({}, halfSize * 2.f, 0.f, {11, 16, 24});
    plate({}, {624.f, 362.f}, 0.f, {52, 64, 74});
    plate({}, {621.f, 359.f}, 0.f, {17, 22, 31});
    drawText("ECOS", -151.f, 6.f, accent);
    const auto page = "PAGINA " + std::to_string(firstIndex / pageSize + 1) +
                      " DE " + std::to_string(pages);
    drawText(page, -94.f, 2.6f, secondary);

    for (std::size_t i = firstIndex; i < lastIndex; ++i) {
        const float y = -39.f + static_cast<float>(i - firstIndex) * 53.f;
        const bool active = i == selected;
        const bool locked = i > unlocked;
        plate({0.f, y}, {548.f, 45.f}, 0.f, active ? sf::Color(36, 62, 64) : sf::Color(24, 32, 43));
        if (active) plate({-271.f, y}, {5.f, 45.f}, 0.f, accent);
        constexpr float labelPixel = 2.7f;
        const float labelWidth = (static_cast<float>(labels[i].size()) * 6.f - 1.f) * labelPixel;
        drawText(labels[i], y - 9.5f, labelPixel, locked ? muted : primary,
                 -242.f + labelWidth * 0.5f);
        if (locked) drawText("BLOQUEADO", y - 8.f, 2.25f, secondary, 191.f);
    }

    plate({0.f, 106.f}, {548.f, 1.f}, 0.f, {52, 64, 74});
    drawText("FLECHAS PARA ELEGIR", 116.f, 2.2f, secondary);
    drawText("RETROCESO PARA VOLVER", 144.f, 2.2f, secondary, -144.f);
    drawText("ENTER PARA JUGAR", 144.f, 2.2f, primary, 144.f);
    endOverlay();
}

void SceneRenderer::drawVictory(sf::Vector2u windowSize, std::size_t unlockedNextLevel,
                                std::chrono::milliseconds elapsed, bool saved) const {
    if (windowSize.x == 0 || windowSize.y == 0) return;

    const auto halfSize = beginOverlay(windowSize);
    const sf::Color accent(122, 230, 183);
    plate({}, halfSize * 2.f, 0.f, {6, 8, 13, 174});
    plate({}, {552.f, 204.f}, 0.f, {52, 64, 74});
    plate({}, {548.f, 200.f}, 0.f, {17, 22, 31});
    plate({0.f, -101.f}, {74.f, 3.f}, 0.f, accent);
    drawText("VICTORIA", -49.f, 7.f, accent);
    drawText("TIEMPO " + formatLevelTime(elapsed), 6.f, 3.f, {224, 234, 240});
    if (unlockedNextLevel > 0) {
        const auto message = "NIVEL " + std::to_string(unlockedNextLevel) + " DESBLOQUEADO";
        drawText(message, 35.f, 2.15f, accent);
    }
    if (!saved) drawText("NO SE PUDO GUARDAR EL TIEMPO", 56.f, 1.9f, {255, 133, 131});
    drawText("ENTER PARA VOLVER", 77.f, 2.2f, {215, 224, 230});
    endOverlay();
}

void SceneRenderer::drawGameOver(sf::Vector2u windowSize) const {
    if (windowSize.x == 0 || windowSize.y == 0) return;

    const auto halfSize = beginOverlay(windowSize);
    const sf::Color accent(255, 133, 131);
    plate({}, halfSize * 2.f, 0.f, {10, 12, 18});
    plate({}, {552.f, 238.f}, 0.f, {83, 47, 53});
    plate({}, {549.f, 235.f}, 0.f, {24, 19, 27});
    plate({0.f, -118.f}, {92.f, 3.f}, 0.f, accent);
    drawText("GAME OVER", -72.f, 8.f, accent);
    drawText(U"LA CRIATURA TE ATRAP\u00d3", 2.f, 2.8f, {225, 219, 224});
    drawText("ENTER PARA VOLVER AL MENU", 73.f, 2.3f, {189, 174, 186});
    endOverlay();
}

void SceneRenderer::drawPauseMenu(sf::Vector2u windowSize, bool menuSelected) const {
    if (windowSize.x == 0 || windowSize.y == 0) return;

    const auto halfSize = beginOverlay(windowSize);
    const sf::Color accent(122, 230, 183);
    const sf::Color primary(224, 234, 240);
    const sf::Color secondary(168, 187, 200);
    plate({}, halfSize * 2.f, 0.f, {6, 8, 13, 190});
    plate({}, {572.f, 238.f}, 0.f, {52, 64, 74});
    plate({}, {569.f, 235.f}, 0.f, {17, 22, 31});
    drawText("PAUSA", -94.f, 6.f, accent);

    const std::array<std::u32string_view, 2> actions{U"REANUDAR", U"VOLVER AL MEN\u00da PRINCIPAL"};
    for (std::size_t i = 0; i < actions.size(); ++i) {
        const bool selected = i == (menuSelected ? 1u : 0u);
        const float y = -17.f + static_cast<float>(i) * 52.f;
        plate({0.f, y}, {476.f, 42.f}, 0.f, selected ? sf::Color(36, 62, 64) : sf::Color(24, 32, 43));
        if (selected) plate({-236.f, y}, {4.f, 42.f}, 0.f, accent);
        drawText(actions[i], y - 9.f, 2.6f, selected ? primary : secondary);
    }
    drawText("FLECHAS PARA ELEGIR", 84.f, 2.1f, secondary, -132.f);
    drawText("ENTER PARA CONFIRMAR", 84.f, 2.1f, primary, 132.f);
    endOverlay();
}

void SceneRenderer::drawTutorial(sf::Vector2u windowSize, std::string_view title,
                                 std::string_view instruction) const {
    if (windowSize.x == 0 || windowSize.y == 0) return;

    const auto halfSize = beginOverlay(windowSize);
    const float centerY = halfSize.y - 46.f;
    plate({0.f, centerY}, {626.f, 64.f}, 0.f, {66, 86, 102});
    plate({0.f, centerY}, {623.f, 61.f}, 0.f, {15, 22, 32, 244});
    plate({0.f, centerY - 32.f}, {42.f, 2.f}, 0.f, {122, 230, 183});
    drawText(title, centerY - 20.f, 2.6f, {226, 237, 245});
    drawText(instruction, centerY + 7.f, 2.35f, {173, 208, 224});
    endOverlay();
}

}  // namespace ecos
