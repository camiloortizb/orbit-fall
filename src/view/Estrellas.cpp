#include "Estrellas.h"
#include <algorithm>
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

void Estrellas::dibujar(sf::RenderTarget & destino, sf::Vector2f centro, sf::Vector2f velocidad,
                       float hiperespacio, sf::Vector2f fuga, float nitro)
{
    vertices.clear();
    float rapidez = std::sqrt(velocidad.x * velocidad.x + velocidad.y * velocidad.y);
    sf::Vector2f sentido = rapidez > 1.0f ? sf::Vector2f(velocidad.x / rapidez, velocidad.y / rapidez)
                                          : sf::Vector2f(0.0f, 1.0f);
    if (fuga.x < 0.0f)
    {
        fuga = tamPantalla / 2.0f;
    }
    // El salto "acelera": la intensidad al cuadrado hace que al final se estiren mucho más rápido.
    float h = hiperespacio * hiperespacio;

    for (const Estrella & e : estrellas)
    {
        float factor = FACTOR_CAPA[e.capa];
        // Posición en mosaico: se corre al revés de la cámara, una fracción según la capa.
        float px = std::fmod(e.base.x - centro.x * factor, tamPantalla.x);
        float py = std::fmod(e.base.y - centro.y * factor, tamPantalla.y);
        if (px < 0.0f) px += tamPantalla.x;
        if (py < 0.0f) py += tamPantalla.y;
        sf::Vector2f punto(px, py);

        // Estela: más larga cuanto más rápido va la cámara y más cerca está la capa (el nitro la alarga).
        float largo = e.tamano + rapidez * factor * 0.035f * (1.0f + 2.5f * nitro);
        sf::Vector2f eje = sentido;
        float adelante = 0.5f;   // qué parte de la estela va delante del punto (0.5 = centrada)
        float medio = e.tamano * 0.5f;
        float brillo = e.brillo;
        sf::Color tinte(200, 230, 255);

        if (h > 1e-4f)
        {
            // Hiperespacio: se aleja del punto de fuga y se estira en una línea de luz hacia él.
            sf::Vector2f desdeFuga = punto - fuga;
            float distancia = std::sqrt(desdeFuga.x * desdeFuga.x + desdeFuga.y * desdeFuga.y) + 1e-3f;
            sf::Vector2f radial = desdeFuga / distancia;
            punto = fuga + desdeFuga * (1.0f + h * (0.6f + factor));
            float largoHiper = e.tamano + h * distancia * (0.5f + 1.2f * factor);
            if (largoHiper > largo)
            {
                largo = largoHiper;
                eje = radial;
                adelante = 0.1f;   // la cabeza adelante, la cola hacia el centro
            }
            medio *= 1.0f + 0.8f * hiperespacio;
            brillo = std::min(255.0f, brillo + 140.0f * hiperespacio);
            tinte = sf::Color(static_cast<std::uint8_t>(200 - 30 * hiperespacio), 230, 255);
        }

        sf::Vector2f costado(-eje.y, eje.x);
        sf::Vector2f a = punto + eje * (largo * adelante);
        sf::Vector2f b = punto - eje * (largo * (1.0f - adelante));
        sf::Color color(tinte.r, tinte.g, tinte.b, static_cast<std::uint8_t>(brillo));
        sf::Color cola(tinte.r, tinte.g, tinte.b, static_cast<std::uint8_t>(brillo * (h > 1e-4f ? 0.15f : 1.0f)));

        sf::Vector2f p1 = a + costado * medio, p2 = a - costado * medio;
        sf::Vector2f p3 = b - costado * medio, p4 = b + costado * medio;
        vertices.append({p1, color});
        vertices.append({p2, color});
        vertices.append({p3, cola});
        vertices.append({p1, color});
        vertices.append({p3, cola});
        vertices.append({p4, cola});
    }
    destino.draw(vertices, sf::BlendAdd);
}
