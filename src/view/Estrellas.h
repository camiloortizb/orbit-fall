#ifndef ESTRELLAS_H
#define ESTRELLAS_H

#include <SFML/Graphics.hpp>
#include <vector>

// VISTA: campo de estrellas en 3 capas para dar profundidad (parallax) y sensación de velocidad.
// Cada capa se mueve una fracción distinta de lo que se mueve la cámara (lejos = lento) y
// se repite en mosaico, así nunca se acaba. Con la nave rápida, las estrellas se estiran.
class Estrellas
{
    private:
        struct Estrella
        {
            sf::Vector2f base;   // posición dentro de un mosaico del tamaño de la pantalla
            float tamano;
            std::uint8_t brillo;
            int capa;
        };

        std::vector<Estrella> estrellas;
        sf::Vector2f tamPantalla;
        sf::VertexArray vertices;

    public:
        static constexpr float FACTOR_CAPA[3] = {0.12f, 0.3f, 0.65f};

        explicit Estrellas(sf::Vector2u tamPantalla, int cantidad = 260);

        // centroCamara y velocidadCamara en píxeles del mundo. Se dibuja en coordenadas de pantalla.
        void dibujar(sf::RenderTarget & destino, sf::Vector2f centroCamara, sf::Vector2f velocidadCamara);
};

#endif
