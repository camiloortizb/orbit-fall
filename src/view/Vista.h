#ifndef VISTA_H
#define VISTA_H

#include <SFML/Graphics.hpp>
#include <array>
#include <optional>
#include <string>
#include <vector>
#include "Entrada.h"
#include "Background.h"
#include "Estrellas.h"
#include "AudioManager.h"
#include "Animaciones.h"
#include "PantallaBienvenida.h"

// Un punto del minimapa: posición dentro del mapa del sector (0 a 1) y qué es.
struct PuntoRadar
{
    float x01 = 0.0f;
    float y01 = 0.0f;
    int tipo = 0;   // 0 básico, 1 jefe, 2 élite (como TipoEnemigo)
};

// Todo lo que muestra el HUD, en números. Lo arma el Controlador a partir del Modelo.
struct DatosHUD
{
    int puntos = 0;
    int sector = 1;
    int sectorMaximo = 3;
    int vidas = 3;
    int nave = 0;            // 0..2
    int arma = 0;            // 0 laser, 1 doble, 2 plasma, 3 misil
    int bajasSector = 0;
    int bajasNecesarias = 25;
    float casco01 = 1.0f;
    float escudo01 = 1.0f;
    float combustible01 = 1.0f;
    float progreso01 = 0.0f;
    float nitro01 = 1.0f;    // recarga del nitro: 1 = listo
    float nitroRestante01 = 0.0f;   // mientras está activo: cuánto le queda
    bool nitroActivo = false;
    float jugadorX01 = 0.5f;
    float jugadorY01 = 1.0f;
    float vistaAncho01 = 0.5f;   // tamaño de la pantalla respecto del mapa (rectángulo en el minimapa)
    float vistaAlto01 = 0.1f;
    std::vector<PuntoRadar> radar;
    // Ronda 2
    int record = 0;
    int combo = 0;
    int multiplicador = 1;
    float combo01 = 0.0f;        // cuánto le queda al combo
    float armaExtra01 = 0.0f;    // pickup de arma (0 = no hay)
    bool tieneMisil = false;
    float misil01 = 1.0f;        // 1 = misil listo
    // Ronda 3
    int armaElegida = 0;         // 0 cañón, 1 rayo láser, 2 orbe, 3 multibala (como TipoArma)
    int armasDesbloqueadas = 1;
    int puntosArma[4] = {0, 0, 0, 0};   // puntos para desbloquear cada una (los pasa el Controlador)
    float armaLista01 = 1.0f;    // cadencia del arma elegida (1 = puede disparar)
    int navesRestantes = 0;      // del sector: vivas + por aparecer
    int navesSector = 0;
    bool salidaBloqueada = false;   // llegó arriba pero quedan naves
    bool enSalto = false;
};

// VISTA: la única parte que conoce SFML. No conoce al Modelo: recibe números
// (posiciones en píxeles del MUNDO, ángulos en grados, tipos como int) y dibuja/suena.
// Tiene dos "cámaras" (sf::View):
//  - camara: sigue a la nave por el mapa (suave, con un poco de anticipación) y no sale del mapa;
//  - vistaHUD: fija, para el HUD y los menús.
class Vista
{
    private:
        sf::RenderWindow ventana;
        sf::View camara;
        sf::View vistaHUD;
        sf::Vector2f centroCamara;
        sf::Vector2f velocidadCamara;
        sf::Vector2f tamMundo;
        float temblor = 0.0f;        // sacudón de cámara al recibir un golpe
        float hiperespacio = 0.0f;   // 0 a 1 durante el salto entre sectores (lo pasa el Controlador)
        float nitroObjetivo = 0.0f;  // 1 mientras el nitro está activo
        float nitroVisual = 0.0f;    // nitroObjetivo suavizado (las estrellas se estiran y vuelven de a poco)
        float destelloBlanco = 0.0f; // flash al llegar al sector nuevo
        sf::Vector2f naveMundo;      // última posición de la nave (punto de fuga del hiperespacio)
        bool modoTitulo = false;     // bienvenida / controles / menú: las estrellas derivan solas
        sf::Vector2f derivaEstrellas;
        int ruedaPendiente = 0;      // rueda del mouse acumulada en este cuadro
        float destelloRojo = 0.0f;   // pantalla roja al recibir un golpe
        bool focoPerdido = false;    // hubo un FocusLost en este cuadro
        bool faltanRecursos = false; // algo no cargó: se avisa en el menú (sin consola no se ve el cerr)

        // Las texturas viven acá todo el juego: los sprites solo las apuntan.
        std::array<sf::Texture, 3> texNaves;
        std::array<sf::Texture, 3> texEnemigos;
        std::array<sf::Texture, 4> texBalasJugador;
        std::array<sf::Texture, 3> texBalasEnemigas;
        sf::Texture texVida;
        sf::Texture texCasco;
        sf::Texture texEscudo;
        sf::Texture texCombustible;
        std::array<sf::Texture, 15> bordesCian;      // índice = número de ui_border (1..14)
        std::array<sf::Texture, 15> bordesMagenta;

        sf::Font fuenteTitulos;   // Orbitron
        sf::Font fuenteHUD;       // Share Tech Mono
        bool hayFuentes = false;

        Background fondo;
        Estrellas estrellas;
        AudioManager audio;
        Animaciones animaciones;

        // Mouse: si se movió hace poco, el Controlador apunta con él.
        sf::Clock relojMouse;
        bool mouseUsado = false;

        std::string textoBanner;
        std::string subtituloBanner;
        sf::Clock relojBanner;
        sf::Clock relojRayo;      // el sonido del rayo láser no se repite en cada pulso
        sf::Clock relojPantalla;  // para la animación de la bienvenida
        PantallaBienvenida bienvenida;
        sf::Clock relojGeneral;   // para titileos

        void dibujarTextura(const sf::Texture & textura, sf::Vector2f posicion, float alto,
                            float anguloGrados, sf::Vector2f escalaExtra = {1.0f, 1.0f},
                            sf::Color color = sf::Color::White);
        // 9-slice: las esquinas (margen) no se estiran; los bordes se estiran en un solo eje y el centro en los dos.
        void dibujarPanel(const sf::Texture & textura, sf::FloatRect rect, float margenTextura,
                          float margenPantalla, sf::Color tinte = sf::Color::White);
        void dibujarTexto(const sf::Font & fuente, const std::string & texto, unsigned int tamano,
                          sf::Vector2f posicion, sf::Color color, int alineacion = -1);   // -1 izq, 0 centro, 1 der
        void dibujarBarra(sf::FloatRect rect, float valor01, sf::Color color, bool titilar = false);
        void dibujarCartel(const std::string & titulo, const std::vector<std::string> & lineas, bool magenta);
        void oscurecerPantalla(std::uint8_t alpha);

        void dibujarPanelArmas(const DatosHUD & datos, sf::Vector2f tam);
        void dibujarEfectosDePantalla(sf::Vector2f tam);   // tinte del hiperespacio y flash blanco

        // Instructivo de controles (teclas dibujadas, no solo el nombre).
        void dibujarRectRedondeado(sf::FloatRect rect, float radio, sf::Color relleno,
                                   sf::Color borde, float grosor = 2.0f, bool brillo = false);
        void dibujarTecla(sf::Vector2f centro, sf::Vector2f tamano, const std::string & etiqueta,
                          sf::Color neon, bool resaltada, unsigned int tamanoTexto = 16);
        void dibujarFlechaCorta(sf::Vector2f punta, sf::Vector2f direccion, sf::Color color);
        void dibujarMouseInstructivo(sf::Vector2f centro);

    public:
        static constexpr float ALTO_NAVE = 72.0f;
        static constexpr float RADIO_ORBE = 21.0f;   // px (0.7 m del Modelo x 30 px/m)
        static constexpr float ALTO_ENEMIGO[3] = {60.0f, 130.0f, 90.0f};
        static constexpr float ALTO_BALA = 24.0f;

        Vista(unsigned int ancho, unsigned int alto, const std::string & titulo);

        bool cargarRecursos();   // texturas, fuentes, primer fondo y SFX; false si faltó algo (avisa por consola)

        // --- Ventana, teclado y mouse ---
        bool estaAbierta() const;
        void procesarEventos();
        Entrada leerEntrada() const;
        void cerrar();
        void mostrarCursor(bool visible);

        // --- Cámara (coordenadas del mundo en píxeles) ---
        void setTamanoMundo(float ancho, float alto);
        void actualizarCamara(float objetivoX, float objetivoY, float velocidadX, float velocidadY, float dt);
        void centrarCamara(float x, float y);   // sin suavizado (al empezar un sector)

        // --- Dibujo (en este orden, cada cuadro) ---
        void limpiar();
        void dibujarFondo();                 // fondo NASA + estrellas, en pantalla
        void empezarMundo();                 // a partir de acá se dibuja con la cámara
        void dibujarEnemigo(float x, float y, float anguloGrados, int tipoEnemigo, float vida01, bool alerta,
                            float destello01 = 0.0f);   // destello01: 1 = recién golpeado (se ve blanco)
        void dibujarPickup(float x, float y, int tipoPickup, float vida01);   // 0 casco, 1 combustible, 2 escudo, 3 arma
        void dibujarBala(float x, float y, float anguloGrados, int tipoBala, bool delJugador, int tipoEnemigo);
        void dibujarNave(float x, float y, float anguloGrados, int tipoNave, float velocidad,
                         float inclinacion, bool invulnerable);
        void dibujarEfectos();
        void dibujarRayo(float x0, float y0, float x1, float y1);   // rayo láser, en el mundo
        // Mira tipo retícula (anillo + marcas cortas + punto). listo01 = cadencia (el arco se completa
        // cuando puede disparar). desdeX/desdeY/conGuia se ignoran: ya no hay línea desde la nave.
        void dibujarMira(float x, float y, float listo01 = 1.0f, float desdeX = 0.0f, float desdeY = 0.0f,
                         bool conGuia = false);
        void dibujarBienvenida();                  // pantalla de bienvenida (PantallaBienvenida)
        void dibujarControles(bool desdeBienvenida);   // instructivo de controles
        void dibujarHUD(const DatosHUD & datos);   // pasa a la vista fija
        void dibujarMenu(bool hayPartidaGuardada, int record = 0);
        void dibujarPausa();
        void dibujarConfirmarSalida();
        void dibujarGameOver(int puntos, int record = 0, bool nuevoRecord = false);
        void dibujarVictoria(int puntos, int record, bool nuevoRecord);
        void mostrar();

        void actualizarAnimaciones(float dt);
        // Efectos de velocidad: hiperespacio01 (salto entre sectores) y nitro activo.
        void setEfectosVelocidad(float hiperespacio01, bool nitroActivo);
        void setModoTitulo(bool activo);           // las estrellas derivan solas (pantallas de título)
        void reiniciarAnimacionPantalla();         // la bienvenida arranca desde el principio

        // --- Reacciones a los eventos del Modelo (las llama el Controlador) ---
        void alDisparar(float x, float y, int tipoBala = 0);
        void alExplotarEnemigo(float x, float y, bool grande);
        void alExplotarJugador(float x, float y);
        void alRecibirGolpe();
        void alNitro(float x, float y);
        void alSaltoHiperespacio(int sectorDestino);
        void alDesbloquearArma(int tipoArma);
        void alCambiarArma(int tipoArma);
        void alSectorBloqueado(int navesRestantes);
        void alCambiarSector(int sector);
        void alPausar(bool pausado);
        void alGameOver();
        void alVictoria();
        void alDisparoEnemigo(float x, float y);
        void alRecogerPickup(float x, float y, int tipoPickup);
        void alCombo(int multiplicador);
        void alClickMenu();
        void mostrarBanner(const std::string & texto, const std::string & subtitulo = "");
        void setMotor(float intensidad);   // 0 a 1

        void iniciarMusicaSector(int sector);
        void iniciarMusicaMenu();
        void probarSonido();   // reproduce disparo.ogg (lo usa el main de prueba)
};

#endif
