#include "PantallaBienvenida.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace
{
    // ======================= DISEÑO (para retocar con Camilo) =======================
    namespace diseno
    {
        const char * const TITULO = "ORBIT FALL";
        const char * const SUBTITULO = "Un viaje espacial. Una guerra. Tres sectores.";
        const char * const INVITACION = "Presioná Enter para empezar";
        const char * const PIE = "Programación II  ·  C++17  ·  SFML 3  ·  Box2D  ·  MVC";

        const sf::Color CIAN(0, 240, 255);
        const sf::Color MAGENTA(255, 0, 229);
        const sf::Color TEXTO_SUAVE(170, 220, 235);

        constexpr unsigned int TAMANO_TITULO = 104;
        constexpr float ALTURA_TITULO = 0.34f;      // fracción del alto de la pantalla
        constexpr float DEMORA_POR_LETRA = 0.09f;   // s entre una letra y la siguiente
        constexpr float DURACION_CAIDA = 0.55f;     // s que tarda cada letra en caer
        constexpr float ALTURA_CAIDA = 90.0f;       // px desde donde cae cada letra
        constexpr float RADIO_ORBITA_X = 450.0f;
        constexpr float RADIO_ORBITA_Y = 110.0f;
        constexpr float INCLINACION_ORBITA = -10.0f;   // grados
        constexpr float VUELTAS_POR_SEGUNDO = 0.12f;
        constexpr float CADA_CUANTO_FUGAZ = 4.5f;      // s
    }
    // ================================================================================

    constexpr float PI = 3.14159265f;

    sf::String utf8(const std::string & texto)
    {
        return sf::String::fromUtf8(texto.begin(), texto.end());
    }

    float suavizar(float x)   // 0..1 con frenado al final (ease-out cúbico)
    {
        x = std::clamp(x, 0.0f, 1.0f);
        return 1.0f - (1.0f - x) * (1.0f - x) * (1.0f - x);
    }

    sf::Color conAlpha(sf::Color c, float alpha01)
    {
        c.a = static_cast<std::uint8_t>(255.0f * std::clamp(alpha01, 0.0f, 1.0f));
        return c;
    }

    void textoCentrado(sf::RenderTarget & destino, const sf::Font & fuente, const std::string & texto,
                       unsigned int tamano, sf::Vector2f centro, sf::Color color)
    {
        sf::Text t(fuente, utf8(texto), tamano);
        sf::FloatRect caja = t.getLocalBounds();
        t.setOrigin({caja.position.x + caja.size.x / 2.0f, caja.position.y + caja.size.y / 2.0f});
        t.setPosition({std::round(centro.x), std::round(centro.y)});
        t.setFillColor(color);
        destino.draw(t);
    }
}

void PantallaBienvenida::dibujar(sf::RenderTarget & destino, const sf::Font * titulos, const sf::Font * textos,
                                 float t) const
{
    sf::Vector2f tam = destino.getView().getSize();

    // Viñeta: oscurece arriba y abajo para que el título resalte sobre el fondo de la NASA.
    sf::VertexArray velo(sf::PrimitiveType::Triangles);
    auto franja = [&velo, &tam](float y0, float y1, std::uint8_t a0, std::uint8_t a1)
    {
        sf::Color c0(0, 0, 8, a0), c1(0, 0, 8, a1);
        velo.append({{0.0f, y0}, c0}); velo.append({{tam.x, y0}, c0}); velo.append({{tam.x, y1}, c1});
        velo.append({{0.0f, y0}, c0}); velo.append({{tam.x, y1}, c1}); velo.append({{0.0f, y1}, c1});
    };
    franja(0.0f, tam.y * 0.5f, 170, 60);
    franja(tam.y * 0.5f, tam.y, 60, 200);
    destino.draw(velo);

    sf::Vector2f centroTitulo(tam.x / 2.0f, tam.y * diseno::ALTURA_TITULO);
    dibujarEstrellaFugaz(destino, t);
    dibujarOrbita(destino, centroTitulo, t);
    if (titulos != nullptr)
    {
        dibujarTitulo(destino, *titulos, centroTitulo, t);
    }
    if (textos == nullptr)
    {
        return;
    }

    float letras = static_cast<float>(std::string(diseno::TITULO).size());
    float finTitulo = letras * diseno::DEMORA_POR_LETRA + diseno::DURACION_CAIDA;
    textoCentrado(destino, *textos, diseno::SUBTITULO, 24, {tam.x / 2.0f, tam.y * 0.53f},
                  conAlpha(diseno::TEXTO_SUAVE, (t - finTitulo) / 0.6f));

    if (t > finTitulo + 0.4f)
    {
        float latido = 0.35f + 0.65f * std::abs(std::sin((t - finTitulo) * 2.4f));
        textoCentrado(destino, titulos != nullptr ? *titulos : *textos, diseno::INVITACION, 28,
                      {tam.x / 2.0f, tam.y * 0.74f}, conAlpha(diseno::CIAN, latido));
        textoCentrado(destino, *textos, "ESC  ir directo al menú", 16, {tam.x / 2.0f, tam.y * 0.74f + 40.0f},
                      conAlpha(diseno::TEXTO_SUAVE, 0.7f));
    }
    textoCentrado(destino, *textos, diseno::PIE, 14, {tam.x / 2.0f, tam.y - 28.0f}, conAlpha(diseno::TEXTO_SUAVE, 0.6f));
}

void PantallaBienvenida::dibujarTitulo(sf::RenderTarget & destino, const sf::Font & fuente, sf::Vector2f centro,
                                       float t) const
{
    // Medimos el título entero para saber dónde va cada letra, y después dibujamos letra por letra.
    sf::String titulo = utf8(diseno::TITULO);
    sf::Text entero(fuente, titulo, diseno::TAMANO_TITULO);
    entero.setLetterSpacing(1.3f);
    sf::FloatRect caja = entero.getLocalBounds();
    sf::Vector2f origen(centro.x - caja.position.x - caja.size.x / 2.0f, centro.y - caja.position.y - caja.size.y / 2.0f);
    entero.setPosition(origen);

    float flotar = 4.0f * std::sin(t * 1.6f);
    for (std::size_t i = 0; i < titulo.getSize(); i++)
    {
        if (titulo[i] == U' ')
        {
            continue;
        }
        float avance = suavizar((t - i * diseno::DEMORA_POR_LETRA) / diseno::DURACION_CAIDA);
        if (avance <= 0.0f)
        {
            continue;
        }
        sf::Vector2f lugar = entero.findCharacterPos(i);
        lugar.y += flotar - diseno::ALTURA_CAIDA * (1.0f - avance);

        sf::Text letra(fuente, sf::String(titulo[i]), diseno::TAMANO_TITULO);
        // Brillo neón: la letra en magenta corrida unos píxeles, sumando luz, y encima la cian.
        letra.setFillColor(conAlpha(diseno::MAGENTA, 0.45f * avance));
        for (sf::Vector2f corrido : {sf::Vector2f(-3.0f, 2.0f), sf::Vector2f(3.0f, -2.0f)})
        {
            letra.setPosition(lugar + corrido);
            destino.draw(letra, sf::BlendAdd);
        }
        // Al tocar su lugar la letra destella en blanco y se asienta en cian.
        float destello = std::clamp(1.0f - std::abs(avance - 1.0f) * 6.0f, 0.0f, 1.0f)
                       * std::clamp(1.0f - (t - i * diseno::DEMORA_POR_LETRA - diseno::DURACION_CAIDA) * 3.0f, 0.0f, 1.0f);
        sf::Color color(static_cast<std::uint8_t>(diseno::CIAN.r + (255 - diseno::CIAN.r) * destello),
                        static_cast<std::uint8_t>(diseno::CIAN.g + (255 - diseno::CIAN.g) * destello),
                        255, static_cast<std::uint8_t>(255.0f * avance));
        letra.setFillColor(color);
        letra.setPosition(lugar);
        destino.draw(letra);
    }
}

void PantallaBienvenida::dibujarOrbita(sf::RenderTarget & destino, sf::Vector2f centro, float t) const
{
    // Elipse inclinada alrededor del título; aparece de a poco.
    float aparece = std::clamp(t / 1.5f, 0.0f, 1.0f);
    float inclinacion = diseno::INCLINACION_ORBITA * PI / 180.0f;
    auto puntoEn = [&](float angulo)
    {
        float x = std::cos(angulo) * diseno::RADIO_ORBITA_X;
        float y = std::sin(angulo) * diseno::RADIO_ORBITA_Y;
        return centro + sf::Vector2f(x * std::cos(inclinacion) - y * std::sin(inclinacion),
                                     x * std::sin(inclinacion) + y * std::cos(inclinacion));
    };

    sf::VertexArray linea(sf::PrimitiveType::LineStrip);
    const int PASOS = 160;
    for (int i = 0; i <= PASOS; i++)
    {
        linea.append({puntoEn(2.0f * PI * i / PASOS), conAlpha(diseno::CIAN, 0.28f * aparece)});
    }
    destino.draw(linea, sf::BlendAdd);

    // El planetita y su estela (un arco que se desvanece detrás).
    float angulo = 2.0f * PI * diseno::VUELTAS_POR_SEGUNDO * t;
    sf::VertexArray estela(sf::PrimitiveType::LineStrip);
    for (int i = 0; i <= 40; i++)
    {
        estela.append({puntoEn(angulo - 0.9f * i / 40.0f), conAlpha(diseno::MAGENTA, aparece * (1.0f - i / 40.0f))});
    }
    destino.draw(estela, sf::BlendAdd);
    sf::Vector2f planeta = puntoEn(angulo);
    for (float radio : {14.0f, 8.0f, 4.0f})
    {
        sf::CircleShape brillo(radio);
        brillo.setOrigin({radio, radio});
        brillo.setPosition(planeta);
        brillo.setFillColor(radio > 10.0f ? conAlpha(diseno::MAGENTA, 0.25f * aparece)
                                          : conAlpha(radio > 5.0f ? diseno::MAGENTA : sf::Color::White, aparece));
        destino.draw(brillo, sf::BlendAdd);
    }
}

void PantallaBienvenida::dibujarEstrellaFugaz(sf::RenderTarget & destino, float t) const
{
    float ciclo = std::fmod(t, diseno::CADA_CUANTO_FUGAZ);
    if (ciclo > 0.9f)
    {
        return;
    }
    sf::Vector2f tam = destino.getView().getSize();
    int vuelta = static_cast<int>(t / diseno::CADA_CUANTO_FUGAZ);
    float inicioX = tam.x * (0.15f + 0.6f * std::fmod(vuelta * 0.37f, 1.0f));
    sf::Vector2f direccion(0.8f, 0.6f);
    sf::Vector2f cabeza = sf::Vector2f(inicioX, tam.y * 0.05f) + direccion * (ciclo * 900.0f);
    float alpha = std::sin(ciclo / 0.9f * PI);
    sf::VertexArray rayo(sf::PrimitiveType::Lines);
    rayo.append({cabeza, conAlpha(sf::Color::White, alpha)});
    rayo.append({cabeza - direccion * 140.0f, conAlpha(diseno::CIAN, 0.0f)});
    destino.draw(rayo, sf::BlendAdd);
}
