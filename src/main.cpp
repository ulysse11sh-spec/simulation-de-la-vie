#include "simulation.hpp"
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

namespace {
constexpr unsigned window_width = 1240;
constexpr unsigned window_height = 800;
constexpr float panel_width = 360.0F;

std::string number(float value, int decimals = 1) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(decimals) << value;
    return out.str();
}
void draw_text(sf::RenderTarget& target, const sf::Font& font, const std::string& value,
               float x, float y, unsigned size, sf::Color color = sf::Color(225, 230, 240)) {
    sf::Text text(value, font, size);
    text.setPosition(x, y);
    text.setFillColor(color);
    target.draw(text);
}
const life::Molecule* molecule_for_particle(const life::Simulation& sim, std::uint32_t particle_id) {
    if (particle_id == 0) return nullptr;
    for (const auto& molecule : sim.molecules())
        for (const auto index : molecule.particle_indices)
            if (sim.particles()[index].id == particle_id) return &molecule;
    return nullptr;
}
bool contains_particle(const life::Molecule* molecule, std::size_t index) {
    return molecule && std::find(molecule->particle_indices.begin(), molecule->particle_indices.end(), index)
                       != molecule->particle_indices.end();
}
} // namespace

int main() {
    sf::RenderWindow window(sf::VideoMode(window_width, window_height),
        "Simulation de la vie - monde de particules fictives",
        sf::Style::Titlebar | sf::Style::Close);
    window.setVerticalSyncEnabled(true);
    window.setFramerateLimit(120);

    sf::Font font;
    const bool font_loaded = font.loadFromFile("assets/DejaVuSans.ttf") ||
        font.loadFromFile("C:/Windows/Fonts/arial.ttf") ||
        font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");

    const sf::Vector2f world_size(static_cast<float>(window_width) - panel_width,
                                  static_cast<float>(window_height));
    life::Simulation simulation(world_size);
    sf::Clock clock;
    float fps = 0.0F;
    std::uint32_t selected_particle = 0;
    std::uint32_t hovered_particle = 0;
    life::ParticleType editor_particle = life::ParticleType::Orgen;
    bool editor_mode = false;
    std::uint32_t dragging_particle = 0;
    float time_scale = 1.0F;

    while (window.isOpen()) {
        const float dt = clock.restart().asSeconds();
        fps = fps * 0.9F + (dt > 0.0F ? (1.0F / dt) * 0.1F : 0.0F);

        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();
            if (event.type == sf::Event::KeyPressed) {
                switch (event.key.code) {
                    case sf::Keyboard::Escape: window.close(); break;
                    case sf::Keyboard::Space: simulation.toggle_pause(); break;
                    case sf::Keyboard::E: editor_mode = !editor_mode; dragging_particle = 0; break;
                    case sf::Keyboard::R: simulation.reset(); selected_particle = 0; break;
                    case sf::Keyboard::Num1: if (editor_mode) editor_particle = life::ParticleType::Orgen; else simulation.add_random_particles(15); break;
                    case sf::Keyboard::Num2: if (editor_mode) editor_particle = life::ParticleType::Potrom; else simulation.add_particle(life::ParticleType::Potrom, {world_size.x * .5F, world_size.y * .5F}); break;
                    case sf::Keyboard::Num3: if (editor_mode) editor_particle = life::ParticleType::Droitium; else simulation.add_particle(life::ParticleType::Droitium, {world_size.x * .5F, world_size.y * .5F}); break;
                    case sf::Keyboard::Num4: if (editor_mode) editor_particle = life::ParticleType::Heater; else simulation.add_particle(life::ParticleType::Heater, {world_size.x * .5F, world_size.y * .5F}); break;
                    case sf::Keyboard::Num5: if (editor_mode) editor_particle = life::ParticleType::Forcium; else simulation.add_particle(life::ParticleType::Forcium, {world_size.x * .5F, world_size.y * .5F}); break;
                    case sf::Keyboard::Num6: if (editor_mode) editor_particle = life::ParticleType::Grabium; else simulation.add_particle(life::ParticleType::Grabium, {world_size.x * .5F, world_size.y * .5F}); break;
                    case sf::Keyboard::Num7: if (editor_mode) editor_particle = life::ParticleType::Selectium; else simulation.add_particle(life::ParticleType::Selectium, {world_size.x * .5F, world_size.y * .5F}); break;
                    case sf::Keyboard::Num8: if (editor_mode) editor_particle = life::ParticleType::Batdium; else simulation.add_particle(life::ParticleType::Batdium, {world_size.x * .5F, world_size.y * .5F}); break;
                    case sf::Keyboard::Num9: if (editor_mode) editor_particle = life::ParticleType::Brisonium; else simulation.add_particle(life::ParticleType::Brisonium, {world_size.x * .5F, world_size.y * .5F}); break;
                    case sf::Keyboard::Num0: if (editor_mode) editor_particle = life::ParticleType::Gravitron; else simulation.add_particle(life::ParticleType::Gravitron, {world_size.x * .5F, world_size.y * .5F}); break;
                    case sf::Keyboard::O: if (editor_mode) editor_particle = life::ParticleType::Orgen; else simulation.add_particle(life::ParticleType::Orgen, {world_size.x * .5F, world_size.y * .5F}); break;
                    case sf::Keyboard::C: if (editor_mode) editor_particle = life::ParticleType::Catalium; else simulation.add_particle(life::ParticleType::Catalium, {world_size.x * .5F, world_size.y * .5F}); break;
                    case sf::Keyboard::PageUp: time_scale = std::min(16.0F, time_scale * 2.0F); break;
                    case sf::Keyboard::PageDown: time_scale = std::max(0.25F, time_scale * 0.5F); break;
                    case sf::Keyboard::LBracket: simulation.change_environment_temperature(-5.0F); break;
                    case sf::Keyboard::RBracket: simulation.change_environment_temperature(5.0F); break;
                    default: break;
                }
            }
            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.x >= 0 && event.mouseButton.x < static_cast<int>(world_size.x) &&
                event.mouseButton.y >= 0 && event.mouseButton.y < static_cast<int>(window_height)) {
                const sf::Vector2f click(static_cast<float>(event.mouseButton.x),
                                         static_cast<float>(event.mouseButton.y));
                if (event.mouseButton.button == sf::Mouse::Left) {
                    if (editor_mode) {
                        if (hovered_particle != 0) {
                            selected_particle = hovered_particle;
                            dragging_particle = hovered_particle;
                        } else {
                            simulation.add_particle(editor_particle, click);
                            if (!simulation.particles().empty())
                                selected_particle = simulation.particles().back().id;
                        }
                    } else if (hovered_particle != 0) selected_particle = hovered_particle;
                } else if (event.mouseButton.button == sf::Mouse::Right && editor_mode &&
                           hovered_particle != 0) {
                    simulation.remove_particle(hovered_particle);
                    if (selected_particle == hovered_particle) selected_particle = 0;
                    else if (selected_particle > hovered_particle) --selected_particle;
                    dragging_particle = 0;
                }
            }
            if (event.type == sf::Event::MouseButtonReleased &&
                event.mouseButton.button == sf::Mouse::Left) dragging_particle = 0;
        }

        if (editor_mode && dragging_particle != 0 && sf::Mouse::isButtonPressed(sf::Mouse::Left)) {
            const auto drag = sf::Mouse::getPosition(window);
            if (drag.x >= 0 && drag.x < static_cast<int>(world_size.x) &&
                drag.y >= 0 && drag.y < static_cast<int>(window_height))
                simulation.move_particle(dragging_particle,
                    {static_cast<float>(drag.x), static_cast<float>(drag.y)});
        }
        simulation.update(dt * time_scale);
        const auto mouse = sf::Mouse::getPosition(window);
        hovered_particle = 0;
        float nearest = 20.0F;
        if (mouse.x >= 0 && mouse.x < static_cast<int>(world_size.x) &&
            mouse.y >= 0 && mouse.y < static_cast<int>(window_height)) {
            for (const auto& p : simulation.particles()) {
                const float dx = p.position.x - static_cast<float>(mouse.x);
                const float dy = p.position.y - static_cast<float>(mouse.y);
                const float d = std::sqrt(dx * dx + dy * dy);
                if (d < nearest) { nearest = d; hovered_particle = p.id; }
            }
        }

        const auto* hovered_molecule = molecule_for_particle(simulation, hovered_particle);
        const auto* selected_molecule = molecule_for_particle(simulation, selected_particle);
        const auto* focus_molecule = hovered_molecule ? hovered_molecule : selected_molecule;

        window.clear(sf::Color(14, 17, 25));
        const auto& particles = simulation.particles();

        for (const auto& bond : simulation.bonds()) {
            if (bond.a == 0 || bond.b == 0 || bond.a > particles.size() || bond.b > particles.size()) continue;
            const auto& a = particles[bond.a - 1];
            const auto& b = particles[bond.b - 1];
            const bool highlighted = contains_particle(focus_molecule, bond.a - 1) &&
                                     contains_particle(focus_molecule, bond.b - 1);
            sf::Vertex line[] = {
                sf::Vertex(a.position, highlighted ? sf::Color(255, 225, 130) : sf::Color(85, 100, 125)),
                sf::Vertex(b.position, highlighted ? sf::Color(255, 225, 130) : sf::Color(85, 100, 125))
            };
            window.draw(line, 2, sf::Lines);
        }

        for (std::size_t i = 0; i < particles.size(); ++i) {
            const auto& p = particles[i];
            const auto& type = life::info(p.type);
            const bool highlighted = contains_particle(focus_molecule, i);
            if (highlighted) {
                sf::CircleShape halo(type.radius + 6.0F);
                halo.setOrigin(type.radius + 6.0F, type.radius + 6.0F);
                halo.setPosition(p.position);
                halo.setFillColor(sf::Color::Transparent);
                halo.setOutlineThickness(2.5F);
                halo.setOutlineColor(sf::Color(255, 220, 115));
                window.draw(halo);
            }
            sf::CircleShape body(type.radius);
            body.setOrigin(type.radius, type.radius);
            body.setPosition(p.position);
            body.setFillColor(type.color);
            body.setOutlineThickness(1.0F);
            body.setOutlineColor(sf::Color(20, 24, 32));
            window.draw(body);
            if (font_loaded) {
                sf::Text symbol(std::string(type.symbol), font, 9);
                symbol.setFillColor(sf::Color(18, 22, 30));
                const auto bounds = symbol.getLocalBounds();
                symbol.setOrigin(bounds.left + bounds.width * .5F, bounds.top + bounds.height * .5F);
                symbol.setPosition(p.position);
                window.draw(symbol);
            }
        }

        sf::RectangleShape panel({panel_width, static_cast<float>(window_height)});
        panel.setPosition(world_size.x, 0.0F);
        panel.setFillColor(sf::Color(27, 32, 44));
        window.draw(panel);

        if (font_loaded) {
            const auto stats = simulation.statistics();
            const float x = world_size.x + 16.0F;
            draw_text(window, font, "PARTICULES FICTIVES", x, 14, 18, sf::Color(120, 190, 255));
            draw_text(window, font, simulation.paused() ? "PAUSE" : "SIMULATION ACTIVE", x, 42, 12,
                      simulation.paused() ? sf::Color(245, 190, 90) : sf::Color(110, 220, 150));
            draw_text(window, font, "Particules : " + std::to_string(stats.particles) +
                      "   Molecules : " + std::to_string(stats.molecules), x, 67, 12);
            draw_text(window, font, "Liaisons : " + std::to_string(stats.bonds) +
                      "   Renforcees : " + std::to_string(stats.reinforced_molecules), x, 87, 12);
            draw_text(window, font, "Temperature monde : " + number(stats.environment_temperature, 1) +
                      " C", x, 107, 12, sf::Color(245, 180, 105));
            draw_text(window, font, "MOLECULE SURVOLEE / SELECTIONNEE", x, 145, 12, sf::Color(120, 190, 255));

            if (focus_molecule) {
                draw_text(window, font, "Taille : " + std::to_string(focus_molecule->particle_indices.size()) +
                          " particules", x, 169, 12);
                draw_text(window, font, "Age : " + number(focus_molecule->age_seconds, 2) + " s", x, 189, 12);
                draw_text(window, font, "Stabilite : " + number(focus_molecule->stability * 100.0F, 0) + "%", x, 209, 12);
                draw_text(window, font, "Composition :", x, 232, 12, sf::Color(180, 195, 220));
                float row_y = 253.0F;
                for (std::size_t i = 0; i < life::particle_types.size(); ++i) {
                    const auto count = focus_molecule->type_counts[i];
                    if (count == 0) continue;
                    draw_text(window, font, std::string(life::particle_types[i].name) + " : " +
                              std::to_string(count), x + 8.0F, row_y, 11, life::particle_types[i].color);
                    row_y += 17.0F;
                }
                if (focus_molecule->reinforced)
                    draw_text(window, font, "Protection Forcium active", x, std::min(row_y + 3.0F, 438.0F), 11,
                              sf::Color(195, 140, 255));
            } else {
                draw_text(window, font, "Survole une particule pour", x, 174, 11);
                draw_text(window, font, "surligner sa molecule.", x, 192, 11);
                draw_text(window, font, "Clique pour garder ses details.", x, 210, 11);
            }

            const auto& plan = simulation.life_blueprint();
            draw_text(window, font, "ORIGINE DE LA VIE (MODELE)", x, 465, 12, sf::Color(120, 220, 165));
            if (plan.emerged) {
                draw_text(window, font, "Premiere protocellule detectee", x, 488, 12, sf::Color(120, 220, 165));
                draw_text(window, font, "Age : " + number(plan.age_seconds, 1) + " s", x, 508, 11);
                draw_text(window, font, "Efficacite : " + number(plan.efficiency * 100.0F, 1) + "%", x, 527, 11);
                draw_text(window, font, "Entrees : " + plan.inputs, x, 550, 10);
                draw_text(window, font, "Sorties : " + plan.outputs, x, 581, 10);
                draw_text(window, font, "Effet : temperature cible adaptee", x, 612, 10, sf::Color(170, 205, 180));
            } else {
                draw_text(window, font, "En attente d'un assemblage :", x, 489, 11);
                draw_text(window, font, "Grabium + Potrom + Forcium", x, 510, 11);
                draw_text(window, font, "+ Catalium (5 particules min.)", x, 529, 11);
            }

            draw_text(window, font, "AJOUTER DES PARTICULES", x, 650, 12, sf::Color(120, 190, 255));
            draw_text(window, font, "O Orgen | 2 Potrom | 3 Droitium", x, 672, 10);
            draw_text(window, font, "4 Heater | 5 Forcium | 6 Grabium", x, 689, 10);
            draw_text(window, font, "7 Selectium | 8 Batdium | 9 Brisonium", x, 706, 10);
            draw_text(window, font, "0 Gravitron | C Catalium | 1 Aleatoire", x, 723, 10);
            draw_text(window, font, "[ / ] Temperature -/+ 5 C", x, 744, 10);
            draw_text(window, font, "Temps : x" + number(time_scale, 2) +
                      " | Espace pause | PgUp/PgDn vitesse", x, 755, 10);
            draw_text(window, font, std::string(editor_mode ? "EDITEUR ACTIF" : "E editeur") +
                      " | type : " + std::string(life::info(editor_particle).name), x, 773, 10,
                      editor_mode ? sf::Color(245, 205, 105) : sf::Color(180, 190, 210));
            draw_text(window, font, "Editeur : clic ajouter/selectionner, glisser deplacer, clic droit supprimer",
                      x, 735, 9);
            draw_text(window, font, "FPS " + number(fps, 0), x + 250, 42, 10);
        }
        window.display();
    }
    return 0;
}
