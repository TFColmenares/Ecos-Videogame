#include "ecos/render/SceneRenderer.hpp"

#include <SFML/OpenGL.hpp>
#include <SFML/Window/Window.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

#include "ecos/world/TileMap.hpp"

namespace ecos {
namespace {

constexpr double kCameraHalfHeight = 315.0;
constexpr double kCameraMinHalfWidth = 235.0;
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

}  // namespace

bool SceneRenderer::beginFrame(sf::Window& window, sf::Vector2f cameraTarget) const {
    const auto size = window.getSize();
    if (size.x == 0 || size.y == 0 || !window.setActive()) return false;

    glViewport(0, 0, static_cast<GLsizei>(size.x), static_cast<GLsizei>(size.y));
    glClearColor(0.035f, 0.043f, 0.057f, 1.f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const double aspect = static_cast<double>(size.x) / size.y;
    const double halfHeight = std::max(kCameraHalfHeight, kCameraMinHalfWidth / aspect);
    const double halfWidth = halfHeight * aspect;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-halfWidth, halfWidth, -halfHeight, halfHeight, 1.0, 4000.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.f, 0.f, -1800.f);
    glRotatef(-kCameraTilt, 1.f, 0.f, 0.f);
    glTranslatef(-cameraTarget.x, cameraTarget.y, 0.f);
    return true;
}

void SceneRenderer::drawFloor(sf::Vector2f center, bool alternate) const {
    const sf::Color floor = alternate ? sf::Color(39, 49, 57) : sf::Color(35, 45, 53);
    plate(center, {kTile - 1.f, kTile - 1.f}, 0.f, floor);
}

void SceneRenderer::drawWall(sf::Vector2f center) const {
    solid(center, {kTile, kTile}, 0.f, kWallHeight - 4.f, {87, 97, 111});
    solid(center, {kTile - 1.f, kTile - 1.f}, kWallHeight - 4.f, 4.f,
          {109, 117, 127}, 0.93f);
}

void SceneRenderer::drawDoor(sf::Vector2f center, bool open) const {
    const sf::Color signal = open ? sf::Color(82, 211, 156) : sf::Color(230, 154, 62);
    plate(center, {kTile, 22.f}, 0.3f, {61, 73, 80});

    for (const float side : {-1.f, 1.f}) {
        const sf::Vector2f post = center + sf::Vector2f{side * 28.f, 0.f};
        solid(post, {7.f, 18.f}, 0.f, 29.f, {88, 104, 113});
        plate(post, {5.f, 13.f}, 29.1f, signal);
    }

    if (open) {
        plate(center, {47.f, 3.f}, 0.5f, signal);
    } else {
        solid(center, {50.f, 13.f}, 0.f, 25.f, {141, 103, 61});
        for (const float offset : {-17.f, -8.5f, 0.f, 8.5f, 17.f}) {
            plate(center + sf::Vector2f{offset, 0.f}, {3.5f, 11.f}, 25.1f, signal);
        }
    }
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

void SceneRenderer::drawPlayer(sf::Vector2f position) const {
    const sf::Color suit(82, 162, 209);
    const sf::Color boots(42, 78, 114);
    plate(position, {28.f, 22.f}, 0.2f, {24, 33, 43});

    for (const float side : {-1.f, 1.f}) {
        solid(position + sf::Vector2f{side * 6.f, 2.f}, {8.f, 12.f}, 0.f, 10.f, boots);
        solid(position + sf::Vector2f{side * 11.f, 0.f}, {6.f, 11.f}, 7.f, 14.f, suit);
    }

    solid(position, {18.f, 13.f}, 9.f, 15.f, suit);
    solid(position + sf::Vector2f{0.f, -8.f}, {15.f, 7.f}, 9.f, 14.f, boots, 0.9f);
    solid(position, {14.f, 13.f}, 24.f, 10.f, {145, 203, 231}, 0.78f);
    solid(position + sf::Vector2f{0.f, 6.f}, {11.f, 2.f}, 27.f, 4.f, {45, 96, 136});
}

void SceneRenderer::drawCreature(sf::Vector2f position, sf::Color stateColor) const {
    const sf::Color body(100, 88, 105);
    const sf::Color limbs(80, 71, 86);
    plate(position, {34.f, 33.f}, 0.25f, {23, 25, 34});

    for (const float side : {-1.f, 1.f}) {
        solid(position + sf::Vector2f{side * 13.f, 9.f}, {7.f, 10.f}, 0.f, 18.f, limbs, 0.75f);
        solid(position + sf::Vector2f{side * 8.f, -11.f}, {8.f, 10.f}, 0.f, 16.f, limbs, 0.8f);
        solid(position + sf::Vector2f{side * 11.f, 2.f}, {10.f, 11.f}, 15.f, 8.f, body, 0.85f);
    }

    solid(position, {19.f, 24.f}, 12.f, 15.f, body, 0.72f);
    solid(position + sf::Vector2f{0.f, 12.f}, {12.f, 11.f}, 13.f, 9.f, {166, 153, 165}, 0.83f);
    solid(position + sf::Vector2f{0.f, -3.f}, {8.f, 16.f}, 26.f, 5.f, stateColor, 0.63f);
}

void SceneRenderer::drawKey(sf::Vector2f position) const {
    const sf::Color brass(244, 194, 78);
    plate(position, {25.f, 14.f}, 0.2f, {43, 39, 31});
    solid(position + sf::Vector2f{-8.f, -4.f}, {9.f, 2.5f}, 3.f, 4.f, brass);
    solid(position + sf::Vector2f{-8.f, 4.f}, {9.f, 2.5f}, 3.f, 4.f, brass);
    solid(position + sf::Vector2f{-13.f, 0.f}, {2.5f, 10.f}, 3.f, 4.f, brass);
    solid(position + sf::Vector2f{3.f, 0.f}, {19.f, 3.5f}, 3.f, 4.f, brass);
    solid(position + sf::Vector2f{10.f, 4.f}, {4.f, 5.f}, 3.f, 4.f, brass);
}

void SceneRenderer::drawSwitch(sf::Vector2f position, bool pressed, int id) const {
    const sf::Color signal = pressed ? sf::Color(76, 217, 156) : sf::Color(222, 176, 97);
    const float buttonHeight = pressed ? 2.f : 5.f;
    solid(position, {27.f, 25.f}, 0.f, 5.f, {102, 115, 124}, 0.9f);
    solid(position, {16.f, 15.f}, 5.f, buttonHeight, signal, 0.83f);

    // Los trazos I, II y III indican el orden aunque los botones esten separados.
    if (id < 0 || id > 2) return;
    for (int mark = 0; mark <= id; ++mark) {
        const float offset = (mark - id * 0.5f) * 4.f;
        plate(position + sf::Vector2f{offset, 0.f}, {2.f, 7.f}, 5.1f + buttonHeight,
              {42, 48, 56});
    }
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

}  // namespace ecos
