#include "Vista.h"
#include "Rutas.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>

namespace
{
    bool cargarTextura(sf::Texture & textura, const std::string & ruta, bool mipmaps = true)
    {
        if (!textura.loadFromFile(ruta))
        {
            std::cerr << "[Vista] No se pudo cargar " << ruta << "\n";
            return false;
        }
        textura.setSmooth(true);
        // Las imágenes son mucho más grandes que como se dibujan: con mipmaps se ven prolijas al achicarlas.
        if (mipmaps && !textura.generateMipmap())
        {
            std::cerr << "[Vista] Sin mipmaps para " << ruta << "\n";
        }
        return true;
    }

    constexpr float PI = 3.14159265f;
    const sf::Color CIAN(0, 240, 255);
    const sf::Color MAGENTA(255, 0, 229);
    const sf::Color TEXTO_SUAVE(170, 220, 235);

    const char * const NOMBRE_ARMA[4] = {"LASER", "DOBLE", "PLASMA", "MISIL"};

    sf::String utf8(const std::string & texto)
    {
        return sf::String::fromUtf8(texto.begin(), texto.end());   // para que salgan las tildes
    }

    std::string conCeros(int numero, int digitos)
    {
        std::string texto = std::to_string(numero);
        while (static_cast<int>(texto.size()) < digitos) texto = "0" + texto;
        return texto;
    }
}

Vista::Vista(unsigned int ancho, unsigned int alto, const std::string & titulo)
    : ventana(sf::VideoMode({ancho, alto}), titulo),
      camara(sf::FloatRect({0.0f, 0.0f}, {static_cast<float>(ancho), static_cast<float>(alto)})),
      vistaHUD(sf::FloatRect({0.0f, 0.0f}, {static_cast<float>(ancho), static_cast<float>(alto)})),
      centroCamara(ancho / 2.0f, alto / 2.0f),
      tamMundo(static_cast<float>(ancho), static_cast<float>(alto)),
      fondo({ancho, alto}),
      estrellas({ancho, alto})
{
    ventana.setFramerateLimit(60);
    ventana.requestFocus();   // al lanzar desde Code::Blocks la consola puede quedarse con el foco
}

bool Vista::cargarRecursos()
{
    bool todoBien = true;
    for (int i = 0; i < 3; i++)
    {
        todoBien = cargarTextura(texNaves[i], rutas::NAVES[i]) && todoBien;
        todoBien = cargarTextura(texEnemigos[i], rutas::ENEMIGOS[i]) && todoBien;
        todoBien = cargarTextura(texBalasEnemigas[i], rutas::BALAS_ENEMIGAS[i]) && todoBien;
    }
    for (int i = 0; i < 4; i++)
    {
        todoBien = cargarTextura(texBalasJugador[i], rutas::BALAS_JUGADOR[i]) && todoBien;
    }
    todoBien = cargarTextura(texVida, rutas::HUD_VIDA) && todoBien;
    todoBien = cargarTextura(texCasco, rutas::HUD_CASCO) && todoBien;
    todoBien = cargarTextura(texEscudo, rutas::HUD_ESCUDO) && todoBien;
    todoBien = cargarTextura(texCombustible, rutas::HUD_COMBUSTIBLE) && todoBien;
    for (int n = 1; n <= 14; n++)
    {
        // Sin mipmaps: los marcos se dibujan a su tamaño o más grandes (9-slice).
        todoBien = cargarTextura(bordesCian[n], rutas::borde(n, false), false) && todoBien;
        todoBien = cargarTextura(bordesMagenta[n], rutas::borde(n, true), false) && todoBien;
    }

    hayFuentes = fuenteTitulos.openFromFile(rutas::FUENTE_TITULOS)
              && fuenteHUD.openFromFile(rutas::FUENTE_HUD);
    if (!hayFuentes)
    {
        std::cerr << "[Vista] No se pudieron abrir las fuentes de assets/fonts: el HUD va sin texto\n";
        todoBien = false;
    }

    if (!fondo.cargarInicial(rutas::FONDOS[rutas::FONDO_DE_SECTOR[0]]))
    {
        std::cerr << "[Vista] Pruebo con otro fondo más chico\n";
        todoBien = fondo.cargarInicial(rutas::FONDOS[4]) && todoBien;
    }

    todoBien = audio.cargar() && todoBien;
    faltanRecursos = !todoBien;
    return todoBien;
}

// ---------------------------------------------------------------- ventana, teclado y mouse

bool Vista::estaAbierta() const
{
    return ventana.isOpen();
}

void Vista::procesarEventos()
{
    focoPerdido = false;
    while (const std::optional evento = ventana.pollEvent())
    {
        if (evento->is<sf::Event::Closed>())
        {
            ventana.close();
        }
        else if (evento->is<sf::Event::FocusLost>())
        {
            focoPerdido = true;   // el Controlador pausa (y no despausa solo al volver)
        }
        else if (evento->is<sf::Event::MouseMoved>() || evento->is<sf::Event::MouseButtonPressed>())
        {
            mouseUsado = true;
            relojMouse.restart();
        }
    }
}

Entrada Vista::leerEntrada() const
{
    Entrada entrada;
    entrada.perdioFoco = focoPerdido;
    if (!ventana.hasFocus())
    {
        return entrada;   // isKeyPressed lee el teclado de todo el sistema: sin foco, no hacemos nada
        // (si no responde ninguna tecla: hacer clic en la ventana del juego para darle el foco)
    }
    using Tecla = sf::Keyboard::Key;
    auto apretada = [](Tecla tecla) { return sf::Keyboard::isKeyPressed(tecla); };
    entrada.izquierda = apretada(Tecla::Left) || apretada(Tecla::A);
    entrada.derecha = apretada(Tecla::Right) || apretada(Tecla::D);
    entrada.arriba = apretada(Tecla::Up) || apretada(Tecla::W);
    entrada.abajo = apretada(Tecla::Down) || apretada(Tecla::S);
    bool clic = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
    entrada.disparar = apretada(Tecla::Space) || clic;
    entrada.dash = apretada(Tecla::LShift) || apretada(Tecla::RShift);
    entrada.misil = sf::Mouse::isButtonPressed(sf::Mouse::Button::Right) || apretada(Tecla::E);
    entrada.pausa = apretada(Tecla::P);
    entrada.salir = apretada(Tecla::Escape);
    entrada.confirmar = apretada(Tecla::Enter) || apretada(Tecla::S);
    entrada.cancelar = apretada(Tecla::N);
    entrada.reintentar = apretada(Tecla::R);
    entrada.continuar = apretada(Tecla::C);

    // El mouse apunta si se usó en los últimos segundos (si no, se juega solo con teclado).
    entrada.mouseActivo = clic || (mouseUsado && relojMouse.getElapsedTime().asSeconds() < 6.0f);
    sf::Vector2f mundo = ventana.mapPixelToCoords(sf::Mouse::getPosition(ventana), camara);
    entrada.mouseX = mundo.x;
    entrada.mouseY = mundo.y;
    return entrada;
}

void Vista::cerrar()
{
    audio.detenerTodo();
    ventana.close();
}

void Vista::mostrarCursor(bool visible)
{
    ventana.setMouseCursorVisible(visible);
}

// ---------------------------------------------------------------- cámara

void Vista::setTamanoMundo(float ancho, float alto)
{
    tamMundo = {ancho, alto};
}

void Vista::actualizarCamara(float objetivoX, float objetivoY, float velocidadX, float velocidadY, float dt)
{
    // Mira un poco hacia adelante de la nave (hacia donde va) y la sigue con suavizado exponencial.
    sf::Vector2f objetivo(objetivoX + velocidadX * 0.25f, objetivoY + velocidadY * 0.25f);
    sf::Vector2f anterior = centroCamara;
    float suavizado = 1.0f - std::exp(-6.0f * dt);
    centroCamara += (objetivo - centroCamara) * suavizado;

    // Que no se vea afuera del mapa.
    sf::Vector2f medio = camara.getSize() / 2.0f;
    centroCamara.x = (tamMundo.x <= 2.0f * medio.x) ? tamMundo.x / 2.0f
                     : std::clamp(centroCamara.x, medio.x, tamMundo.x - medio.x);
    centroCamara.y = (tamMundo.y <= 2.0f * medio.y) ? tamMundo.y / 2.0f
                     : std::clamp(centroCamara.y, medio.y, tamMundo.y - medio.y);
    if (dt > 0.0f)
    {
        velocidadCamara = (centroCamara - anterior) / dt;
    }

    // Parallax del fondo: posición de la cámara dentro del mapa, de -1 a 1.
    float u = (tamMundo.x > 2.0f * medio.x) ? (centroCamara.x - tamMundo.x / 2.0f) / (tamMundo.x / 2.0f - medio.x) : 0.0f;
    float v = (tamMundo.y > 2.0f * medio.y) ? (centroCamara.y - tamMundo.y / 2.0f) / (tamMundo.y / 2.0f - medio.y) : 0.0f;
    fondo.setParallax(u, v);
}

void Vista::centrarCamara(float x, float y)
{
    centroCamara = {x, y};
    velocidadCamara = {0.0f, 0.0f};
    actualizarCamara(x, y, 0.0f, 0.0f, 0.0f);
}

// ---------------------------------------------------------------- dibujo: utilidades

void Vista::dibujarTextura(const sf::Texture & textura, sf::Vector2f posicion, float alto,
                           float anguloGrados, sf::Vector2f escalaExtra, sf::Color color)
{
    sf::Vector2u tam = textura.getSize();
    if (tam.x == 0 || tam.y == 0)
    {
        return;   // no se cargó: no dibujamos nada (ya avisó cargarRecursos)
    }
    float escala = alto / static_cast<float>(tam.y);
    sf::Sprite sprite(textura);
    sprite.setOrigin({tam.x / 2.0f, tam.y / 2.0f});
    sprite.setScale({escala * escalaExtra.x, escala * escalaExtra.y});
    sprite.setRotation(sf::degrees(anguloGrados));
    sprite.setPosition(posicion);
    sprite.setColor(color);
    ventana.draw(sprite);
}

void Vista::dibujarPanel(const sf::Texture & textura, sf::FloatRect rect, float m, float M, sf::Color tinte)
{
    sf::Vector2u tam = textura.getSize();
    if (tam.x == 0)
    {
        return;
    }
    float tw = static_cast<float>(tam.x);
    float th = static_cast<float>(tam.y);
    // Cortes en pantalla y en la textura: 4 x 4 líneas -> 3 x 3 pedazos.
    float px[4] = {rect.position.x, rect.position.x + M, rect.position.x + rect.size.x - M, rect.position.x + rect.size.x};
    float py[4] = {rect.position.y, rect.position.y + M, rect.position.y + rect.size.y - M, rect.position.y + rect.size.y};
    float tx[4] = {0.0f, m, tw - m, tw};
    float ty[4] = {0.0f, m, th - m, th};

    sf::VertexArray malla(sf::PrimitiveType::Triangles);
    for (int fila = 0; fila < 3; fila++)
    {
        for (int col = 0; col < 3; col++)
        {
            sf::Vertex a{{px[col], py[fila]}, tinte, {tx[col], ty[fila]}};
            sf::Vertex b{{px[col + 1], py[fila]}, tinte, {tx[col + 1], ty[fila]}};
            sf::Vertex c{{px[col + 1], py[fila + 1]}, tinte, {tx[col + 1], ty[fila + 1]}};
            sf::Vertex d{{px[col], py[fila + 1]}, tinte, {tx[col], ty[fila + 1]}};
            malla.append(a); malla.append(b); malla.append(c);
            malla.append(a); malla.append(c); malla.append(d);
        }
    }
    sf::RenderStates estados;
    estados.texture = &textura;
    ventana.draw(malla, estados);
}

void Vista::dibujarTexto(const sf::Font & fuente, const std::string & texto, unsigned int tamano,
                         sf::Vector2f posicion, sf::Color color, int alineacion)
{
    if (!hayFuentes)
    {
        return;
    }
    sf::Text t(fuente, utf8(texto), tamano);
    t.setFillColor(color);
    sf::FloatRect caja = t.getLocalBounds();
    float origenX = caja.position.x;
    if (alineacion == 0) origenX += caja.size.x / 2.0f;
    if (alineacion == 1) origenX += caja.size.x;
    t.setOrigin({origenX, 0.0f});
    t.setPosition({std::round(posicion.x), std::round(posicion.y)});
    ventana.draw(t);
}

void Vista::dibujarBarra(sf::FloatRect rect, float valor01, sf::Color color, bool titilar)
{
    sf::RectangleShape fondoBarra(rect.size);
    fondoBarra.setPosition(rect.position);
    fondoBarra.setFillColor(sf::Color(0, 0, 0, 150));
    fondoBarra.setOutlineThickness(1.0f);
    fondoBarra.setOutlineColor(sf::Color(color.r, color.g, color.b, 120));
    ventana.draw(fondoBarra);

    if (titilar && std::fmod(relojGeneral.getElapsedTime().asSeconds(), 0.5f) < 0.25f)
    {
        return;
    }
    sf::RectangleShape relleno({rect.size.x * std::clamp(valor01, 0.0f, 1.0f), rect.size.y});
    relleno.setPosition(rect.position);
    relleno.setFillColor(color);
    ventana.draw(relleno);
}

void Vista::oscurecerPantalla(std::uint8_t alpha)
{
    sf::Vector2f tam = vistaHUD.getSize();
    sf::RectangleShape velo(tam);
    velo.setFillColor(sf::Color(0, 0, 0, alpha));
    ventana.draw(velo);
}

void Vista::dibujarCartel(const std::string & titulo, const std::vector<std::string> & lineas, bool magenta)
{
    ventana.setView(vistaHUD);
    sf::Vector2f tam = vistaHUD.getSize();
    float ancho = 720.0f;
    float alto = 120.0f + 36.0f * lineas.size();
    sf::FloatRect rect({(tam.x - ancho) / 2.0f, (tam.y - alto) / 2.0f}, {ancho, alto});
    dibujarPanel(magenta ? bordesMagenta[12] : bordesCian[12], rect, 16.0f, 22.0f);
    dibujarTexto(fuenteTitulos, titulo, 40, {tam.x / 2.0f, rect.position.y + 24.0f}, magenta ? MAGENTA : CIAN, 0);
    for (size_t i = 0; i < lineas.size(); i++)
    {
        dibujarTexto(fuenteHUD, lineas[i], 22, {tam.x / 2.0f, rect.position.y + 92.0f + 36.0f * i}, TEXTO_SUAVE, 0);
    }
}

// ---------------------------------------------------------------- dibujo: mundo

void Vista::limpiar()
{
    ventana.clear(sf::Color::Black);
}

void Vista::dibujarFondo()
{
    ventana.setView(vistaHUD);   // el fondo y las estrellas van en coordenadas de pantalla
    fondo.dibujar(ventana);
    estrellas.dibujar(ventana, centroCamara, velocidadCamara);
}

void Vista::empezarMundo()
{
    sf::View conTemblor = camara;
    sf::Vector2f centro = centroCamara;
    if (temblor > 0.1f)
    {
        float t = relojGeneral.getElapsedTime().asSeconds();
        centro += sf::Vector2f(std::sin(t * 90.0f) * temblor, std::cos(t * 71.0f) * temblor);
    }
    conTemblor.setCenter(centro);
    ventana.setView(conTemblor);
}

void Vista::dibujarEnemigo(float x, float y, float anguloGrados, int tipoEnemigo, float vida01, bool alerta,
                           float destello01)
{
    // Los PNG de enemigos miran hacia abajo; el ángulo del Modelo es 0 = arriba, por eso + 180.
    sf::Color color = sf::Color::White;
    if (alerta && std::fmod(relojGeneral.getElapsedTime().asSeconds(), 0.16f) < 0.08f)
    {
        color = sf::Color(255, 90, 90);   // el jefe titila en rojo antes de embestir
    }
    float alto = ALTO_ENEMIGO[tipoEnemigo];
    dibujarTextura(texEnemigos[tipoEnemigo], {x, y}, alto, anguloGrados + 180.0f, {1.0f, 1.0f}, color);
    if (destello01 > 0.0f)
    {
        // "Hit flash": la misma imagen otra vez, sumando luz (BlendAdd), así se ve blanca un instante.
        sf::Vector2u tam = texEnemigos[tipoEnemigo].getSize();
        if (tam.y > 0)
        {
            sf::Sprite brillo(texEnemigos[tipoEnemigo]);
            float escala = alto / static_cast<float>(tam.y);
            brillo.setOrigin({tam.x / 2.0f, tam.y / 2.0f});
            brillo.setScale({escala, escala});
            brillo.setRotation(sf::degrees(anguloGrados + 180.0f));
            brillo.setPosition({x, y});
            brillo.setColor(sf::Color(255, 255, 255, static_cast<std::uint8_t>(255.0f * std::min(1.0f, destello01))));
            ventana.draw(brillo, sf::BlendAdd);
            ventana.draw(brillo, sf::BlendAdd);
        }
    }

    if (tipoEnemigo != 0 && vida01 < 1.0f)   // barra de vida para jefe y élite
    {
        float ancho = alto * 0.8f;
        dibujarBarra(sf::FloatRect({x - ancho / 2.0f, y - alto * 0.62f}, {ancho, 5.0f}), vida01,
                     tipoEnemigo == 1 ? sf::Color(255, 70, 70) : MAGENTA);
    }
}

void Vista::dibujarPickup(float x, float y, int tipoPickup, float vida01)
{
    // Los últimos 2 s titila (avisa que se va).
    float t = relojGeneral.getElapsedTime().asSeconds();
    if (vida01 < 0.25f && std::fmod(t, 0.2f) < 0.1f)
    {
        return;
    }
    const sf::Color COLORES[4] = {sf::Color(60, 255, 120), sf::Color(255, 200, 0), CIAN, MAGENTA};
    sf::Color color = COLORES[std::clamp(tipoPickup, 0, 3)];
    float pulso = 1.0f + 0.12f * std::sin(t * 8.0f);

    sf::CircleShape aro(22.0f * pulso);
    aro.setOrigin({aro.getRadius(), aro.getRadius()});
    aro.setPosition({x, y});
    aro.setFillColor(sf::Color(color.r, color.g, color.b, 40));
    aro.setOutlineThickness(2.5f);
    aro.setOutlineColor(color);
    ventana.draw(aro, sf::BlendAdd);

    const sf::Texture * icono = &texCasco;
    if (tipoPickup == 1) icono = &texCombustible;
    else if (tipoPickup == 2) icono = &texEscudo;
    else if (tipoPickup == 3) icono = &texBalasJugador[1];
    sf::Vector2u tam = icono->getSize();
    float alto = (tam.x > 0 && tam.y > 0) ? std::min(26.0f, 30.0f * tam.y / static_cast<float>(tam.x)) : 26.0f;
    dibujarTextura(*icono, {x, y}, alto, 0.0f);
}

void Vista::dibujarBala(float x, float y, float anguloGrados, int tipoBala, bool delJugador, int tipoEnemigo)
{
    if (delJugador)
    {
        dibujarTextura(texBalasJugador[tipoBala], {x, y}, ALTO_BALA, anguloGrados);
    }
    else
    {
        // Los PNG de balas enemigas apuntan hacia abajo.
        dibujarTextura(texBalasEnemigas[tipoEnemigo], {x, y}, ALTO_BALA, anguloGrados + 180.0f);
    }
}

void Vista::dibujarNave(float x, float y, float anguloGrados, int tipoNave, float velocidad,
                        float inclinacion, bool invulnerable)
{
    animaciones.setEstadoNave(velocidad, inclinacion);

    float radianes = anguloGrados * PI / 180.0f;
    sf::Vector2f adelante(std::sin(radianes), -std::cos(radianes));   // y crece hacia abajo

    // Idle (flotación) + retroceso del disparo.
    sf::Vector2f posicion(x, y + animaciones.getFlotacion());
    posicion -= adelante * animaciones.getRetroceso();

    // La llama va primero, así queda "detrás" de la nave.
    sf::Vector2f cola = posicion - adelante * (ALTO_NAVE * 0.42f);
    animaciones.dibujarLlama(ventana, cola, anguloGrados, ALTO_NAVE * 0.8f);

    sf::Color color = sf::Color::White;
    if (invulnerable && std::fmod(relojGeneral.getElapsedTime().asSeconds(), 0.2f) < 0.1f)
    {
        color = sf::Color(255, 255, 255, 90);   // titila mientras es invulnerable
    }
    dibujarTextura(texNaves[tipoNave], posicion, ALTO_NAVE,
                   anguloGrados + animaciones.getInclinacionGrados(),
                   {animaciones.getEscalaGiro(), 1.0f}, color);
}

void Vista::dibujarEfectos()
{
    animaciones.dibujarEfectos(ventana);
}

void Vista::dibujarMira(float x, float y)
{
    // Mira neón: anillo + cruz, en coordenadas del mundo.
    sf::CircleShape anillo(11.0f);
    anillo.setOrigin({11.0f, 11.0f});
    anillo.setPosition({x, y});
    anillo.setFillColor(sf::Color::Transparent);
    anillo.setOutlineThickness(2.0f);
    anillo.setOutlineColor(MAGENTA);
    ventana.draw(anillo, sf::BlendAdd);
    sf::RectangleShape linea({8.0f, 2.0f});
    linea.setOrigin({-7.0f, 1.0f});
    linea.setFillColor(MAGENTA);
    for (int i = 0; i < 4; i++)
    {
        linea.setPosition({x, y});
        linea.setRotation(sf::degrees(90.0f * i));
        ventana.draw(linea, sf::BlendAdd);
    }
}

// ---------------------------------------------------------------- HUD

void Vista::dibujarHUD(const DatosHUD & d)
{
    ventana.setView(vistaHUD);
    sf::Vector2f tam = vistaHUD.getSize();
    float t = relojGeneral.getElapsedTime().asSeconds();

    if (destelloRojo > 0.0f)   // golpe: la pantalla se tiñe de rojo un instante
    {
        sf::RectangleShape rojo(tam);
        rojo.setFillColor(sf::Color(255, 0, 40, static_cast<std::uint8_t>(110.0f * destelloRojo)));
        ventana.draw(rojo);
    }

    // --- Arriba a la izquierda: puntos, sector y vidas ---
    sf::FloatRect panelPuntos({16.0f, 16.0f}, {330.0f, 112.0f});
    dibujarPanel(bordesCian[13], panelPuntos, 16.0f, 18.0f, sf::Color(255, 255, 255, 230));
    dibujarTexto(fuenteHUD, "PUNTOS", 15, {34.0f, 26.0f}, TEXTO_SUAVE);
    dibujarTexto(fuenteTitulos, conCeros(d.puntos, 6), 32, {34.0f, 42.0f}, CIAN);
    dibujarTexto(fuenteHUD, "SECTOR", 15, {330.0f, 26.0f}, TEXTO_SUAVE, 1);
    dibujarTexto(fuenteTitulos, std::to_string(d.sector) + "/" + std::to_string(d.sectorMaximo), 32,
                 {330.0f, 42.0f}, MAGENTA, 1);
    if (d.vidas <= 5)
    {
        for (int i = 0; i < d.vidas; i++)
        {
            dibujarTextura(texVida, {44.0f + i * 32.0f, 104.0f}, 24.0f, 0.0f);
        }
    }
    else   // muchas vidas (partida editada a mano): un corazón y el número, para no pisar el récord
    {
        dibujarTextura(texVida, {44.0f, 104.0f}, 24.0f, 0.0f);
        dibujarTexto(fuenteHUD, "x" + std::to_string(d.vidas), 18, {62.0f, 92.0f}, TEXTO_SUAVE);
    }
    dibujarTexto(fuenteHUD, "RÉCORD " + conCeros(std::max(d.record, d.puntos), 6), 13, {330.0f, 96.0f},
                 d.puntos > d.record && d.record > 0 ? MAGENTA : TEXTO_SUAVE, 1);

    // --- Combo (debajo de los puntos, solo mientras dura) ---
    if (d.combo >= 2)
    {
        float crece = d.multiplicador > 1 ? 1.0f + 0.08f * std::sin(t * 14.0f) : 1.0f;
        std::string texto = "COMBO " + std::to_string(d.combo) + (d.multiplicador > 1 ? "  x" + std::to_string(d.multiplicador) : "");
        dibujarTexto(fuenteTitulos, texto, static_cast<unsigned int>(22.0f * crece), {34.0f, 138.0f},
                     d.multiplicador > 1 ? MAGENTA : CIAN);
        dibujarBarra(sf::FloatRect({34.0f, 168.0f}, {200.0f, 5.0f}), d.combo01, d.multiplicador > 1 ? MAGENTA : CIAN);
    }

    // --- Abajo a la izquierda: casco, escudo y combustible ---
    sf::FloatRect panelBarras({16.0f, tam.y - 16.0f - 136.0f}, {380.0f, 136.0f});
    dibujarPanel(bordesCian[11], panelBarras, 16.0f, 18.0f, sf::Color(255, 255, 255, 230));
    struct Fila { const sf::Texture * icono; const char * nombre; float valor; sf::Color color; bool titila; };
    Fila filas[3] = {
        {&texCasco, "CASCO", d.casco01, d.casco01 < 0.35f ? sf::Color(255, 60, 60) : sf::Color(60, 255, 120), false},
        {&texEscudo, "ESCUDO", d.escudo01, CIAN, false},
        {&texCombustible, "COMBUSTIBLE", d.combustible01, sf::Color(255, 200, 0), d.combustible01 < 0.2f}
    };
    for (int i = 0; i < 3; i++)
    {
        float y = panelBarras.position.y + 18.0f + i * 38.0f;
        // Los íconos son de proporciones distintas (algunos muy anchos): los encajamos en 30x24.
        sf::Vector2u t = filas[i].icono->getSize();
        float altoIcono = (t.x > 0 && t.y > 0) ? std::min(24.0f, 30.0f * t.y / static_cast<float>(t.x)) : 24.0f;
        dibujarTextura(*filas[i].icono, {44.0f, y + 14.0f}, altoIcono, 0.0f);
        dibujarTexto(fuenteHUD, filas[i].nombre, 14, {72.0f, y - 2.0f}, TEXTO_SUAVE);
        dibujarBarra(sf::FloatRect({72.0f, y + 17.0f}, {300.0f, 9.0f}), filas[i].valor, filas[i].color, filas[i].titila);
    }

    // --- Abajo a la derecha: arma, nave y dash ---
    sf::FloatRect panelArma({tam.x - 16.0f - 300.0f, tam.y - 16.0f - 136.0f}, {300.0f, 136.0f});
    dibujarPanel(bordesMagenta[12], panelArma, 16.0f, 18.0f, sf::Color(255, 255, 255, 230));
    float ax = panelArma.position.x;
    float ay = panelArma.position.y;
    dibujarTextura(texBalasJugador[d.arma], {ax + 38.0f, ay + 38.0f}, 34.0f, 0.0f);
    dibujarTexto(fuenteHUD, "ARMA", 14, {ax + 64.0f, ay + 16.0f}, TEXTO_SUAVE);
    dibujarTexto(fuenteTitulos, NOMBRE_ARMA[d.arma], 22, {ax + 64.0f, ay + 32.0f}, MAGENTA);
    if (d.armaExtra01 > 0.0f)   // pickup de arma: cuánto le queda
    {
        dibujarBarra(sf::FloatRect({ax + 64.0f, ay + 62.0f}, {110.0f, 5.0f}), d.armaExtra01, MAGENTA, d.armaExtra01 < 0.25f);
    }
    if (d.tieneMisil)
    {
        dibujarTexto(fuenteHUD, d.misil01 >= 1.0f ? "MISIL LISTO" : "MISIL ...", 12,
                     {ax + 64.0f, ay + 68.0f}, d.misil01 >= 1.0f ? MAGENTA : TEXTO_SUAVE);
    }
    dibujarTextura(texNaves[d.nave], {ax + 236.0f, ay + 40.0f}, 44.0f, 0.0f);
    dibujarTexto(fuenteHUD, "NAVE " + std::to_string(d.nave + 1), 14, {ax + 200.0f, ay + 66.0f}, TEXTO_SUAVE);
    dibujarTexto(fuenteHUD, d.dash01 >= 1.0f ? "DASH [SHIFT] LISTO" : "DASH [SHIFT]", 14, {ax + 20.0f, ay + 86.0f},
                 d.dash01 >= 1.0f ? CIAN : TEXTO_SUAVE);
    dibujarBarra(sf::FloatRect({ax + 20.0f, ay + 106.0f}, {260.0f, 8.0f}), d.dash01, CIAN);

    // --- Arriba a la derecha: minimapa del sector (franja vertical) y avance ---
    const float ANCHO_MAPA = 64.0f;
    const float ALTO_MAPA = 230.0f;
    sf::FloatRect panelMapa({tam.x - 16.0f - 150.0f, 16.0f}, {150.0f, 300.0f});
    dibujarPanel(bordesMagenta[1], panelMapa, 16.0f, 16.0f, sf::Color(255, 255, 255, 220));
    sf::Vector2f mapa(panelMapa.position.x + 18.0f, panelMapa.position.y + 20.0f);
    sf::RectangleShape marcoMapa({ANCHO_MAPA, ALTO_MAPA});
    marcoMapa.setPosition(mapa);
    marcoMapa.setFillColor(sf::Color(0, 0, 0, 120));
    marcoMapa.setOutlineThickness(1.0f);
    marcoMapa.setOutlineColor(sf::Color(255, 0, 229, 140));
    ventana.draw(marcoMapa);
    // Lo que se ve en pantalla.
    sf::RectangleShape visible({d.vistaAncho01 * ANCHO_MAPA, d.vistaAlto01 * ALTO_MAPA});
    visible.setOrigin(visible.getSize() / 2.0f);
    visible.setPosition({mapa.x + d.jugadorX01 * ANCHO_MAPA, mapa.y + d.jugadorY01 * ALTO_MAPA});
    visible.setFillColor(sf::Color(0, 240, 255, 30));
    ventana.draw(visible);
    for (const PuntoRadar & p : d.radar)
    {
        sf::CircleShape punto(p.tipo == 1 ? 3.5f : 2.0f);
        punto.setOrigin({punto.getRadius(), punto.getRadius()});
        punto.setPosition({mapa.x + p.x01 * ANCHO_MAPA, mapa.y + p.y01 * ALTO_MAPA});
        punto.setFillColor(p.tipo == 1 ? sf::Color(255, 60, 60) : (p.tipo == 2 ? MAGENTA : sf::Color(255, 120, 80)));
        ventana.draw(punto);
    }
    sf::CircleShape yo(3.0f);
    yo.setOrigin({3.0f, 3.0f});
    yo.setPosition({mapa.x + d.jugadorX01 * ANCHO_MAPA, mapa.y + d.jugadorY01 * ALTO_MAPA});
    yo.setFillColor(CIAN);
    ventana.draw(yo);
    // Barra vertical de avance al lado del mapa.
    float avance = std::clamp(d.progreso01, 0.0f, 1.0f);
    sf::RectangleShape barraFondo({10.0f, ALTO_MAPA});
    barraFondo.setPosition({mapa.x + ANCHO_MAPA + 22.0f, mapa.y});
    barraFondo.setFillColor(sf::Color(0, 0, 0, 150));
    barraFondo.setOutlineThickness(1.0f);
    barraFondo.setOutlineColor(sf::Color(0, 240, 255, 120));
    ventana.draw(barraFondo);
    sf::RectangleShape barraAvance({10.0f, ALTO_MAPA * avance});
    barraAvance.setPosition({mapa.x + ANCHO_MAPA + 22.0f, mapa.y + ALTO_MAPA * (1.0f - avance)});
    barraAvance.setFillColor(CIAN);
    ventana.draw(barraAvance);
    dibujarTexto(fuenteHUD, "AVANCE " + std::to_string(static_cast<int>(avance * 100.0f)) + "%", 13,
                 {panelMapa.position.x + 75.0f, mapa.y + ALTO_MAPA + 8.0f}, TEXTO_SUAVE, 0);
    dibujarTexto(fuenteHUD, "BAJAS " + std::to_string(d.bajasSector) + "/" + std::to_string(d.bajasNecesarias), 13,
                 {panelMapa.position.x + 75.0f, mapa.y + ALTO_MAPA + 26.0f}, TEXTO_SUAVE, 0);

    // --- Cartel de sector (aparece y se desvanece) ---
    float tb = relojBanner.getElapsedTime().asSeconds();
    if (!textoBanner.empty() && tb < 2.2f)
    {
        float alpha = tb < 0.3f ? tb / 0.3f : (tb > 1.6f ? std::max(0.0f, 1.0f - (tb - 1.6f) / 0.6f) : 1.0f);
        sf::Color color(0, 240, 255, static_cast<std::uint8_t>(255.0f * alpha));
        sf::FloatRect rect({tam.x / 2.0f - 220.0f, 150.0f}, {440.0f, 84.0f});
        dibujarPanel(bordesCian[14], rect, 16.0f, 18.0f, sf::Color(255, 255, 255, static_cast<std::uint8_t>(230.0f * alpha)));
        dibujarTexto(fuenteTitulos, textoBanner, 38, {tam.x / 2.0f, 166.0f + 2.0f * std::sin(t * 6.0f)}, color, 0);
    }
}

void Vista::dibujarMenu(bool hayPartidaGuardada, int record)
{
    ventana.setView(vistaHUD);
    oscurecerPantalla(90);
    std::vector<std::string> lineas = {"ENTER  jugar"};
    if (hayPartidaGuardada) lineas.push_back("C  continuar partida guardada");
    lineas.push_back("ESC  salir");
    lineas.push_back("RÉCORD  " + conCeros(record, 6));
    lineas.push_back("");
    lineas.push_back("WASD mover · mouse apuntar · clic/espacio disparar");
    lineas.push_back("SHIFT dash · clic derecho misil (nave 3) · P pausa");
    if (faltanRecursos) lineas.push_back("(faltan archivos: ver orbit_fall_registro.txt)");
    dibujarCartel("ORBIT FALL", lineas, false);
}

void Vista::dibujarPausa()
{
    ventana.setView(vistaHUD);
    oscurecerPantalla(140);
    dibujarCartel("PAUSA", {"P  seguir jugando", "ESC  salir (guarda la partida)"}, false);
}

void Vista::dibujarConfirmarSalida()
{
    ventana.setView(vistaHUD);
    oscurecerPantalla(170);
    dibujarCartel("¿SALIR?", {"ENTER o S  guardar y salir", "N o ESC  seguir jugando"}, true);
}

void Vista::dibujarGameOver(int puntos, int record, bool nuevoRecord)
{
    ventana.setView(vistaHUD);
    oscurecerPantalla(190);
    dibujarCartel("GAME OVER", {"Puntos: " + std::to_string(puntos),
                                nuevoRecord ? "¡NUEVO RÉCORD!" : "Récord: " + std::to_string(record),
                                "R o ENTER  jugar de nuevo", "ESC  menú"}, true);
}

void Vista::dibujarVictoria(int puntos, int record, bool nuevoRecord)
{
    ventana.setView(vistaHUD);
    oscurecerPantalla(160);
    dibujarCartel("¡VICTORIA!", {"Completaste los 3 sectores",
                                 "Puntos finales: " + std::to_string(puntos),
                                 nuevoRecord ? "¡NUEVO RÉCORD!" : "Récord: " + std::to_string(record),
                                 "R o ENTER  jugar de nuevo", "ESC  menú"}, false);
}

void Vista::mostrar()
{
    ventana.display();
}

void Vista::actualizarAnimaciones(float dt)
{
    animaciones.actualizar(dt);
    temblor = std::max(0.0f, temblor - 40.0f * dt);
    destelloRojo = std::max(0.0f, destelloRojo - 3.0f * dt);
}

// ---------------------------------------------------------------- eventos -> sonido + animación

void Vista::alDisparar(float x, float y)
{
    animaciones.agregarFogonazo({x, y});
    audio.reproducir(AudioManager::Sfx::Disparo);
}

void Vista::alExplotarEnemigo(float x, float y, bool grande)
{
    animaciones.agregarExplosion({x, y}, grande);
    audio.reproducir(AudioManager::Sfx::ExplosionEnemigo);
    temblor = std::max(temblor, grande ? 12.0f : 3.0f);   // sacudón: chico por cada baja, grande con el jefe
}

void Vista::alExplotarJugador(float x, float y)
{
    animaciones.agregarExplosion({x, y}, true);
    audio.reproducir(AudioManager::Sfx::ExplosionJugador);
    temblor = 16.0f;
}

void Vista::alRecibirGolpe()
{
    temblor = std::max(temblor, 7.0f);
    destelloRojo = 1.0f;
}

void Vista::alDash(float x, float y)
{
    animaciones.agregarEstela({x, y});
    audio.reproducir(AudioManager::Sfx::Click);
}

void Vista::alCambiarSector(int sector)
{
    int indice = rutas::FONDO_DE_SECTOR[std::clamp(sector, 1, 3) - 1];
    fondo.cambiarA(rutas::FONDOS[indice], true);   // con fundido a negro: tapa el salto de la cámara
    iniciarMusicaSector(sector);
    mostrarBanner("SECTOR " + std::to_string(sector));
}

void Vista::mostrarBanner(const std::string & texto)
{
    textoBanner = texto;
    relojBanner.restart();
}

void Vista::alPausar(bool pausado)
{
    audio.reproducir(AudioManager::Sfx::Pausa);
    audio.pausarMusica(pausado);
    if (pausado)
    {
        audio.setMotor(0.0f);
    }
}

void Vista::alGameOver()
{
    audio.setMotor(0.0f);
    audio.reproducirMusica(AudioManager::Pista::GameOver, false);   // suena una sola vez
}

void Vista::alVictoria()
{
    audio.setMotor(0.0f);
    audio.reproducir(AudioManager::Sfx::ExplosionJugador);   // "fuegos artificiales"
    audio.reproducirMusica(AudioManager::Pista::Menu, true);
    mostrarBanner("¡VICTORIA!");
}

void Vista::alDisparoEnemigo(float x, float y)
{
    (void)x;
    (void)y;
    audio.reproducir(AudioManager::Sfx::DisparoEnemigo);   // con límite de frecuencia (AudioManager)
}

void Vista::alRecogerPickup(float x, float y, int tipoPickup)
{
    animaciones.agregarFogonazo({x, y});
    audio.reproducir(AudioManager::Sfx::Pausa);   // un "bip" corto
    if (tipoPickup == 3)
    {
        mostrarBanner("ARMA MEJORADA");
    }
}

void Vista::alCombo(int multiplicador)
{
    (void)multiplicador;
    audio.reproducir(AudioManager::Sfx::Click);
    temblor = std::max(temblor, 4.0f);
}

void Vista::alClickMenu()
{
    audio.reproducir(AudioManager::Sfx::Click);
}

void Vista::setMotor(float intensidad)
{
    audio.setMotor(intensidad);
}

void Vista::iniciarMusicaSector(int sector)
{
    auto pista = static_cast<AudioManager::Pista>(std::clamp(sector, 1, 3) - 1);
    audio.reproducirMusica(pista, true);
}

void Vista::iniciarMusicaMenu()
{
    audio.reproducirMusica(AudioManager::Pista::Menu, true);
}

void Vista::probarSonido()
{
    audio.reproducir(AudioManager::Sfx::Disparo);
}
