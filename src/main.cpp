#include <iostream>

#include <SFML/Config.hpp>
#include <SFML/System/Vector2.hpp>

#include "ecos/core/Version.hpp"

int main() {
    std::cout << "Ecos v" << ecos::gameVersion() << '\n';
    std::cout << "SFML " << SFML_VERSION_MAJOR << '.' << SFML_VERSION_MINOR
              << '.' << SFML_VERSION_PATCH << '\n';

    // Comprobamos que la parte de sistema de SFML también enlaza.
    const sf::Vector2f v{3.f, 4.f};
    std::cout << "Longitud de (3,4) = " << v.length() << '\n';

    return 0;
}