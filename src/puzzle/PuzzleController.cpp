#include "ecos/puzzle/PuzzleController.hpp"

#include <algorithm>
#include <iostream>

#include "ecos/interaction/Switch.hpp"
#include "ecos/world/TileMap.hpp"

namespace ecos {

PuzzleController::PuzzleController(std::vector<int> correctOrder, char targetDoorId)
    : m_correctOrder(std::move(correctOrder)), m_targetDoorId(targetDoorId) {}

void PuzzleController::registerSwitch(Switch* sw) {
    if (sw != nullptr) m_switches.push_back(sw);
}

void PuzzleController::onSwitchPressed(int switchId, Player& /*player*/, TileMap& map) {
    if (m_solved) return;

    const std::size_t expectedIndex = m_progress.size();
    if (expectedIndex < m_correctOrder.size() && switchId == m_correctOrder[expectedIndex]) {
        m_progress.push_back(switchId);

        for (Switch* sw : m_switches) {
            if (sw->id() == switchId) sw->setPressed(true);
        }

        if (m_progress.size() == m_correctOrder.size()) {
            m_solved = true;
            map.setDoorOpen(m_targetDoorId, true);
            std::cout << "[Puzzle] Secuencia correcta, puerta '" << m_targetDoorId
                      << "' abierta.\n";
        }
    } else {
        std::cout << "[Puzzle] Secuencia incorrecta, reiniciando.\n";
        resetProgress();
    }
}

void PuzzleController::resetProgress() {
    m_progress.clear();
    for (Switch* sw : m_switches) sw->setPressed(false);
}

}  // namespace ecos