#pragma once
#include "particle_types.hpp"
#include <SFML/System/Vector2.hpp>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace life {
struct Particle {
    std::uint32_t id{};
    ParticleType type{ParticleType::Orgen};
    sf::Vector2f position{};
    sf::Vector2f velocity{};
    float temperature{20.0F};
    float age_seconds{};
};
struct Bond { std::uint32_t a{}; std::uint32_t b{}; float strength{1.0F}; };
struct Molecule {
    std::uint32_t id{};
    std::vector<std::size_t> particle_indices;
    std::vector<std::size_t> type_counts;
    std::size_t distinct_types{};
    float age_seconds{};
    float stability{1.0F};
    bool reinforced{};
};
struct LifeBlueprint {
    bool emerged{};
    std::uint32_t founder_molecule_id{};
    float age_seconds{};
    float efficiency{};
    std::string inputs;
    std::string outputs;
    std::string strategy;
};
struct Statistics {
    std::size_t particles{};
    std::size_t bonds{};
    std::size_t molecules{};
    std::size_t reinforced_molecules{};
    float average_temperature{};
    float environment_temperature{};
};

class Simulation {
public:
    explicit Simulation(sf::Vector2f world_size);
    void reset();
    void update(float delta_seconds);
    void add_particle(ParticleType type, sf::Vector2f position);
    void add_random_particles(std::size_t count);
    bool move_particle(std::uint32_t id, sf::Vector2f position);
    bool remove_particle(std::uint32_t id);
    void change_environment_temperature(float amount);
    const std::vector<Particle>& particles() const { return particles_; }
    const std::vector<Bond>& bonds() const { return bonds_; }
    const std::vector<Molecule>& molecules() const { return molecules_; }
    Statistics statistics() const;
    const LifeBlueprint& life_blueprint() const { return life_blueprint_; }
    bool paused() const { return paused_; }
    void toggle_pause() { paused_ = !paused_; }
    float environment_temperature() const { return environment_temperature_; }
    sf::Vector2f world_size() const { return world_size_; }

private:
    bool can_bond(const Particle& a, const Particle& b, std::size_t molecule_a,
                  std::size_t molecule_b) const;
    bool already_bonded(std::uint32_t a, std::uint32_t b) const;
    void update_bonds();
    void update_molecules();
    void apply_forces(float dt);
    void integrate(float dt);
    void keep_inside(Particle& particle);

    sf::Vector2f world_size_;
    std::vector<Particle> particles_;
    std::vector<Bond> bonds_;
    std::vector<Molecule> molecules_;
    std::unordered_map<std::string, float> molecule_birth_;
    std::uint32_t next_particle_id_{1};
    std::uint32_t next_molecule_id_{1};
    bool paused_{false};
    float simulation_time_{};
    float environment_temperature_{20.0F};
    float gravity_pulse_{};
    LifeBlueprint life_blueprint_;
};
} // namespace life
