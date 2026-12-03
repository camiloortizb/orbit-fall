#include "Estrellas.h"
#include <cmath>
#include <random>

Estrellas::Estrellas(sf::Vector2u tam, int cantidad)
    : tamPantalla(static_cast<float>(tam.x), static_cast<float>(tam.y)),
      vertices(sf::PrimitiveType::Triangles)
{
    std::mt19937 azar(2026);   // fija: siempre el mismo cielo
    std::uniform_real_distribution<float> x(0.0f, tamPantalla.x);
    std::uniform_real_distribution<float> y(0.0f, tamPantalla.y);
    std::uniform_int_distribution<int> brillo(90, 255);
    for (int i = 0; i < cantidad; i++)
    {
        int capa = (i % 10 < 5) ? 0 : (i % 10 < 8 ? 1 : 2);   // más estrellas lejanas que cercanas
        Estrella e;
        e.base = {x(azar), y(azar)};
        e.capa = capa;
        e.tamano = 1.0f + capa * 0.7f;
        e.brillo = static_cast<std::uint8_t>(brillo(azar) * (0.6f + 0.2f * capa));
        estrellas.push_back(e);
    }
}

void Estrellas::dibujar(sf::RenderTarget & destino, sf::Vector2f centro, sf::Vector2f velocidad)
{
    vertices.clear();
    float rapidez = std::sqrt(velocidad.x * velocidad.x + velocidad.y * velocidad.y);
    sf::Vector2f sentido = rapidez > 1.0f ? sf::Vector2f(velocidad.x / rapidez, velocidad.y / rapidez)
                                          : sf::Vector2f(0.0f, 1.0f);
    sf::Vector2f costado(-sentido.y, sentido.x);

    for (const Estrella & e : estrellas)
    {
        float factor = FACTOR_CAPA[e.capa];
        // Posición en mosaico: se corre al revés de la cámara, una fracción según la capa.
        float px = std::fmod(e.base.x - centro.x * factor, tamPantalla.x);
        float py = std::fmod(e.base.y - centro.y * factor, tamPantalla.y);
        if (px < 0.0f) px += tamPantalla.x;
        if (py < 0.0f) py += tamPantalla.y;

        // Estela: más larga cuanto más rápido va la cámara y más cerca está la capa.
        float largo = e.tamano + rapidez * factor * 0.035f;
        float medio = e.tamano * 0.5f;
        sf::Vector2f a = sf::Vector2f(px, py) + sentido * (largo * 0.5f);
        sf::Vector2f b = sf::Vector2f(px, py) - sentido * (largo * 0.5f);
        sf::Color color(200, 230, 255, e.brillo);

        sf::Vector2f p1 = a + costado * medio, p2 = a - costado * medio;
        sf::Vector2f p3 = b - costado * medio, p4 = b + costado * medio;
        vertices.append({p1, color});
        vertices.append({p2, color});
        vertices.append({p3, color});
        vertices.append({p1, color});
        vertices.append({p3, color});
        vertices.append({p4, color});
    }
    destino.draw(vertices, sf::BlendAdd);
}
