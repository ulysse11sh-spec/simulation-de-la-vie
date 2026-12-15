#include "simulation.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <random>
#include <sstream>
#include <unordered_map>

namespace life {
namespace {
constexpr float cell_size = 42.0F;
constexpr float damping = 0.994F;
constexpr float max_speed = 190.0F;
constexpr float min_separation = 15.0F;
struct Cell { int x; int y; bool operator==(const Cell&) const = default; };
struct CellHash {
    std::size_t operator()(const Cell& c) const noexcept {
        return static_cast<std::size_t>(static_cast<unsigned>(c.x) * 73856093U) ^
               static_cast<std::size_t>(static_cast<unsigned>(c.y) * 19349663U);
    }
};
float length(sf::Vector2f v) { return std::sqrt(v.x * v.x + v.y * v.y); }
sf::Vector2f normalized(sf::Vector2f v, float d) { return d > 0.0001F ? v / d : sf::Vector2f{}; }
float clamp01(float x) { return std::clamp(x, 0.0F, 1.0F); }
}

Simulation::Simulation(sf::Vector2f world_size) : world_size_(world_size) { reset(); }

void Simulation::reset() {
    particles_.clear(); bonds_.clear(); molecules_.clear(); molecule_birth_.clear();
    next_particle_id_ = 1; next_molecule_id_ = 1;
    paused_ = false; simulation_time_ = 0.0F; environment_temperature_ = 20.0F; gravity_pulse_ = 0.0F;
    life_blueprint_ = {};
    add_random_particles(115);
}

void Simulation::add_particle(ParticleType type, sf::Vector2f position) {
    if (particles_.size() >= 1800) return;
    particles_.push_back({next_particle_id_++, type, position, {}, environment_temperature_, 0.0F});
}

bool Simulation::move_particle(std::uint32_t id, sf::Vector2f position) {
    const auto found = std::find_if(particles_.begin(), particles_.end(),
        [id](const Particle& particle) { return particle.id == id; });
    if (found == particles_.end()) return false;
    found->position = position;
    found->velocity = {};
    keep_inside(*found);
    return true;
}

bool Simulation::remove_particle(std::uint32_t id) {
    if (id == 0 || id >= next_particle_id_) return false;
    const auto found = std::find_if(particles_.begin(), particles_.end(),
        [id](const Particle& particle) { return particle.id == id; });
    if (found == particles_.end()) return false;
    particles_.erase(found);
    bonds_.erase(std::remove_if(bonds_.begin(), bonds_.end(),
        [id](const Bond& bond) { return bond.a == id || bond.b == id; }), bonds_.end());
    for (auto& bond : bonds_) {
        if (bond.a > id) --bond.a;
        if (bond.b > id) --bond.b;
    }
    for (auto& particle : particles_) if (particle.id > id) --particle.id;
    --next_particle_id_;
    molecule_birth_.clear();
    update_molecules();
    return true;
}

void Simulation::add_random_particles(std::size_t count) {
    static std::mt19937 rng{std::random_device{}()};
    std::uniform_real_distribution<float> x(30.0F, std::max(31.0F, world_size_.x - 30.0F));
    std::uniform_real_distribution<float> y(30.0F, std::max(31.0F, world_size_.y - 30.0F));
    std::array<double, static_cast<std::size_t>(ParticleType::Count)> weights{};
    for (std::size_t i = 0; i < weights.size(); ++i) weights[i] = particle_types[i].rarity;
    std::discrete_distribution<std::size_t> pick(weights.begin(), weights.end());
    for (std::size_t i = 0; i < count; ++i)
        add_particle(static_cast<ParticleType>(pick(rng)), {x(rng), y(rng)});
}

void Simulation::change_environment_temperature(float amount) {
    environment_temperature_ = std::clamp(environment_temperature_ + amount, -80.0F, 220.0F);
}

bool Simulation::already_bonded(std::uint32_t a, std::uint32_t b) const {
    return std::any_of(bonds_.begin(), bonds_.end(), [=](const Bond& bond) {
        return (bond.a == a && bond.b == b) || (bond.a == b && bond.b == a);
    });
}

bool Simulation::can_bond(const Particle& a, const Particle& b,
                          std::size_t molecule_a, std::size_t molecule_b) const {
    if (molecule_a == molecule_b) return false;
    const auto ta = a.type, tb = b.type;
    // Gravitron ne se lie qu'a un autre Gravitron.
    if ((ta == ParticleType::Gravitron && tb != ParticleType::Gravitron) ||
        (tb == ParticleType::Gravitron && ta != ParticleType::Gravitron)) return false;
    if ((ta == ParticleType::Brisonium && tb != ParticleType::Forcium) ||
        (tb == ParticleType::Brisonium && ta != ParticleType::Forcium)) return false;

    const bool a_select = ta == ParticleType::Selectium;
    const bool b_select = tb == ParticleType::Selectium;
    if (a_select || b_select) {
        const Particle& selector = a_select ? a : b;
        const Particle& candidate = a_select ? b : a;
        const auto& group = molecules_[a_select ? molecule_a : molecule_b];
        if (group.particle_indices.size() >= 3) return false;
        std::size_t existing_links = 0;
        for (const auto& bond : bonds_) {
            if (bond.a != selector.id && bond.b != selector.id) continue;
            ++existing_links;
            const auto other_id = bond.a == selector.id ? bond.b : bond.a;
            if (other_id > 0 && other_id <= particles_.size() &&
                particles_[other_id - 1].type != candidate.type) return false;
        }
        if (existing_links >= 2) return false;
        // Le second partenaire doit etre du meme type que le premier.
        for (const auto index : group.particle_indices) {
            if (particles_[index].type == ParticleType::Selectium) continue;
            if (particles_[index].type != candidate.type) return false;
        }
    }

    std::array<bool, static_cast<std::size_t>(ParticleType::Count)> seen{};
    for (const auto index : molecules_[molecule_a].particle_indices) seen[index_of(particles_[index].type)] = true;
    for (const auto index : molecules_[molecule_b].particle_indices) seen[index_of(particles_[index].type)] = true;
    seen[index_of(ta)] = true; seen[index_of(tb)] = true;
    // Les assemblages de plus de six types restent possibles, mais leur
    // fragilite est appliquee au moment du calcul de resistance des liaisons.
    return true;
}

void Simulation::update_molecules() {
    const std::size_t n = particles_.size();
    std::vector<std::size_t> parent(n);
    std::iota(parent.begin(), parent.end(), 0);
    auto root = [&](std::size_t x) {
        while (parent[x] != x) { parent[x] = parent[parent[x]]; x = parent[x]; }
        return x;
    };
    for (const auto& bond : bonds_) {
        if (bond.a == 0 || bond.b == 0 || bond.a > n || bond.b > n) continue;
        const auto a = root(static_cast<std::size_t>(bond.a - 1));
        const auto b = root(static_cast<std::size_t>(bond.b - 1));
        if (a != b) parent[b] = a;
    }
    std::unordered_map<std::size_t, std::size_t> group_map;
    std::vector<Molecule> next;
    for (std::size_t i = 0; i < n; ++i) {
        const auto r = root(i);
        auto [it, inserted] = group_map.emplace(r, next.size());
        if (inserted) {
            Molecule m;
            m.id = next_molecule_id_++;
            m.type_counts.resize(static_cast<std::size_t>(ParticleType::Count), 0);
            next.push_back(std::move(m));
        }
        auto& m = next[it->second];
        m.particle_indices.push_back(i);
        ++m.type_counts[index_of(particles_[i].type)];
    }

    std::unordered_map<std::string, float> new_births;
    for (auto& m : next) {
        std::sort(m.particle_indices.begin(), m.particle_indices.end());
        std::ostringstream key;
        for (const auto index : m.particle_indices) key << particles_[index].id << ',';
        const auto signature = key.str();
        const auto old = molecule_birth_.find(signature);
        const float birth = old == molecule_birth_.end() ? simulation_time_ : old->second;
        new_births.emplace(signature, birth);
        m.age_seconds = std::max(0.0F, simulation_time_ - birth);
        m.distinct_types = static_cast<std::size_t>(std::count_if(
            m.type_counts.begin(), m.type_counts.end(), [](std::size_t count) { return count > 0; }));
        m.reinforced = m.type_counts[index_of(ParticleType::Forcium)] > 0;
        m.stability = m.distinct_types > 6 ? 0.25F : 1.0F;
        if (m.reinforced) m.stability = std::min(1.0F, m.stability + 0.45F);
        if (m.type_counts[index_of(ParticleType::Brisonium)] > 0) m.stability *= 0.55F;
    }
    molecule_birth_.swap(new_births);
    molecules_.swap(next);

    // Regle experimentale de naissance d'une protocellule : un assemblage
    // d'au moins cinq particules doit reunir Grabium (compartiment), Potrom
    // (structure), Forcium (resistance) et Catalium (catalyse).
    if (!life_blueprint_.emerged) {
        for (const auto& m : molecules_) {
            const bool has_grab = m.type_counts[index_of(ParticleType::Grabium)] > 0;
            const bool has_potrom = m.type_counts[index_of(ParticleType::Potrom)] > 0;
            const bool has_forcium = m.type_counts[index_of(ParticleType::Forcium)] > 0;
            const bool has_catalium = m.type_counts[index_of(ParticleType::Catalium)] > 0;
            if (m.particle_indices.size() < 5 || !has_grab || !has_potrom || !has_forcium || !has_catalium)
                continue;

            life_blueprint_.emerged = true;
            life_blueprint_.founder_molecule_id = m.id;
            life_blueprint_.inputs = "Potrom (structure)";
            if (m.type_counts[index_of(ParticleType::Orgen)] > 0)
                life_blueprint_.inputs += ", Orgen (transport thermique)";
            if (m.type_counts[index_of(ParticleType::Droitium)] > 0)
                life_blueprint_.inputs += ", Droitium (mobilite thermique)";
            life_blueprint_.outputs = "Assemblages renforces";
            bool heater_linked_to_potrom = false;
            for (const auto& bond : bonds_) {
                if (bond.a == 0 || bond.b == 0 || bond.a > particles_.size() || bond.b > particles_.size()) continue;
                const auto ta = particles_[bond.a - 1].type;
                const auto tb = particles_[bond.b - 1].type;
                if ((ta == ParticleType::Heater && tb == ParticleType::Potrom) ||
                    (tb == ParticleType::Heater && ta == ParticleType::Potrom)) {
                    const bool a_inside = std::find(m.particle_indices.begin(), m.particle_indices.end(),
                                                    static_cast<std::size_t>(bond.a - 1)) != m.particle_indices.end();
                    const bool b_inside = std::find(m.particle_indices.begin(), m.particle_indices.end(),
                                                    static_cast<std::size_t>(bond.b - 1)) != m.particle_indices.end();
                    if (a_inside && b_inside) { heater_linked_to_potrom = true; break; }
                }
            }
            if (heater_linked_to_potrom) life_blueprint_.outputs += ", chaleur";
            if (m.type_counts[index_of(ParticleType::Brisonium)] > 0)
                life_blueprint_.outputs += ", fragments";
            life_blueprint_.strategy = "Compartiment + structure + catalyse";
            break;
        }
    }
}

void Simulation::update_bonds() {
    // Remove broken links first. Forcium raises the impact threshold; Brisonium
    // weakens every link in its own molecule except its Forcium connection.
    bonds_.erase(std::remove_if(bonds_.begin(), bonds_.end(), [&](const Bond& bond) {
        if (bond.a == 0 || bond.b == 0 || bond.a > particles_.size() || bond.b > particles_.size()) return true;
        const auto& a = particles_[bond.a - 1];
        const auto& b = particles_[bond.b - 1];
        const float distance = length(b.position - a.position);
        const bool protected_link = a.type == ParticleType::Forcium || b.type == ParticleType::Forcium;
        float molecular_stability = 1.0F;
        for (const auto& molecule : molecules_) {
            const bool has_a = std::find(molecule.particle_indices.begin(), molecule.particle_indices.end(),
                                         static_cast<std::size_t>(bond.a - 1)) != molecule.particle_indices.end();
            const bool has_b = std::find(molecule.particle_indices.begin(), molecule.particle_indices.end(),
                                         static_cast<std::size_t>(bond.b - 1)) != molecule.particle_indices.end();
            if (has_a && has_b) { molecular_stability = molecule.stability; break; }
        }
        // Une liaison possede une longueur maximale reelle : la force du
        // lien l'augmente un peu, mais ne peut jamais rendre la liaison infinie.
        const float base_distance = protected_link ? 72.0F : 48.0F;
        const float strength_bonus = 0.8F + std::min(bond.strength, 5.0F) * 0.08F;
        const float break_distance = base_distance * strength_bonus *
                                     std::max(0.25F, molecular_stability);
        return distance > break_distance;
    }), bonds_.end());

    update_molecules();
    std::vector<std::size_t> molecule_of(particles_.size());
    for (std::size_t m = 0; m < molecules_.size(); ++m)
        for (const auto i : molecules_[m].particle_indices) molecule_of[i] = m;

    std::unordered_map<Cell, std::vector<std::size_t>, CellHash> grid;
    grid.reserve(particles_.size() * 2);
    for (std::size_t i = 0; i < particles_.size(); ++i) {
        const auto& p = particles_[i];
        grid[{static_cast<int>(p.position.x / cell_size), static_cast<int>(p.position.y / cell_size)}].push_back(i);
    }
    for (std::size_t i = 0; i < particles_.size(); ++i) {
        const auto& a = particles_[i];
        const Cell home{static_cast<int>(a.position.x / cell_size), static_cast<int>(a.position.y / cell_size)};
        for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
            const auto found = grid.find({home.x + dx, home.y + dy});
            if (found == grid.end()) continue;
            for (const auto j : found->second) {
                if (j <= i || already_bonded(a.id, particles_[j].id)) continue;
                const auto& b = particles_[j];
                if (!can_bond(a, b, molecule_of[i], molecule_of[j])) continue;
                const float d = length(b.position - a.position);
                const float range = std::min(info(a.type).bond_range, info(b.type).bond_range);
                if (d >= range || d < 0.1F) continue;
                float strength = std::min(info(a.type).bond_strength, info(b.type).bond_strength);
                if (a.type == ParticleType::Potrom || b.type == ParticleType::Potrom) strength *= 1.7F;
                if (a.type == ParticleType::Gravitron && b.type == ParticleType::Gravitron) strength *= 2.5F;
                if (a.type == ParticleType::Brisonium || b.type == ParticleType::Brisonium) strength *= 0.5F;
                std::array<bool, static_cast<std::size_t>(ParticleType::Count)> combined_types{};
                for (const auto index : molecules_[molecule_of[i]].particle_indices)
                    combined_types[index_of(particles_[index].type)] = true;
                for (const auto index : molecules_[molecule_of[j]].particle_indices)
                    combined_types[index_of(particles_[index].type)] = true;
                const auto type_count = static_cast<std::size_t>(std::count(combined_types.begin(), combined_types.end(), true));
                if (type_count > 6) strength *= 0.35F;
                bonds_.push_back({a.id, b.id, strength});
            }
        }
    }
    update_molecules();
}

void Simulation::apply_forces(float dt) {
    std::vector<sf::Vector2f> forces(particles_.size(), {0.0F, 0.0F});
    std::unordered_map<Cell, std::vector<std::size_t>, CellHash> grid;
    grid.reserve(particles_.size() * 2);
    for (std::size_t i = 0; i < particles_.size(); ++i) {
        const auto& p = particles_[i];
        grid[{static_cast<int>(p.position.x / cell_size), static_cast<int>(p.position.y / cell_size)}].push_back(i);
    }

    for (std::size_t i = 0; i < particles_.size(); ++i) {
        const auto& a = particles_[i];
        const Cell home{static_cast<int>(a.position.x / cell_size), static_cast<int>(a.position.y / cell_size)};
        for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
            const auto found = grid.find({home.x + dx, home.y + dy});
            if (found == grid.end()) continue;
            for (const auto j : found->second) {
                if (j <= i) continue;
                const auto& b = particles_[j];
                const auto delta = b.position - a.position;
                const float d = length(delta);
                if (d < 0.01F || d > cell_size) continue;
                const auto dir = normalized(delta, d);
                float magnitude = d < min_separation ? (min_separation - d) * 26.0F : 0.0F;
                if (a.type == ParticleType::Orgen && b.type == ParticleType::Orgen) magnitude -= 4.0F;
                if ((a.type == ParticleType::Orgen && b.type == ParticleType::Potrom) ||
                    (b.type == ParticleType::Orgen && a.type == ParticleType::Potrom)) magnitude -= 3.0F;
                if (a.type == ParticleType::Grabium || b.type == ParticleType::Grabium) magnitude -= 2.4F;
                if (a.type == ParticleType::Catalium || b.type == ParticleType::Catalium) magnitude -= 1.0F;
                if (a.type == ParticleType::Gravitron && b.type == ParticleType::Gravitron) magnitude -= 7.0F;
                if (a.type == ParticleType::Gravitron || b.type == ParticleType::Gravitron)
                    magnitude -= gravity_pulse_ * 3.0F;
                const auto force = dir * magnitude;
                forces[i] -= force; forces[j] += force;
            }
        }
    }

    for (const auto& bond : bonds_) {
        if (bond.a == 0 || bond.b == 0 || bond.a > particles_.size() || bond.b > particles_.size()) continue;
        const auto ia = static_cast<std::size_t>(bond.a - 1), ib = static_cast<std::size_t>(bond.b - 1);
        const auto delta = particles_[ib].position - particles_[ia].position;
        const float d = length(delta);
        if (d > 0.001F) {
            const float spring = 16.0F * std::min(bond.strength, 5.0F);
            const auto f = normalized(delta, d) * ((d - 17.0F) * spring);
            forces[ia] += f; forces[ib] -= f;
        }
    }

    for (std::size_t i = 0; i < particles_.size(); ++i) {
        auto& p = particles_[i];
        const float heat = p.temperature;
        if (p.type == ParticleType::Droitium) forces[i].x += (heat - 20.0F) * 0.08F;
        if (p.type == ParticleType::Batdium) forces[i].y += std::max(0.0F, heat - 20.0F) * 0.10F;
        if (p.type == ParticleType::Catalium) {
            // Catalium emits a small periodic agitation that helps nearby
            // particles cross the encounter threshold.
            const float pulse = std::sin(simulation_time_ * 4.0F + p.id) * 2.0F;
            forces[i].x += pulse;
            forces[i].y += std::cos(simulation_time_ * 4.0F + p.id) * 2.0F;
        }
        p.velocity += forces[i] * (dt / info(p.type).mass);
        p.velocity *= damping;
        const float speed = length(p.velocity);
        if (speed > max_speed) p.velocity = normalized(p.velocity, speed) * max_speed;
    }
}

void Simulation::keep_inside(Particle& p) {
    const float r = info(p.type).radius;
    if (p.position.x < r) { p.position.x = r; p.velocity.x = std::abs(p.velocity.x) * 0.7F; }
    if (p.position.y < r) { p.position.y = r; p.velocity.y = std::abs(p.velocity.y) * 0.7F; }
    if (p.position.x > world_size_.x - r) { p.position.x = world_size_.x - r; p.velocity.x = -std::abs(p.velocity.x) * 0.7F; }
    if (p.position.y > world_size_.y - r) { p.position.y = world_size_.y - r; p.velocity.y = -std::abs(p.velocity.y) * 0.7F; }
}

void Simulation::integrate(float dt) {
    for (auto& p : particles_) {
        p.position += p.velocity * dt;
        p.age_seconds += dt;
        const float exchange = (environment_temperature_ - p.temperature) * 0.08F;
        p.temperature += exchange * dt;
        keep_inside(p);
    }
}

void Simulation::update(float delta_seconds) {
    if (paused_) return;
    const float dt = std::clamp(delta_seconds, 0.0F, 0.25F);
    simulation_time_ += dt;
    gravity_pulse_ = std::max(0.0F, std::sin(simulation_time_ * 2.2F));
    if (life_blueprint_.emerged) {
        life_blueprint_.age_seconds += dt;
        // La premiere protocellule modifie doucement son environnement :
        // la temperature cible depend de sa sortie fonctionnelle.
        const float target = life_blueprint_.outputs.find("chaleur") != std::string::npos ? 32.0F : 22.0F;
        environment_temperature_ += (target - environment_temperature_) * 0.002F * dt;
        const float thermal_fitness = clamp01(1.0F - std::abs(environment_temperature_ - target) / 45.0F);
        life_blueprint_.efficiency = std::min(1.0F,
            life_blueprint_.efficiency + dt * 0.0008F * thermal_fitness);
    }
    // Heater + Potrom is a local heat source. Orgen distributes part of it.
    for (const auto& bond : bonds_) {
        if (bond.a == 0 || bond.b == 0 || bond.a > particles_.size() || bond.b > particles_.size()) continue;
        auto& a = particles_[bond.a - 1];
        auto& b = particles_[bond.b - 1];
        if ((a.type == ParticleType::Heater && b.type == ParticleType::Potrom) ||
            (b.type == ParticleType::Heater && a.type == ParticleType::Potrom)) {
            a.temperature += 18.0F * dt;
            b.temperature += 18.0F * dt;
        }
        // Orgen agit comme conducteur thermique : il transmet une partie
        // de son ecart de temperature a la particule liee.
        if (a.type == ParticleType::Orgen) {
            const float transfer = (a.temperature - b.temperature) * 0.12F * dt;
            a.temperature -= transfer;
            b.temperature += transfer;
        } else if (b.type == ParticleType::Orgen) {
            const float transfer = (b.temperature - a.temperature) * 0.12F * dt;
            b.temperature -= transfer;
            a.temperature += transfer;
        }
    }
    apply_forces(dt);
    integrate(dt);
    static float bond_timer = 0.0F;
    bond_timer += dt;
    if (bond_timer >= 0.16F) { update_bonds(); bond_timer = 0.0F; }
}

Statistics Simulation::statistics() const {
    Statistics s;
    s.particles = particles_.size(); s.bonds = bonds_.size();
    for (const auto& molecule : molecules_)
        if (molecule.particle_indices.size() > 1) ++s.molecules;
    float temp = 0.0F;
    for (const auto& p : particles_) temp += p.temperature;
    if (!particles_.empty()) s.average_temperature = temp / static_cast<float>(particles_.size());
    s.environment_temperature = environment_temperature_;
    for (const auto& m : molecules_) if (m.reinforced) ++s.reinforced_molecules;
    return s;
}
} // namespace life
