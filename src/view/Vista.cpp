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

    const char * const NOMBRE_ARMA[4] = {"LÁSER", "DOBLE", "PLASMA", "MISIL"};
    // Las armas que se eligen con 1-4 (índice = TipoArma). Corto para los casilleros del HUD.
    const char * const NOMBRE_ARMA_ELEGIBLE[4] = {"CAÑÓN", "RAYO LÁSER", "ORBE", "MULTIBALA"};
    const char * const CORTO_ARMA_ELEGIBLE[4] = {"CAÑÓN", "RAYO", "ORBE", "MULTI"};
    const sf::Color NARANJA(255, 170, 60);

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
    ruedaPendiente = 0;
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
        else if (const auto * rueda = evento->getIf<sf::Event::MouseWheelScrolled>())
        {
            ruedaPendiente += rueda->delta > 0.0f ? 1 : (rueda->delta < 0.0f ? -1 : 0);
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
    entrada.nitro = apretada(Tecla::LShift) || apretada(Tecla::RShift);
    const Tecla numeros[4] = {Tecla::Num1, Tecla::Num2, Tecla::Num3, Tecla::Num4};
    const Tecla numericos[4] = {Tecla::Numpad1, Tecla::Numpad2, Tecla::Numpad3, Tecla::Numpad4};
    for (int i = 0; i < 4; i++)
    {
        if (apretada(numeros[i]) || apretada(numericos[i]))
        {
            entrada.armaElegida = i;
        }
    }
    entrada.siguienteArma = apretada(Tecla::Q);
    entrada.rueda = ruedaPendiente;
    entrada.controles = apretada(Tecla::T);
    entrada.misil = sf::Mouse::isButtonPressed(sf::Mouse::Button::Right) || apretada(Tecla::E);
    entrada.pausa = apretada(Tecla::P);
    entrada.salir = apretada(Tecla::Escape);
    entrada.confirmar = apretada(Tecla::Enter) || apretada(Tecla::S);
    entrada.cancelar = apretada(Tecla::N);
    entrada.reintentar = apretada(Tecla::R);
    entrada.continuar = apretada(Tecla::C);

    // El mouse apunta si se usó en los últimos segundos (si no, se juega solo con teclado).
    entrada.mouseActivo = clic || (mouseUsado && relojMouse.getElapsedTime().asSeconds() < 6.0f);
    // Píxel de la ventana -> coordenadas del MUNDO con la misma cámara con la que se dibuja.
    // mapPixelToCoords tiene en cuenta el tamaño real de la ventana (si se agranda o se pone en
    // pantalla completa, la vista se escala y la mira sigue cayendo justo debajo del mouse).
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
    // La cámara de verdad tiene que seguir al centro: con ella se dibuja el mundo y se convierte
    // el mouse a coordenadas del mundo (antes solo se movía la copia con temblor y la mira quedaba corrida).
    camara.setCenter(centroCamara);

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
    // Punto de fuga del hiperespacio: la nave, en coordenadas de pantalla.
    sf::Vector2f fuga = naveMundo - centroCamara + vistaHUD.getSize() / 2.0f;
    // El nitro reusa el efecto del hiperespacio, con poca intensidad.
    float intensidad = std::max(hiperespacio, 0.3f * nitroVisual);
    estrellas.dibujar(ventana, centroCamara + derivaEstrellas, velocidadCamara, intensidad, fuga, nitroVisual);
}

void Vista::empezarMundo()
{
    sf::View conTemblor = camara;
    sf::Vector2f centro = centroCamara;
    float sacudon = temblor + 3.0f * hiperespacio;   // durante el salto la nave vibra un poco
    if (sacudon > 0.1f)
    {
        float t = relojGeneral.getElapsedTime().asSeconds();
        centro += sf::Vector2f(std::sin(t * 90.0f) * sacudon, std::cos(t * 71.0f) * sacudon);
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
    if (delJugador && tipoBala == 4)
    {
        // Orbe: bola de energía con halo que late (procedural, sin imagen).
        float t = relojGeneral.getElapsedTime().asSeconds();
        float pulso = 1.0f + 0.12f * std::sin(t * 18.0f);
        const float capas[3] = {RADIO_ORBE * 1.6f, RADIO_ORBE, RADIO_ORBE * 0.45f};
        const sf::Color colores[3] = {sf::Color(255, 0, 229, 55), sf::Color(255, 80, 240, 150), sf::Color(255, 255, 255, 235)};
        for (int i = 0; i < 3; i++)
        {
            float radio = capas[i] * pulso;
            sf::CircleShape bola(radio);
            bola.setOrigin({radio, radio});
            bola.setPosition({x, y});
            bola.setFillColor(colores[i]);
            ventana.draw(bola, sf::BlendAdd);
        }
    }
    else if (delJugador && tipoBala == 5)
    {
        // Multibala: perdigón naranja (procedural): halo + núcleo claro, alargado en la dirección del tiro.
        const sf::Vector2f tamanos[2] = {{7.0f, 20.0f}, {3.0f, 13.0f}};
        const sf::Color colores[2] = {sf::Color(255, 140, 30, 150), sf::Color(255, 235, 180)};
        for (int i = 0; i < 2; i++)
        {
            sf::RectangleShape perdigon(tamanos[i]);
            perdigon.setOrigin(tamanos[i] / 2.0f);
            perdigon.setPosition({x, y});
            perdigon.setRotation(sf::degrees(anguloGrados));
            perdigon.setFillColor(colores[i]);
            ventana.draw(perdigon, sf::BlendAdd);
        }
    }
    else if (delJugador)
    {
        dibujarTextura(texBalasJugador[std::clamp(tipoBala, 0, 3)], {x, y}, ALTO_BALA, anguloGrados);
    }
    else
    {
        // Los PNG de balas enemigas apuntan hacia abajo.
        dibujarTextura(texBalasEnemigas[std::clamp(tipoEnemigo, 0, 2)], {x, y}, ALTO_BALA, anguloGrados + 180.0f);
    }
}

void Vista::dibujarNave(float x, float y, float anguloGrados, int tipoNave, float velocidad,
                        float inclinacion, bool invulnerable)
{
    animaciones.setEstadoNave(velocidad, inclinacion);
    naveMundo = {x, y};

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

void Vista::dibujarRayo(float x0, float y0, float x1, float y1)
{
    // Rayo láser: tres capas (halo, cuerpo y núcleo blanco) sumando luz, con un temblor de ancho.
    sf::Vector2f a(x0, y0), b(x1, y1);
    sf::Vector2f eje = b - a;
    float largo = std::sqrt(eje.x * eje.x + eje.y * eje.y);
    if (largo < 1.0f)
    {
        return;
    }
    eje /= largo;
    sf::Vector2f costado(-eje.y, eje.x);
    float t = relojGeneral.getElapsedTime().asSeconds();
    float temblorAncho = 1.0f + 0.25f * std::sin(t * 70.0f);
    const float anchos[3] = {16.0f, 7.0f, 2.5f};
    const sf::Color colores[3] = {sf::Color(0, 240, 255, 55), sf::Color(0, 240, 255, 170), sf::Color(255, 255, 255, 240)};
    for (int i = 0; i < 3; i++)
    {
        float medio = anchos[i] * 0.5f * temblorAncho;
        sf::Color punta = colores[i];
        punta.a = static_cast<std::uint8_t>(colores[i].a * 0.15f);   // se desvanece en la punta
        sf::VertexArray tira(sf::PrimitiveType::Triangles);
        tira.append({a + costado * medio, colores[i]});
        tira.append({a - costado * medio, colores[i]});
        tira.append({b - costado * medio, punta});
        tira.append({a + costado * medio, colores[i]});
        tira.append({b - costado * medio, punta});
        tira.append({b + costado * medio, punta});
        ventana.draw(tira, sf::BlendAdd);
    }
    sf::CircleShape boca(9.0f * temblorAncho);   // brillo en la punta del cañón
    boca.setOrigin({boca.getRadius(), boca.getRadius()});
    boca.setPosition(a);
    boca.setFillColor(sf::Color(160, 250, 255, 170));
    ventana.draw(boca, sf::BlendAdd);
}

void Vista::dibujarMira(float x, float y, float listo01, float /*desdeX*/, float /*desdeY*/, bool /*conGuia*/)
{
    // Retícula de mira: anillo, marcas cortas en cruz (con hueco al centro) y un punto.
    // No se dibuja línea desde la nave: el tiro ya va hacia donde está el círculo.
    bool listo = listo01 >= 1.0f;
    sf::Color color = listo ? MAGENTA : sf::Color(255, 0, 229, 150);
    const float radio = 15.0f;

    sf::CircleShape halo(radio + 4.0f);
    halo.setOrigin({radio + 4.0f, radio + 4.0f});
    halo.setPosition({x, y});
    halo.setFillColor(sf::Color::Transparent);
    halo.setOutlineThickness(4.0f);
    halo.setOutlineColor(sf::Color(color.r, color.g, color.b, 40));
    ventana.draw(halo, sf::BlendAdd);

    sf::CircleShape anillo(radio);
    anillo.setOrigin({radio, radio});
    anillo.setPosition({x, y});
    anillo.setFillColor(sf::Color::Transparent);
    anillo.setOutlineThickness(2.0f);
    anillo.setOutlineColor(color);
    ventana.draw(anillo, sf::BlendAdd);

    auto marcas = [&](float r0, float largo, float grosor)
    {
        sf::RectangleShape tick({largo, grosor});
        tick.setOrigin({0.0f, grosor / 2.0f});
        tick.setFillColor(color);
        for (int i = 0; i < 4; i++)
        {
            float angulo = 90.0f * i;
            float rad = angulo * PI / 180.0f;
            sf::Vector2f dir(std::cos(rad), std::sin(rad));
            tick.setPosition(sf::Vector2f(x, y) + dir * r0);
            tick.setRotation(sf::degrees(angulo));
            ventana.draw(tick, sf::BlendAdd);
        }
    };
    marcas(6.0f, 5.0f, 1.6f);          // adentro, no llegan al punto
    marcas(radio + 3.5f, 7.0f, 2.0f);  // afuera del anillo

    sf::CircleShape centro(1.7f);
    centro.setOrigin({1.7f, 1.7f});
    centro.setPosition({x, y});
    centro.setFillColor(listo ? sf::Color::White : sf::Color(255, 255, 255, 160));
    ventana.draw(centro);

    if (!listo)   // arco de recarga, por fuera de las marcas
    {
        const float rArco = radio + 13.0f;
        sf::VertexArray arco(sf::PrimitiveType::LineStrip);
        int pasos = std::max(2, static_cast<int>(40 * std::clamp(listo01, 0.0f, 1.0f)));
        for (int i = 0; i <= pasos; i++)
        {
            float a = -PI / 2.0f + 2.0f * PI * std::clamp(listo01, 0.0f, 1.0f) * i / pasos;
            arco.append({{x + std::cos(a) * rArco, y + std::sin(a) * rArco}, CIAN});
        }
        ventana.draw(arco, sf::BlendAdd);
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

    // --- Abajo a la derecha: armas (1-4), nave y nitro ---
    dibujarPanelArmas(d, tam);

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
    dibujarTexto(fuenteHUD, "QUEDAN " + std::to_string(d.navesRestantes) + " NAVES", 13,
                 {panelMapa.position.x + 75.0f, mapa.y + ALTO_MAPA + 26.0f},
                 d.navesRestantes == 0 ? sf::Color(60, 255, 120) : (d.salidaBloqueada ? MAGENTA : TEXTO_SUAVE), 0);

    // --- Llegaste arriba pero quedan naves: no se puede avanzar ---
    if (d.salidaBloqueada && !d.enSalto)
    {
        float latido = 0.75f + 0.25f * std::sin(t * 6.0f);
        std::string aviso = "Eliminá a todas las naves para avanzar (quedan " + std::to_string(d.navesRestantes) + ")";
        sf::FloatRect rect({tam.x / 2.0f - 285.0f, 18.0f}, {570.0f, 52.0f});   // arriba, entre puntos y minimapa
        dibujarPanel(bordesMagenta[14], rect, 16.0f, 16.0f, sf::Color(255, 255, 255, static_cast<std::uint8_t>(220.0f * latido)));
        dibujarTexto(fuenteHUD, aviso, 18, {tam.x / 2.0f, 33.0f}, MAGENTA, 0);
    }

    dibujarEfectosDePantalla(tam);

    // --- Cartel de sector (aparece y se desvanece) ---
    float tb = relojBanner.getElapsedTime().asSeconds();
    if (!textoBanner.empty() && tb < 2.2f)
    {
        float alpha = tb < 0.3f ? tb / 0.3f : (tb > 1.6f ? std::max(0.0f, 1.0f - (tb - 1.6f) / 0.6f) : 1.0f);
        sf::Color color(0, 240, 255, static_cast<std::uint8_t>(255.0f * alpha));
        unsigned int tamano = textoBanner.size() > 16 ? 30u : 38u;
        float ancho = 440.0f;
        if (hayFuentes)   // el marco se agranda si el texto es largo (por ejemplo "NUEVA ARMA: ...")
        {
            sf::Text medida(fuenteTitulos, utf8(textoBanner), tamano);
            ancho = std::max(ancho, medida.getLocalBounds().size.x + 90.0f);
        }
        float alto = subtituloBanner.empty() ? 84.0f : 116.0f;
        sf::FloatRect rect({tam.x / 2.0f - ancho / 2.0f, 150.0f}, {ancho, alto});
        dibujarPanel(bordesCian[14], rect, 16.0f, 18.0f, sf::Color(255, 255, 255, static_cast<std::uint8_t>(230.0f * alpha)));
        dibujarTexto(fuenteTitulos, textoBanner, tamano, {tam.x / 2.0f, 166.0f + 2.0f * std::sin(t * 6.0f)}, color, 0);
        if (!subtituloBanner.empty())
        {
            dibujarTexto(fuenteHUD, subtituloBanner, 20, {tam.x / 2.0f, 222.0f},
                         sf::Color(255, 0, 229, static_cast<std::uint8_t>(255.0f * alpha)), 0);
        }
    }
}

void Vista::dibujarPanelArmas(const DatosHUD & d, sf::Vector2f tam)
{
    sf::FloatRect panel({tam.x - 16.0f - 390.0f, tam.y - 16.0f - 176.0f}, {390.0f, 176.0f});
    dibujarPanel(bordesMagenta[12], panel, 16.0f, 18.0f, sf::Color(255, 255, 255, 230));
    float ax = panel.position.x;
    float ay = panel.position.y;
    float t = relojGeneral.getElapsedTime().asSeconds();
    int elegida = std::clamp(d.armaElegida, 0, 3);

    // Arma elegida (con el cañón se ve también qué dispara la nave: láser, doble o plasma).
    std::string nombre = elegida == 0 ? std::string("CAÑÓN - ") + NOMBRE_ARMA[std::clamp(d.arma, 0, 3)]
                                      : NOMBRE_ARMA_ELEGIBLE[elegida];
    dibujarTexto(fuenteHUD, "ARMA", 14, {ax + 22.0f, ay + 14.0f}, TEXTO_SUAVE);
    dibujarTexto(fuenteTitulos, nombre, 20, {ax + 22.0f, ay + 30.0f}, elegida == 3 ? NARANJA : MAGENTA);
    dibujarBarra(sf::FloatRect({ax + 22.0f, ay + 60.0f}, {230.0f, 4.0f}), d.armaLista01, MAGENTA);
    if (elegida == 0 && d.armaExtra01 > 0.0f)   // pickup de arma: cuánto le queda
    {
        dibujarBarra(sf::FloatRect({ax + 22.0f, ay + 67.0f}, {230.0f, 3.0f}), d.armaExtra01, CIAN, d.armaExtra01 < 0.25f);
    }

    // Nave y misil, a la derecha.
    dibujarTextura(texNaves[std::clamp(d.nave, 0, 2)], {ax + 330.0f, ay + 38.0f}, 44.0f, 0.0f);
    dibujarTexto(fuenteHUD, "NAVE " + std::to_string(d.nave + 1), 13, {ax + 330.0f, ay + 62.0f}, TEXTO_SUAVE, 0);
    if (d.tieneMisil)
    {
        dibujarTexto(fuenteHUD, d.misil01 >= 1.0f ? "MISIL LISTO" : "MISIL ...", 12,
                     {ax + 330.0f, ay + 78.0f}, d.misil01 >= 1.0f ? MAGENTA : TEXTO_SUAVE, 0);
    }

    // Casilleros 1-4: elegida (magenta), disponible (cian) o bloqueada (gris, con los puntos que faltan).
    for (int i = 0; i < 4; i++)
    {
        sf::FloatRect casilla({ax + 22.0f + i * 70.0f, ay + 80.0f}, {64.0f, 40.0f});
        bool desbloqueada = i < d.armasDesbloqueadas;
        bool esLaElegida = i == elegida;
        sf::RectangleShape caja(casilla.size);
        caja.setPosition(casilla.position);
        caja.setFillColor(esLaElegida ? sf::Color(255, 0, 229, 60) : sf::Color(0, 0, 0, 120));
        caja.setOutlineThickness(esLaElegida ? 2.0f : 1.0f);
        caja.setOutlineColor(esLaElegida ? MAGENTA : (desbloqueada ? sf::Color(0, 240, 255, 150) : sf::Color(110, 110, 120, 140)));
        ventana.draw(caja);
        sf::Color texto = esLaElegida ? sf::Color::White : (desbloqueada ? CIAN : sf::Color(120, 125, 135));
        float cx = casilla.position.x + casilla.size.x / 2.0f;
        dibujarTexto(fuenteTitulos, std::to_string(i + 1), 13, {cx, casilla.position.y + 3.0f}, texto, 0);
        dibujarTexto(fuenteHUD, desbloqueada ? CORTO_ARMA_ELEGIBLE[i] : std::to_string(d.puntosArma[i]) + " PTS", 11,
                     {cx, casilla.position.y + 21.0f}, texto, 0);
    }

    // Nitro: activo = barra magenta que se vacía; recargando = barra cian que se llena.
    std::string estado = d.nitroActivo ? "NITRO ACTIVO" : (d.nitro01 >= 1.0f ? "NITRO [SHIFT] LISTO" : "NITRO [SHIFT] recargando");
    sf::Color colorNitro = d.nitroActivo ? MAGENTA : (d.nitro01 >= 1.0f ? CIAN : TEXTO_SUAVE);
    dibujarTexto(fuenteHUD, estado, 14, {ax + 22.0f, ay + 128.0f}, colorNitro);
    float valor = d.nitroActivo ? d.nitroRestante01 : d.nitro01;
    if (d.nitroActivo)
    {
        valor *= 0.9f + 0.1f * std::sin(t * 30.0f);   // vibra mientras empuja
    }
    dibujarBarra(sf::FloatRect({ax + 22.0f, ay + 150.0f}, {346.0f, 9.0f}), valor, d.nitroActivo ? MAGENTA : CIAN);
}

void Vista::dibujarMenu(bool hayPartidaGuardada, int record)
{
    ventana.setView(vistaHUD);
    oscurecerPantalla(90);
    std::vector<std::string> lineas = {"ENTER  jugar"};
    if (hayPartidaGuardada) lineas.push_back("C  continuar partida guardada");
    lineas.push_back("T  ver los controles");
    lineas.push_back("ESC  salir");
    lineas.push_back("RÉCORD  " + conCeros(record, 6));
    lineas.push_back("");
    lineas.push_back("WASD mover · mouse apuntar · clic/espacio disparar");
    lineas.push_back("SHIFT nitro · 1-4 / Q / rueda armas · P pausa");
    if (faltanRecursos) lineas.push_back("(faltan archivos: ver orbit_fall_registro.txt)");
    dibujarCartel("ORBIT FALL", lineas, false);
}

void Vista::dibujarBienvenida()
{
    ventana.setView(vistaHUD);
    bienvenida.dibujar(ventana, hayFuentes ? &fuenteTitulos : nullptr, hayFuentes ? &fuenteHUD : nullptr,
                       relojPantalla.getElapsedTime().asSeconds());
    if (faltanRecursos)
    {
        dibujarTexto(fuenteHUD, "(faltan archivos: ver orbit_fall_registro.txt)", 14,
                     {vistaHUD.getSize().x / 2.0f, vistaHUD.getSize().y - 52.0f}, MAGENTA, 0);
    }
}

void Vista::dibujarRectRedondeado(sf::FloatRect rect, float radio, sf::Color relleno,
                                 sf::Color borde, float grosor, bool brillo)
{
    radio = std::min({radio, rect.size.x * 0.5f, rect.size.y * 0.5f});
    auto caja = [&](sf::FloatRect r, sf::Color color, sf::RenderStates estados = {})
    {
        float rad = std::min({radio, r.size.x * 0.5f, r.size.y * 0.5f});
        sf::RectangleShape h({r.size.x, std::max(0.0f, r.size.y - 2.0f * rad)});
        h.setPosition({r.position.x, r.position.y + rad});
        h.setFillColor(color);
        ventana.draw(h, estados);
        sf::RectangleShape v({std::max(0.0f, r.size.x - 2.0f * rad), r.size.y});
        v.setPosition({r.position.x + rad, r.position.y});
        v.setFillColor(color);
        ventana.draw(v, estados);
        const sf::Vector2f esquinas[4] = {
            {r.position.x + rad, r.position.y + rad},
            {r.position.x + r.size.x - rad, r.position.y + rad},
            {r.position.x + rad, r.position.y + r.size.y - rad},
            {r.position.x + r.size.x - rad, r.position.y + r.size.y - rad}
        };
        for (sf::Vector2f c : esquinas)
        {
            sf::CircleShape circ(rad, 24);
            circ.setOrigin({rad, rad});
            circ.setPosition(c);
            circ.setFillColor(color);
            ventana.draw(circ, estados);
        }
    };
    if (brillo)
    {
        sf::FloatRect aura(rect.position - sf::Vector2f(5.0f, 5.0f), rect.size + sf::Vector2f(10.0f, 10.0f));
        caja(aura, sf::Color(borde.r, borde.g, borde.b, 35), sf::BlendAdd);
    }
    if (grosor > 0.0f)
    {
        sf::FloatRect marco(rect.position - sf::Vector2f(grosor, grosor),
                            rect.size + sf::Vector2f(grosor * 2.0f, grosor * 2.0f));
        caja(marco, borde);
    }
    caja(rect, relleno);
}

void Vista::dibujarTecla(sf::Vector2f centro, sf::Vector2f tamano, const std::string & etiqueta,
                         sf::Color neon, bool resaltada, unsigned int tamanoTexto)
{
    sf::FloatRect rect(centro - tamano / 2.0f, tamano);
    // El relleno tiene que ser opaco: si no, se ve el marco de atrás y la tecla parece un bloque sólido.
    sf::Color relleno = resaltada ? sf::Color(static_cast<std::uint8_t>(neon.r / 7),
                                              static_cast<std::uint8_t>(neon.g / 7),
                                              static_cast<std::uint8_t>(neon.b / 7), 245)
                                  : sf::Color(6, 12, 22, 245);
    dibujarRectRedondeado(rect, 8.0f, relleno, neon, resaltada ? 2.5f : 1.8f, resaltada);
    if (!hayFuentes)
    {
        return;
    }
    sf::Text t(fuenteTitulos, utf8(etiqueta), tamanoTexto);
    t.setFillColor(resaltada ? sf::Color::White : neon);
    sf::FloatRect caja = t.getLocalBounds();
    t.setOrigin({caja.position.x + caja.size.x / 2.0f, caja.position.y + caja.size.y / 2.0f});
    t.setPosition({std::round(centro.x), std::round(centro.y)});
    ventana.draw(t);
}

void Vista::dibujarFlechaCorta(sf::Vector2f punta, sf::Vector2f direccion, sf::Color color)
{
    float largo = std::sqrt(direccion.x * direccion.x + direccion.y * direccion.y);
    if (largo < 0.001f)
    {
        return;
    }
    direccion /= largo;
    const float largoFlecha = 14.0f;
    const float mitad = 7.0f;
    sf::Vector2f base = punta - direccion * largoFlecha;
    sf::Vector2f perp(-direccion.y, direccion.x);
    sf::ConvexShape tri(3);
    tri.setPoint(0, punta);
    tri.setPoint(1, base + perp * mitad);
    tri.setPoint(2, base - perp * mitad);
    tri.setFillColor(color);
    ventana.draw(tri, sf::BlendAdd);
}

void Vista::dibujarMouseInstructivo(sf::Vector2f centro)
{
    // Mouse visto de arriba: dos botones, rueda al medio y el cuerpo abajo.
    const float ancho = 100.0f;
    const float alto = 160.0f;
    sf::FloatRect cuerpo(centro - sf::Vector2f(ancho / 2.0f, alto / 2.0f), {ancho, alto});
    dibujarRectRedondeado(cuerpo, 32.0f, sf::Color(8, 14, 24, 245), CIAN, 2.0f, true);

    const float altoBoton = 54.0f;
    const float canal = 18.0f;   // espacio del medio para la rueda
    const float margen = 8.0f;
    float anchoBoton = (ancho - 2.0f * margen - canal) / 2.0f;
    sf::FloatRect izq(cuerpo.position + sf::Vector2f(margen, margen), {anchoBoton, altoBoton});
    sf::FloatRect der({centro.x + canal / 2.0f, cuerpo.position.y + margen}, {anchoBoton, altoBoton});
    dibujarRectRedondeado(izq, 10.0f, sf::Color(36, 0, 32, 245), MAGENTA, 2.0f, false);
    dibujarRectRedondeado(der, 10.0f, sf::Color(6, 12, 22, 245), sf::Color(0, 240, 255, 130), 1.5f, false);

    sf::Vector2f rueda(centro.x, cuerpo.position.y + margen + altoBoton * 0.5f);
    dibujarRectRedondeado(sf::FloatRect(rueda - sf::Vector2f(7.0f, 18.0f), {14.0f, 36.0f}),
                          6.0f, sf::Color(4, 24, 28, 245), CIAN, 2.0f, false);
    dibujarFlechaCorta(rueda + sf::Vector2f(0.0f, -22.0f), {0.0f, -1.0f}, CIAN);
    dibujarFlechaCorta(rueda + sf::Vector2f(0.0f, 22.0f), {0.0f, 1.0f}, CIAN);

    auto linea = [&](sf::Vector2f desde, float yTexto, sf::Color color)
    {
        sf::VertexArray l(sf::PrimitiveType::Lines);
        l.append({desde, color});
        l.append({{cuerpo.position.x + ancho + 16.0f, yTexto + 10.0f}, color});
        ventana.draw(l, sf::BlendAdd);
    };
    float tx = cuerpo.position.x + ancho + 22.0f;
    linea({rueda.x + 8.0f, rueda.y - 12.0f}, cuerpo.position.y - 28.0f, CIAN);
    dibujarTexto(fuenteHUD, "Rueda: cambiar de arma", 16, {tx, cuerpo.position.y - 28.0f}, CIAN);

    linea({izq.position.x + izq.size.x, izq.position.y + 32.0f}, izq.position.y + 22.0f, MAGENTA);
    dibujarTexto(fuenteHUD, "Clic izquierdo: disparar", 16, {tx, izq.position.y + 22.0f}, MAGENTA);
    dibujarTexto(fuenteHUD, "(mantenelo para ráfaga)", 14, {tx, izq.position.y + 42.0f}, TEXTO_SUAVE);

    dibujarTexto(fuenteHUD, "Mové el mouse para apuntar", 16,
                 {centro.x, cuerpo.position.y + alto + 14.0f}, TEXTO_SUAVE, 0);
    dibujarMira(centro.x, cuerpo.position.y + alto + 52.0f, 1.0f);
}

void Vista::dibujarControles(bool desdeBienvenida)
{
    ventana.setView(vistaHUD);
    oscurecerPantalla(150);
    sf::Vector2f tam = vistaHUD.getSize();
    sf::FloatRect marco({(tam.x - 1180.0f) / 2.0f, 24.0f}, {1180.0f, 672.0f});
    dibujarPanel(bordesCian[12], marco, 16.0f, 22.0f);
    dibujarTexto(fuenteTitulos, "CONTROLES", 36, {tam.x / 2.0f, marco.position.y + 16.0f}, CIAN, 0);

    const float paso = 62.0f;
    const sf::Vector2f tecla(52.0f, 52.0f);
    // El bloque WASD queda a la izquierda; Q y E lo rodean como en el teclado de verdad.
    const sf::Vector2f o(340.0f, 275.0f);   // centro de la tecla W
    const sf::Vector2f Q = o + sf::Vector2f(-paso, 0.0f);
    const sf::Vector2f W = o;
    const sf::Vector2f E = o + sf::Vector2f(paso, 0.0f);
    const sf::Vector2f A = o + sf::Vector2f(-paso, paso);
    const sf::Vector2f S = o + sf::Vector2f(0.0f, paso);
    const sf::Vector2f D = o + sf::Vector2f(paso, paso);

    dibujarTexto(fuenteHUD, "ARMAS  (se desbloquean juntando puntos)", 15,
                 {o.x, o.y - 182.0f}, TEXTO_SUAVE, 0);
    const char * const NOMBRE[4] = {"cañón", "rayo", "orbe", "multi"};
    for (int i = 0; i < 4; i++)
    {
        sf::Vector2f c = o + sf::Vector2f((i - 1) * paso, -140.0f);
        dibujarTecla(c, tecla, std::to_string(i + 1), CIAN, true, 20);
        dibujarTexto(fuenteHUD, NOMBRE[i], 14, {c.x, c.y + 30.0f}, TEXTO_SUAVE, 0);
    }

    dibujarTecla(Q, tecla, "Q", CIAN, false, 20);
    dibujarTecla(W, tecla, "W", MAGENTA, true, 22);
    dibujarTecla(E, tecla, "E", CIAN, false, 20);
    dibujarTecla(A, tecla, "A", MAGENTA, true, 22);
    dibujarTecla(S, tecla, "S", MAGENTA, true, 22);
    dibujarTecla(D, tecla, "D", MAGENTA, true, 22);

    dibujarFlechaCorta(W + sf::Vector2f(0.0f, -38.0f), {0.0f, -1.0f}, MAGENTA);
    dibujarTexto(fuenteHUD, "adelante", 14, {W.x, W.y - 62.0f}, MAGENTA, 0);
    dibujarFlechaCorta(S + sf::Vector2f(0.0f, 38.0f), {0.0f, 1.0f}, MAGENTA);
    dibujarTexto(fuenteHUD, "atrás", 14, {S.x, S.y + 44.0f}, MAGENTA, 0);
    dibujarFlechaCorta(A + sf::Vector2f(-38.0f, 0.0f), {-1.0f, 0.0f}, MAGENTA);
    dibujarTexto(fuenteHUD, "izquierda", 14, {A.x - 52.0f, A.y - 10.0f}, MAGENTA, 1);
    dibujarFlechaCorta(D + sf::Vector2f(38.0f, 0.0f), {1.0f, 0.0f}, MAGENTA);
    dibujarTexto(fuenteHUD, "derecha", 14, {D.x + 52.0f, D.y - 10.0f}, MAGENTA);

    dibujarTexto(fuenteHUD, "cambiar", 14, {Q.x - 52.0f, Q.y - 14.0f}, TEXTO_SUAVE, 1);
    dibujarTexto(fuenteHUD, "de arma", 14, {Q.x - 52.0f, Q.y + 4.0f}, TEXTO_SUAVE, 1);
    dibujarTexto(fuenteHUD, "misil", 14, {E.x + 52.0f, E.y - 14.0f}, TEXTO_SUAVE);
    dibujarTexto(fuenteHUD, "(Nave 3)", 14, {E.x + 52.0f, E.y + 4.0f}, TEXTO_SUAVE);

    sf::Vector2f shiftC = o + sf::Vector2f(0.0f, 2.0f * paso + 40.0f);
    dibujarTecla(shiftC, {tecla.x + 2.0f * paso, tecla.y}, "SHIFT", MAGENTA, true, 18);
    dibujarTexto(fuenteHUD, "nitro", 16, {shiftC.x + 132.0f, shiftC.y - 10.0f}, MAGENTA);

    sf::Vector2f pC = shiftC + sf::Vector2f(-paso, paso + 8.0f);
    sf::Vector2f escC = shiftC + sf::Vector2f(paso, paso + 8.0f);
    dibujarTecla(pC, tecla, "P", CIAN, false, 20);
    dibujarTexto(fuenteHUD, "pausa", 14, {pC.x + 36.0f, pC.y - 8.0f}, TEXTO_SUAVE);
    dibujarTecla(escC, {64.0f, tecla.y}, "ESC", CIAN, false, 16);
    dibujarTexto(fuenteHUD, "salir (guarda la partida)", 14, {escC.x + 42.0f, escC.y - 8.0f}, TEXTO_SUAVE);

    dibujarMouseInstructivo({900.0f, 285.0f});

    dibujarTexto(fuenteHUD, "También podés moverte con las flechas y disparar con Espacio.", 16,
                 {tam.x / 2.0f, marco.position.y + marco.size.y - 86.0f}, TEXTO_SUAVE, 0);
    dibujarTexto(fuenteHUD, "Para saltar al sector siguiente tenés que derribar TODAS las naves.", 16,
                 {tam.x / 2.0f, marco.position.y + marco.size.y - 62.0f}, CIAN, 0);

    float t = relojGeneral.getElapsedTime().asSeconds();
    sf::Color latido(0, 240, 255, static_cast<std::uint8_t>(150.0f + 105.0f * std::abs(std::sin(t * 2.4f))));
    dibujarTexto(fuenteTitulos,
                 desdeBienvenida ? "ENTER para seguir  -  ESC para saltear" : "ENTER o ESC para volver al menú",
                 20, {tam.x / 2.0f, marco.position.y + marco.size.y - 36.0f}, latido, 0);
}

void Vista::dibujarEfectosDePantalla(sf::Vector2f tam)
{
    // Hiperespacio: un tinte azul que crece y, al final, el flash blanco (ahí cambia el sector).
    if (hiperespacio > 0.0f)
    {
        sf::RectangleShape tinte(tam);
        tinte.setFillColor(sf::Color(20, 60, 140, static_cast<std::uint8_t>(70.0f * hiperespacio)));
        ventana.draw(tinte, sf::BlendAdd);
        float flash = std::clamp((hiperespacio - 0.82f) / 0.18f, 0.0f, 1.0f);
        if (flash > 0.0f)
        {
            sf::RectangleShape blanco(tam);
            blanco.setFillColor(sf::Color(235, 245, 255, static_cast<std::uint8_t>(255.0f * flash)));
            ventana.draw(blanco);
        }
    }
    if (destelloBlanco > 0.0f)   // llegada al sector nuevo: el flash se apaga de a poco
    {
        sf::RectangleShape blanco(tam);
        blanco.setFillColor(sf::Color(235, 245, 255, static_cast<std::uint8_t>(255.0f * destelloBlanco)));
        ventana.draw(blanco);
    }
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
    destelloBlanco = std::max(0.0f, destelloBlanco - 1.8f * dt);
    // El estirón del nitro entra rápido y se va más despacio.
    float rapidez = nitroObjetivo > nitroVisual ? 8.0f : 2.5f;
    nitroVisual += (nitroObjetivo - nitroVisual) * std::min(1.0f, rapidez * dt);
    if (modoTitulo)
    {
        derivaEstrellas += sf::Vector2f(8.0f, -70.0f) * dt;   // viaje lento en las pantallas de título
    }
}

void Vista::setEfectosVelocidad(float hiperespacio01, bool nitroActivo)
{
    hiperespacio = std::clamp(hiperespacio01, 0.0f, 1.0f);
    nitroObjetivo = nitroActivo ? 1.0f : 0.0f;
}

void Vista::setModoTitulo(bool activo)
{
    modoTitulo = activo;
}

void Vista::reiniciarAnimacionPantalla()
{
    relojPantalla.restart();
}

// ---------------------------------------------------------------- eventos -> sonido + animación

void Vista::alDisparar(float x, float y, int tipoBala)
{
    if (tipoBala == 6)   // rayo láser: pulsa seguido, así que suena como mucho cada 0,2 s
    {
        if (relojRayo.getElapsedTime().asSeconds() > 0.2f)
        {
            relojRayo.restart();
            audio.reproducir(AudioManager::Sfx::Disparo);
        }
        return;
    }
    animaciones.agregarFogonazo({x, y});
    audio.reproducir(AudioManager::Sfx::Disparo);
    if (tipoBala == 4 || tipoBala == 5)
    {
        temblor = std::max(temblor, 2.5f);   // el orbe y la multibala "patean" un poco
    }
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

void Vista::alNitro(float x, float y)
{
    animaciones.agregarEstela({x, y});
    audio.reproducir(AudioManager::Sfx::Click);
    temblor = std::max(temblor, 5.0f);
}

void Vista::alSaltoHiperespacio(int sectorDestino)
{
    (void)sectorDestino;
    audio.reproducir(AudioManager::Sfx::Pausa);
    mostrarBanner("SALTO AL HIPERESPACIO");
}

void Vista::alDesbloquearArma(int tipoArma)
{
    int i = std::clamp(tipoArma, 0, 3);
    mostrarBanner(std::string("NUEVA ARMA: ") + NOMBRE_ARMA_ELEGIBLE[i],
                  "Apretá " + std::to_string(i + 1) + " (o Q / rueda) para usarla");
    audio.reproducir(AudioManager::Sfx::Click);
    temblor = std::max(temblor, 4.0f);
}

void Vista::alCambiarArma(int tipoArma)
{
    (void)tipoArma;
    audio.reproducir(AudioManager::Sfx::Click);
}

void Vista::alSectorBloqueado(int navesRestantes)
{
    (void)navesRestantes;   // el aviso con el número lo dibuja el HUD
    audio.reproducir(AudioManager::Sfx::Pausa);
}

void Vista::alCambiarSector(int sector)
{
    int indice = rutas::FONDO_DE_SECTOR[std::clamp(sector, 1, 3) - 1];
    // Llega del hiperespacio: el flash blanco tapa el cambio de fondo y el salto de la cámara.
    fondo.cambiarA(rutas::FONDOS[indice], false);
    destelloBlanco = 1.0f;
    iniciarMusicaSector(sector);
    mostrarBanner("SECTOR " + std::to_string(sector));
}

void Vista::mostrarBanner(const std::string & texto, const std::string & subtitulo)
{
    textoBanner = texto;
    subtituloBanner = subtitulo;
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
