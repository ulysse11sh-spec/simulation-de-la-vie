#pragma once
#include "chemistry.hpp"
#include <SFML/System/Vector2.hpp>
#include <array>
#include <cstdint>
#include <vector>
namespace life {
struct Particle {
    std::uint32_t id{};
    Element element{Element::Hydrogen};
    sf::Vector2f position{};
    sf::Vector2f velocity{};
    unsigned bonds{};
};
struct Bond { std::uint32_t a{}; std::uint32_t b{}; };
struct Statistics {
    std::size_t particles{};
    std::size_t bonds{};
    std::array<std::size_t, 4> elements{};
    float average_speed{};
};
class Simulation {
public:
    explicit Simulation(sf::Vector2f world_size);
    void reset();
    void update(float delta_seconds);
    void add_particle(Element element, sf::Vector2f position);
    void add_random_particles(std::size_t count);
    const std::vector<Particle>& particles() const { return particles_; }
    const std::vector<Bond>& bonds() const { return bonds_; }
    Statistics statistics() const;
    bool paused() const { return paused_; }
    void toggle_pause() { paused_ = !paused_; }
    sf::Vector2f world_size() const { return world_size_; }
private:
    void rebuild_bonds();
    void apply_forces(float dt);
    void integrate(float dt);
    void keep_inside(Particle& particle);
    bool already_bonded(std::uint32_t a, std::uint32_t b) const;
    sf::Vector2f world_size_;
    std::vector<Particle> particles_;
    std::vector<Bond> bonds_;
    std::uint32_t next_id_{1};
    bool paused_{false};
};
} // namespace life
