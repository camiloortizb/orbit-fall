#ifndef PANTALLA_BIENVENIDA_H
#define PANTALLA_BIENVENIDA_H

#include <SFML/Graphics.hpp>

// VISTA: la pantalla de bienvenida (lo primero que se ve al abrir el juego).
// Es un PRIMER BORRADOR para diseñarla juntos: todos los textos, colores, tamaños y tiempos
// están arriba de PantallaBienvenida.cpp (namespace "diseno"), así se retoca sin tocar la lógica.
// Se dibuja encima del fondo y del campo de estrellas (que la Vista hace derivar despacio).
//
// Animación (t = segundos desde que se abrió la pantalla):
//  - las letras de ORBIT FALL "caen" una por una a su lugar (fall) con brillo neón;
//  - una órbita elíptica gira alrededor del título con un planetita que la recorre (orbit);
//  - cada tanto cruza una estrella fugaz;
//  - "Presioná Enter para empezar" late suave.
class PantallaBienvenida
{
    public:
        // titulos = Orbitron, textos = Share Tech Mono (pueden ser nullptr si no cargaron).
        void dibujar(sf::RenderTarget & destino, const sf::Font * titulos, const sf::Font * textos,
                     float tiempo) const;

    private:
        void dibujarOrbita(sf::RenderTarget & destino, sf::Vector2f centro, float tiempo) const;
        void dibujarTitulo(sf::RenderTarget & destino, const sf::Font & fuente, sf::Vector2f centro, float tiempo) const;
        void dibujarEstrellaFugaz(sf::RenderTarget & destino, float tiempo) const;
};

#endif
