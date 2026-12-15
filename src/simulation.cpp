#include "simulation.hpp"
#include <algorithm>
#include <cmath>
#include <random>
#include <unordered_map>
namespace life {
namespace {
constexpr float cell_size = 34.0F;
constexpr float bond_distance = 23.0F;
constexpr float bond_spring = 18.0F;
constexpr float damping = 0.992F;
constexpr float max_speed = 170.0F;
struct Cell { int x; int y; bool operator==(const Cell&) const = default; };
struct CellHash {
    std::size_t operator()(const Cell& c) const noexcept {
        const auto x = static_cast<std::uint32_t>(c.x);
        const auto y = static_cast<std::uint32_t>(c.y);
        return (static_cast<std::size_t>(x) * 73856093U) ^ (static_cast<std::size_t>(y) * 19349663U);
    }
};
float length(sf::Vector2f v) { return std::sqrt(v.x * v.x + v.y * v.y); }
sf::Vector2f normalized(sf::Vector2f v, float len) { return len > 0.0001F ? v / len : sf::Vector2f{}; }
}
Simulation::Simulation(sf::Vector2f world_size) : world_size_(world_size) { reset(); }
void Simulation::reset() {
    particles_.clear(); bonds_.clear(); next_id_ = 1; paused_ = false;
    add_random_particles(95);
}
void Simulation::add_particle(Element element, sf::Vector2f position) {
    if (particles_.size() >= 1200) return;
    particles_.push_back({next_id_++, element, position, {}, 0});
}
void Simulation::add_random_particles(std::size_t count) {
    static std::mt19937 rng{std::random_device{}()};
    std::uniform_real_distribution<float> x(35.0F, std::max(36.0F, world_size_.x - 35.0F));
    std::uniform_real_distribution<float> y(35.0F, std::max(36.0F, world_size_.y - 35.0F));
    std::uniform_int_distribution<int> kind(0, 3);
    for (std::size_t i = 0; i < count; ++i) add_particle(static_cast<Element>(kind(rng)), {x(rng), y(rng)});
}
bool Simulation::already_bonded(std::uint32_t a, std::uint32_t b) const {
    return std::any_of(bonds_.begin(), bonds_.end(), [=](const Bond& bond) {
        return (bond.a == a && bond.b == b) || (bond.a == b && bond.b == a);
    });
}
void Simulation::rebuild_bonds() {
    std::unordered_map<Cell, std::vector<std::size_t>, CellHash> grid;
    grid.reserve(particles_.size() * 2);
    for (std::size_t i = 0; i < particles_.size(); ++i) {
        const auto& p = particles_[i];
        grid[{static_cast<int>(p.position.x / cell_size), static_cast<int>(p.position.y / cell_size)}].push_back(i);
    }
    for (std::size_t i = 0; i < particles_.size(); ++i) {
        auto& a = particles_[i];
        if (a.bonds >= info(a.element).max_bonds) continue;
        const Cell home{static_cast<int>(a.position.x / cell_size), static_cast<int>(a.position.y / cell_size)};
        for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
            const auto found = grid.find({home.x + dx, home.y + dy});
            if (found == grid.end()) continue;
            for (const auto j : found->second) {
                if (j <= i) continue;
                auto& b = particles_[j];
                if (b.bonds >= info(b.element).max_bonds || already_bonded(a.id, b.id)) continue;
                const float d = length(b.position - a.position);
                if (d < bond_distance && d > 0.1F) {
                    bonds_.push_back({a.id, b.id}); ++a.bonds; ++b.bonds;
                    if (a.bonds >= info(a.element).max_bonds) break;
                }
            }
        }
    }
}
void Simulation::apply_forces(float dt) {
    std::vector<sf::Vector2f> forces(particles_.size(), {0.0F, 0.0F});
    std::unordered_map<std::uint32_t, std::size_t> index;
    index.reserve(particles_.size());
    for (std::size_t i = 0; i < particles_.size(); ++i) index[particles_[i].id] = i;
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
                const auto direction = normalized(delta, d);
                const bool bonded = already_bonded(a.id, b.id);
                const float target = info(a.element).radius + info(b.element).radius + 3.0F;
                float magnitude = d < target ? (target - d) * 28.0F : -1.6F;
                if (bonded) magnitude += (d - 15.0F) * bond_spring;
                const auto force = direction * magnitude;
                forces[i] -= force; forces[j] += force;
            }
        }
    }
    for (const auto& bond : bonds_) {
        const auto ia = index.find(bond.a), ib = index.find(bond.b);
        if (ia == index.end() || ib == index.end()) continue;
        const auto delta = particles_[ib->second].position - particles_[ia->second].position;
        const float d = length(delta);
        if (d > 0.001F) {
            const auto f = normalized(delta, d) * ((d - 15.0F) * bond_spring);
            forces[ia->second] += f; forces[ib->second] -= f;
        }
    }
    for (std::size_t i = 0; i < particles_.size(); ++i) {
        auto& p = particles_[i];
        p.velocity += forces[i] * (dt / info(p.element).mass);
        p.velocity *= damping;
        const float speed = length(p.velocity);
        if (speed > max_speed) p.velocity = normalized(p.velocity, speed) * max_speed;
    }
}
void Simulation::keep_inside(Particle& p) {
    const float r = info(p.element).radius;
    if (p.position.x < r) { p.position.x = r; p.velocity.x = std::abs(p.velocity.x) * 0.75F; }
    if (p.position.y < r) { p.position.y = r; p.velocity.y = std::abs(p.velocity.y) * 0.75F; }
    if (p.position.x > world_size_.x - r) { p.position.x = world_size_.x - r; p.velocity.x = -std::abs(p.velocity.x) * 0.75F; }
    if (p.position.y > world_size_.y - r) { p.position.y = world_size_.y - r; p.velocity.y = -std::abs(p.velocity.y) * 0.75F; }
}
void Simulation::integrate(float dt) {
    for (auto& p : particles_) { p.position += p.velocity * dt; keep_inside(p); }
}
void Simulation::update(float delta_seconds) {
    if (paused_) return;
    const float dt = std::clamp(delta_seconds, 0.0F, 1.0F / 30.0F);
    apply_forces(dt); integrate(dt);
    static float bond_timer = 0.0F;
    bond_timer += dt;
    if (bond_timer >= 0.12F) {
        for (auto& p : particles_) p.bonds = 0;
        bonds_.clear(); rebuild_bonds(); bond_timer = 0.0F;
    }
}
Statistics Simulation::statistics() const {
    Statistics s; s.particles = particles_.size(); s.bonds = bonds_.size();
    float speed_sum = 0.0F;
    for (const auto& p : particles_) {
        ++s.elements[static_cast<std::size_t>(p.element)];
        speed_sum += length(p.velocity);
    }
    if (!particles_.empty()) s.average_speed = speed_sum / static_cast<float>(particles_.size());
    return s;
}
} // namespace life
