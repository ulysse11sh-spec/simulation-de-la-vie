#include "simulation.hpp"

#include <SFML/Graphics.hpp>
#include <iomanip>
#include <sstream>
#include <string>

namespace {
constexpr unsigned window_width = 1100;
constexpr unsigned window_height = 720;
constexpr float panel_width = 245.0F;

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
} // namespace

int main() {
    sf::RenderWindow window(sf::VideoMode(window_width, window_height),
                            "Simulation de la vie - prototype 0.1",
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
                    case sf::Keyboard::R: simulation.reset(); break;
                    case sf::Keyboard::Num1: simulation.add_random_particles(12); break;
                    case sf::Keyboard::Num2:
                    case sf::Keyboard::Num3:
                    case sf::Keyboard::Num4: {
                        const auto element = event.key.code == sf::Keyboard::Num2 ? life::Element::Carbon :
                                             event.key.code == sf::Keyboard::Num3 ? life::Element::Nitrogen :
                                                                                   life::Element::Oxygen;
                        for (int i = 0; i < 12; ++i)
                            simulation.add_particle(element,
                                {world_size.x * 0.5F + static_cast<float>(i % 4) * 15.0F,
                                 world_size.y * 0.5F + static_cast<float>(i / 4) * 15.0F});
                        break;
                    }
                    default: break;
                }
            }
            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left &&
                event.mouseButton.x < static_cast<int>(world_size.x)) {
                const auto element = sf::Keyboard::isKeyPressed(sf::Keyboard::LShift)
                    ? life::Element::Oxygen : life::Element::Hydrogen;
                simulation.add_particle(element, {static_cast<float>(event.mouseButton.x),
                                                   static_cast<float>(event.mouseButton.y)});
            }
        }

        simulation.update(dt);
        window.clear(sf::Color(16, 19, 27));

        for (const auto& bond : simulation.bonds()) {
            const auto& particles = simulation.particles();
            const life::Particle* a = nullptr;
            const life::Particle* b = nullptr;
            for (const auto& p : particles) {
                if (p.id == bond.a) a = &p;
                if (p.id == bond.b) b = &p;
                if (a && b) break;
            }
            if (a && b) {
                sf::Vertex line[] = {
                    sf::Vertex(a->position, sf::Color(115, 125, 145)),
                    sf::Vertex(b->position, sf::Color(115, 125, 145))
                };
                window.draw(line, 2, sf::Lines);
            }
        }

        for (const auto& p : simulation.particles()) {
            const auto& element = life::info(p.element);
            sf::CircleShape atom(element.radius);
            atom.setOrigin(element.radius, element.radius);
            atom.setPosition(p.position);
            atom.setFillColor(element.color);
            atom.setOutlineThickness(1.0F);
            atom.setOutlineColor(sf::Color(20, 24, 32));
            window.draw(atom);
            if (font_loaded) {
                sf::Text symbol(std::string(element.symbol), font, 9);
                symbol.setFillColor(p.element == life::Element::Carbon ? sf::Color::White : sf::Color(25, 28, 35));
                const auto bounds = symbol.getLocalBounds();
                symbol.setOrigin(bounds.left + bounds.width * 0.5F, bounds.top + bounds.height * 0.5F);
                symbol.setPosition(p.position);
                window.draw(symbol);
            }
        }

        sf::RectangleShape panel({panel_width, static_cast<float>(window_height)});
        panel.setPosition(world_size.x, 0.0F);
        panel.setFillColor(sf::Color(27, 32, 44));
        window.draw(panel);

        if (font_loaded) {
            const auto s = simulation.statistics();
            const float x = world_size.x + 18.0F;
            draw_text(window, font, "SIMULATION DE LA VIE", x, 20, 17, sf::Color(120, 190, 255));
            draw_text(window, font, "Prototype 0.1 - C++ / 2D", x, 49, 12, sf::Color(160, 170, 190));
            draw_text(window, font, simulation.paused() ? "ETAT : PAUSE" : "ETAT : EN COURS", x, 94, 14,
                      simulation.paused() ? sf::Color(245, 190, 90) : sf::Color(110, 220, 150));
            draw_text(window, font, "PARTICULES", x, 142, 12, sf::Color(130, 145, 170));
            draw_text(window, font, std::to_string(s.particles), x, 162, 25);
            draw_text(window, font, "LIAISONS", x, 208, 12, sf::Color(130, 145, 170));
            draw_text(window, font, std::to_string(s.bonds), x, 228, 25);
            draw_text(window, font, "ELEMENTS", x, 278, 13, sf::Color(130, 145, 170));
            for (std::size_t i = 0; i < life::elements.size(); ++i) {
                const auto& e = life::elements[i];
                draw_text(window, font, std::string(e.symbol) + "  " + std::string(e.name) +
                          " : " + std::to_string(s.elements[i]), x, 304.0F + static_cast<float>(i) * 27.0F, 13, e.color);
            }
            draw_text(window, font, "VITESSE MOYENNE", x, 430, 12, sf::Color(130, 145, 170));
            draw_text(window, font, number(s.average_speed), x, 451, 21);
            draw_text(window, font, "COMMANDES", x, 505, 13, sf::Color(130, 145, 170));
            draw_text(window, font, "Espace : pause / reprise", x, 532, 11);
            draw_text(window, font, "R : reinitialiser", x, 553, 11);
            draw_text(window, font, "1 : ajouter H aleatoire", x, 574, 11);
            draw_text(window, font, "2 / 3 / 4 : ajouter C/N/O", x, 595, 11);
            draw_text(window, font, "Clic : ajouter H", x, 616, 11);
            draw_text(window, font, "Maj + clic : ajouter O", x, 637, 11);
            draw_text(window, font, "FPS : " + number(fps, 0), x, 678, 12, sf::Color(120, 190, 255));
        }
        window.display();
    }
    return 0;
}
