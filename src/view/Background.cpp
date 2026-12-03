#include "Background.h"
#include <algorithm>
#include <iostream>
#include <utility>

namespace
{
    bool cargarTextura(sf::Texture & textura, const std::string & ruta)
    {
        if (!textura.loadFromFile(ruta))
        {
            std::cerr << "[Background] No se pudo cargar " << ruta
                      << " (máximo de la placa: " << sf::Texture::getMaximumSize() << " px)\n";
            return false;
        }
        textura.setSmooth(true);
        return true;
    }
}

Background::Background(sf::Vector2u tamVentana)
    : tamVentana(tamVentana),
      negro(sf::Vector2f(static_cast<float>(tamVentana.x), static_cast<float>(tamVentana.y)))
{
    negro.setFillColor(sf::Color(0, 0, 0, 0));
}

bool Background::cargarInicial(const std::string & ruta)
{
    hayActual = cargarTextura(texActual, ruta);
    enTransicion = false;
    return hayActual;
}

bool Background::cambiarA(const std::string & ruta, bool fundidoNegro)
{
    if (enTransicion)
    {
        terminarTransicion();   // si llega otro cambio, cerramos el anterior de golpe
    }
    // TODO: precargar la textura antes (las de la NASA son grandes y cargarlas acá traba un instante)
    if (!cargarTextura(texNueva, ruta))
    {
        return false;
    }
    if (!hayActual)
    {
        std::swap(texActual, texNueva);
        hayActual = true;
        return true;
    }
    conNegro = fundidoNegro;
    enTransicion = true;
    reloj.restart();
    return true;
}

void Background::terminarTransicion()
{
    std::swap(texActual, texNueva);   // la nueva pasa a ser el fondo actual
    enTransicion = false;
}

void Background::setParallax(float u, float v)
{
    u = std::clamp(u, -1.0f, 1.0f);
    v = std::clamp(v, -1.0f, 1.0f);
    desplazamiento = {-u * MARGEN_PARALLAX_X * tamVentana.x, -v * MARGEN_PARALLAX_Y * tamVentana.y};
}

bool Background::estaEnTransicion() const
{
    return enTransicion;
}

void Background::dibujarCubriendo(sf::RenderTarget & destino, const sf::Texture & textura,
                                  std::uint8_t alpha) const
{
    sf::Vector2u tam = textura.getSize();
    if (tam.x == 0 || tam.y == 0)
    {
        return;
    }
    // Cubre la ventana MÁS el margen del parallax, sin deformar.
    float anchoACubrir = tamVentana.x * (1.0f + 2.0f * MARGEN_PARALLAX_X);
    float altoACubrir = tamVentana.y * (1.0f + 2.0f * MARGEN_PARALLAX_Y);
    float escala = std::max(anchoACubrir / static_cast<float>(tam.x),
                            altoACubrir / static_cast<float>(tam.y));
    sf::Sprite sprite(textura);
    sprite.setOrigin({tam.x / 2.0f, tam.y / 2.0f});
    sprite.setScale({escala, escala});
    sprite.setPosition({tamVentana.x / 2.0f + desplazamiento.x, tamVentana.y / 2.0f + desplazamiento.y});
    sprite.setColor(sf::Color(255, 255, 255, alpha));
    destino.draw(sprite);
}

void Background::dibujar(sf::RenderTarget & destino)
{
    if (!hayActual)
    {
        return;
    }
    if (!enTransicion)
    {
        dibujarCubriendo(destino, texActual, 255);
        return;
    }

    float t = reloj.getElapsedTime().asSeconds();

    if (!conNegro)
    {
        // Crossfade: nuevo abajo, viejo encima con alpha 255 -> 0.
        float progreso = std::min(t / DURACION_CROSSFADE, 1.0f);
        auto alpha = static_cast<std::uint8_t>(255.0f * (1.0f - progreso));
        dibujarCubriendo(destino, texNueva, 255);
        dibujarCubriendo(destino, texActual, alpha);
        if (progreso >= 1.0f)
        {
            terminarTransicion();
        }
        return;
    }

    // Fundido a negro: primera mitad oscurece sobre el viejo, segunda aclara sobre el nuevo.
    float mitad = DURACION_NEGRO / 2.0f;
    float alphaNegro;
    if (t < mitad)
    {
        dibujarCubriendo(destino, texActual, 255);
        alphaNegro = 255.0f * (t / mitad);
    }
    else
    {
        dibujarCubriendo(destino, texNueva, 255);
        alphaNegro = 255.0f * std::max(0.0f, 1.0f - (t - mitad) / mitad);
    }
    negro.setFillColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(alphaNegro)));
    destino.draw(negro);
    if (t >= DURACION_NEGRO)
    {
        terminarTransicion();
    }
}
