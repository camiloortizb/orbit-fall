#include "Animaciones.h"
#include <algorithm>
#include <cmath>

void Animaciones::actualizar(float dt)
{
    reloj += dt;

    // Inclinación: se acerca de a poco al objetivo (no salta de golpe).
    inclinacion += (inclinacionObjetivo - inclinacion) * std::min(1.0f, 10.0f * dt);

    retroceso = std::max(0.0f, retroceso - 12.0f * dt);

    for (auto & explosion : explosiones)
    {
        explosion.tiempo += dt;
    }
    explosiones.erase(std::remove_if(explosiones.begin(), explosiones.end(),
                                     [](const Explosion & e) { return e.tiempo >= e.duracion; }),
                      explosiones.end());

    for (auto & fogonazo : fogonazos)
    {
        fogonazo.tiempo += dt;
    }
    fogonazos.erase(std::remove_if(fogonazos.begin(), fogonazos.end(),
                                   [](const Fogonazo & f) { return f.tiempo >= DURACION_FOGONAZO; }),
                    fogonazos.end());
}

void Animaciones::setEstadoNave(float velocidad, float inclinacionNueva)
{
    velocidadNave = velocidad;
    inclinacionObjetivo = std::clamp(inclinacionNueva, -1.0f, 1.0f);
}

void Animaciones::agregarEstela(sf::Vector2f posicion)
{
    Explosion estela;
    estela.posicion = posicion;
    estela.duracion = 0.35f;
    estela.radioMaximo = 34.0f;
    estela.color = sf::Color(0, 240, 255);
    explosiones.push_back(estela);
}

void Animaciones::agregarExplosion(sf::Vector2f posicion, bool grande)
{
    Explosion explosion;
    explosion.posicion = posicion;
    explosion.duracion = grande ? 1.0f : 0.5f;     // la del jugador es más larga y grande
    explosion.radioMaximo = grande ? 90.0f : 45.0f;
    explosion.color = grande ? sf::Color(255, 120, 40) : sf::Color(255, 60, 200);
    explosiones.push_back(explosion);
    // TODO: partículas / sprite sheet de explosión si se consigue una
}

void Animaciones::agregarFogonazo(sf::Vector2f posicion)
{
    fogonazos.push_back({posicion, 0.0f});
    retroceso = 1.0f;
}

float Animaciones::getInclinacionGrados() const
{
    return inclinacion * INCLINACION_MAXIMA;
}

float Animaciones::getEscalaGiro() const
{
    return 1.0f - 0.15f * std::abs(inclinacion);
}

float Animaciones::getFlotacion() const
{
    // Flota solo cuando está casi quieta; en movimiento la flotación se apaga.
    float quietud = std::max(0.0f, 1.0f - velocidadNave / 60.0f);
    return std::sin(reloj * 2.0f) * 3.0f * quietud;
}

float Animaciones::getRetroceso() const
{
    return retroceso * RETROCESO_MAXIMO;
}

void Animaciones::dibujarLlama(sf::RenderTarget & destino, sf::Vector2f cola, float anguloGrados,
                               float anchoNave) const
{
    // Largo según la velocidad, más un latido suave (idle) para que nunca quede quieta.
    float factor = std::min(velocidadNave / VELOCIDAD_PARA_LLAMA_MAXIMA, 1.0f);
    float latido = 0.5f + 0.5f * std::sin(reloj * 14.0f);
    float largo = anchoNave * (0.25f + 0.9f * factor) + 4.0f * latido;
    float ancho = anchoNave * 0.22f;

    sf::ConvexShape llama(3);
    llama.setPoint(0, {-ancho / 2.0f, 0.0f});
    llama.setPoint(1, {ancho / 2.0f, 0.0f});
    llama.setPoint(2, {0.0f, largo});   // apunta "hacia abajo" en coordenadas locales
    llama.setPosition(cola);
    llama.setRotation(sf::degrees(anguloGrados));
    std::uint8_t brillo = static_cast<std::uint8_t>(120 + 135 * factor);
    llama.setFillColor(sf::Color(0, 220, 255, brillo));   // cian neón, como la nave 1
    destino.draw(llama, sf::BlendAdd);   // suma de colores: se ve "brillante"

    // Núcleo blanco más corto.
    llama.setScale({0.45f, 0.6f});
    llama.setFillColor(sf::Color(255, 255, 255, brillo));
    destino.draw(llama, sf::BlendAdd);
}

void Animaciones::dibujarEfectos(sf::RenderTarget & destino) const
{
    for (const auto & explosion : explosiones)
    {
        float progreso = explosion.tiempo / explosion.duracion;   // 0 a 1
        float radio = explosion.radioMaximo * progreso;
        std::uint8_t alpha = static_cast<std::uint8_t>(255.0f * (1.0f - progreso));

        sf::CircleShape anillo(radio);
        anillo.setOrigin({radio, radio});
        anillo.setPosition(explosion.posicion);
        anillo.setFillColor(sf::Color(explosion.color.r, explosion.color.g, explosion.color.b,
                                      static_cast<std::uint8_t>(alpha / 3)));
        anillo.setOutlineThickness(3.0f);
        anillo.setOutlineColor(sf::Color(explosion.color.r, explosion.color.g, explosion.color.b, alpha));
        destino.draw(anillo, sf::BlendAdd);
    }

    for (const auto & fogonazo : fogonazos)
    {
        float progreso = fogonazo.tiempo / DURACION_FOGONAZO;
        float radio = 10.0f * (1.0f - progreso) + 2.0f;
        sf::CircleShape destello(radio);
        destello.setOrigin({radio, radio});
        destello.setPosition(fogonazo.posicion);
        destello.setFillColor(sf::Color(255, 255, 220, static_cast<std::uint8_t>(255.0f * (1.0f - progreso))));
        destino.draw(destello, sf::BlendAdd);
    }
}
