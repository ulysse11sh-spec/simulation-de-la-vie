#pragma once
#include <SFML/Graphics/Color.hpp>
#include <array>
#include <cstddef>
#include <string_view>

namespace life {

// Particules fictives : leurs proprietes sont des regles de simulation,
// pas des elements ou composes chimiques du monde reel.
enum class ParticleType : std::size_t {
    Orgen, Potrom, Droitium, Heater, Forcium, Grabium,
    Selectium, Batdium, Brisonium, Gravitron, Catalium, Count
};

struct ParticleInfo {
    std::string_view name;
    std::string_view symbol;
    float radius;
    float mass;
    float rarity;       // poids relatif lors de la generation aleatoire
    float bond_range;
    float bond_strength;
    sf::Color color;
    std::string_view rule;
};

inline const std::array<ParticleInfo, static_cast<std::size_t>(ParticleType::Count)> particle_types{{
    {"Orgen", "Org", 6.0F, 1.0F, 1.00F, 29.0F, 1.7F, sf::Color(90, 205, 235),
     "S'attire lui-meme et attire Potrom. Transporte la chaleur."},
    {"Potrom", "Pot", 7.0F, 2.2F, 1.00F, 25.0F, 4.2F, sf::Color(170, 175, 190),
     "Forme des liaisons solides et stables."},
    {"Droitium", "Dro", 5.5F, 1.2F, 0.90F, 21.0F, 1.5F, sf::Color(245, 190, 75),
     "Derive vers la droite a chaud et vers la gauche a froid."},
    {"Heater", "Heat", 6.0F, 1.5F, 0.55F, 23.0F, 1.8F, sf::Color(245, 95, 65),
     "En liaison avec Potrom, produit de la chaleur."},
    {"Forcium", "For", 5.0F, 2.0F, 0.12F, 23.0F, 2.0F, sf::Color(190, 115, 245),
     "Rare ; renforce les liaisons de sa molecule contre les impacts."},
    {"Grabium", "Gra", 6.0F, 1.6F, 0.65F, 30.0F, 1.6F, sf::Color(100, 220, 145),
     "Attire les particules proches et aide a les retenir dans sa molecule."},
    {"Selectium", "Sel", 5.0F, 1.4F, 0.28F, 24.0F, 2.1F, sf::Color(245, 115, 190),
     "Molecule de trois particules au maximum ; selectionne les partenaires compatibles."},
    {"Batdium", "Bat", 5.5F, 1.8F, 0.80F, 22.0F, 1.6F, sf::Color(120, 155, 245),
     "Derive vers le bas quand la temperature augmente."},
    {"Brisonium", "Bri", 6.0F, 1.7F, 0.35F, 22.0F, 1.4F, sf::Color(245, 115, 105),
     "Fragilise les liaisons ; ne se lie qu'au Forcium."},
    {"Gravitron", "Grav", 8.0F, 3.5F, 0.08F, 31.0F, 5.0F, sf::Color(80, 85, 115),
     "Attire periodiquement les molecules ; ses propres liaisons sont tres fortes."},
    {"Catalium", "Cat", 5.0F, 1.3F, 0.16F, 25.0F, 1.9F, sf::Color(245, 225, 105),
     "Catalyseur : stimule les rencontres et stabilise les petits assemblages."}
}};

inline constexpr std::size_t index_of(ParticleType type) {
    return static_cast<std::size_t>(type);
}
inline const ParticleInfo& info(ParticleType type) {
    return particle_types.at(index_of(type));
}

} // namespace life
