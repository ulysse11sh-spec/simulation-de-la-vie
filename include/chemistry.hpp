#pragma once
#include <SFML/Graphics/Color.hpp>
#include <array>
#include <cstddef>
#include <string_view>
namespace life {
enum class Element : std::size_t { Hydrogen = 0, Carbon, Nitrogen, Oxygen, Count };
struct ElementInfo {
    std::string_view name;
    std::string_view symbol;
    unsigned max_bonds;
    float radius;
    float mass;
    sf::Color color;
};
// Parametres de jeu approximatifs : ce ne sont ni des constantes atomiques,
// ni un potentiel issu de la chimie quantique.
inline const std::array<ElementInfo, 4> elements{{
    {"Hydrogene", "H", 1, 5.0F, 1.0F, sf::Color(235, 235, 245)},
    {"Carbone", "C", 4, 7.0F, 2.4F, sf::Color(65, 70, 82)},
    {"Azote", "N", 3, 6.5F, 2.0F, sf::Color(70, 125, 245)},
    {"Oxygene", "O", 2, 6.0F, 1.8F, sf::Color(235, 75, 75)}
}};
inline const ElementInfo& info(Element element) {
    return elements.at(static_cast<std::size_t>(element));
}
} // namespace life
