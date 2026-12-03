#ifndef BACKGROUND_H
#define BACKGROUND_H

#include <SFML/Graphics.hpp>
#include <string>

// VISTA: el fondo de la NASA y la transición entre sectores.
// - Cada imagen se escala "cubriendo" la ventana sin deformarse:
//   escala = max(anchoVentana / anchoImagen, altoVentana / altoImagen), centrada
//   (un poco más grande, para que sobre margen para el parallax).
// - Crossfade (0.5 s): el fondo nuevo abajo y el viejo encima, con alpha de 255 a 0
//   medido con un sf::Clock.
// - Opcional, fundido a negro (0.25 s): un rectángulo negro sube a opaco, se cambia
//   el fondo con la pantalla a oscuras y vuelve a transparente.
class Background
{
    private:
        sf::Vector2u tamVentana;
        sf::Texture texActual;
        sf::Texture texNueva;      // la que entra durante la transición
        bool hayActual = false;
        bool enTransicion = false;
        bool conNegro = false;
        sf::Clock reloj;
        sf::RectangleShape negro;
        sf::Vector2f desplazamiento{0.0f, 0.0f};   // parallax, en píxeles

        void dibujarCubriendo(sf::RenderTarget & destino, const sf::Texture & textura,
                              std::uint8_t alpha) const;
        void terminarTransicion();

    public:
        static constexpr float DURACION_CROSSFADE = 0.5f;
        static constexpr float DURACION_NEGRO = 0.25f;

        explicit Background(sf::Vector2u tamVentana);

        Background(const Background &) = delete;
        Background & operator=(const Background &) = delete;

        bool cargarInicial(const std::string & ruta);                  // sin transición
        bool cambiarA(const std::string & ruta, bool fundidoNegro = false);
        void dibujar(sf::RenderTarget & destino);                       // avanza la transición
        bool estaEnTransicion() const;

        // Parallax: u y v van de -1 a 1 (posición de la cámara dentro del mapa).
        // El fondo se corre al revés y mucho menos que la cámara: parece estar "lejos".
        void setParallax(float u, float v);
        static constexpr float MARGEN_PARALLAX_X = 0.06f;   // fracción de la pantalla
        static constexpr float MARGEN_PARALLAX_Y = 0.18f;
};

#endif
