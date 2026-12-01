#include <exception>
#include <iostream>

#include "ecos/core/Game.hpp"

int main() {
    try {
        ecos::Game game;
        game.run();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "[Ecos] " << error.what() << '\n';
        return 1;
    }
}
