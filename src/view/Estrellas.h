#ifndef ESTRELLAS_H
#define ESTRELLAS_H

#include <SFML/Graphics.hpp>
#include <vector>

// VISTA: campo de estrellas en 3 capas para dar profundidad (parallax) y sensación de velocidad.
// Cada capa se mueve una fracción distinta de lo que se mueve la cámara (lejos = lento) y
// se repite en mosaico, así nunca se acaba. Con la nave rápida, las estrellas se estiran.
// Hiperespacio (salto entre sectores, estilo Star Wars): las estrellas se corren hacia afuera
// desde un "punto de fuga" (la nave) y se estiran en líneas de luz cada vez más largas.
// El nitro usa el mismo efecto con poca intensidad, más una estela larga en el sentido del movimiento.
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
        // hiperespacio y nitro van de 0 a 1; puntoFuga en píxeles de pantalla (x < 0 = centro).
        void dibujar(sf::RenderTarget & destino, sf::Vector2f centroCamara, sf::Vector2f velocidadCamara,
                     float hiperespacio = 0.0f, sf::Vector2f puntoFuga = {-1.0f, -1.0f}, float nitro = 0.0f);
};

#endif
