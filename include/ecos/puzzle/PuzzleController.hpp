#pragma once

#include <vector>

namespace ecos {

class Switch;
class Player;
class TileMap;

// Vigila que un conjunto de interruptores se presione en el orden
// correcto. Al completarse, abre la puerta indicada -un segundo camino
// hacia el mismo resultado que ofrece una Key, usando el mismo
// TileMap::setDoorOpen.
class PuzzleController {
public:
    PuzzleController(std::vector<int> correctOrder, char targetDoorId);

    // Los Switch se registran aqui para que el controlador pueda
    // resetear su apariencia visual si la secuencia se rompe.
    void registerSwitch(Switch* sw);

    void onSwitchPressed(int switchId, Player& player, TileMap& map);
    bool isSolved() const { return m_solved; }

private:
    void resetProgress();

    std::vector<int> m_correctOrder;
    std::vector<int> m_progress;
    char m_targetDoorId;
    bool m_solved = false;
    std::vector<Switch*> m_switches;  // no propietario
};

}  // namespace ecos