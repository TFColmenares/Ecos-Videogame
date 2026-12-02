#pragma once

#include <cmath>

namespace ecos {

enum class MovementMode { Walking, Running };

struct MovementPose {
    float swing = 0.f;
    float lift = 0.f;
    float lean = 0.f;
};

class StepCycle {
public:
    void advance(float distance, MovementMode mode) {
        if (distance <= 0.f) {
            m_pose = {};
            return;
        }

        constexpr float fullTurn = 6.283185307f;
        const bool running = mode == MovementMode::Running;
        const float cycleDistance = running ? 120.f : 138.f;
        m_phase = std::fmod(m_phase + distance * fullTurn / cycleDistance, fullTurn);
        const float wave = std::sin(m_phase);
        m_pose = {wave * (running ? 7.5f : 3.8f),
                  std::abs(wave) * (running ? 3.8f : 1.7f),
                  running ? 3.f : 0.f};
    }

    MovementPose pose() const { return m_pose; }

private:
    float m_phase = 0.f;
    MovementPose m_pose;
};

}  // namespace ecos
