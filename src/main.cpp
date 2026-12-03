// Orbit Fall - main: solo crea las piezas y las conecta.
//
// Hay dos formas de compilar (son dos targets en orbit_fall.cbp):
//  - "Demo"   : SIN Box2D. Abre la ventana, carga un fondo de assets/backgrounds,
//               dibuja la nave de assets/naves y el HUD con datos de ejemplo, suena disparo.ogg
//               y se cierra con Escape. Sirve para probar SFML, rutas, fuentes y audio.
//  - "Juego"  : CON Box2D (define ORBIT_CON_BOX2D). Arma Modelo + Vista + Game (MVC completo).
//
// Las rutas son relativas ("assets/..."): hay que ejecutar desde la carpeta orbit_fall
// (en Code::Blocks el working dir de los targets ya está puesto en ".").

#include "Vista.h"
#include <SFML/System/Err.hpp>
#include <fstream>
#include <iostream>

#ifdef ORBIT_CON_BOX2D
#include "Modelo.h"
#include "Game.h"
#include "Constantes.h"
#else
#include <algorithm>
#include <chrono>
#include <cmath>
#endif

// En Windows el juego es una aplicación de ventana (sin consola): los avisos de std::cerr y de SFML
// ("no se pudo cargar tal archivo") se mandan a orbit_fall_registro.txt para no perderlos.
// Mientras viva este objeto, cerr y sf::err() escriben al archivo; al destruirse se restauran.
struct RegistroEnArchivo
{
    std::ofstream archivo;
    std::streambuf * cerrAnterior = nullptr;
    std::streambuf * sfErrAnterior = nullptr;

    explicit RegistroEnArchivo(const char * ruta) : archivo(ruta)
    {
        if (archivo)
        {
            cerrAnterior = std::cerr.rdbuf(archivo.rdbuf());
            sfErrAnterior = sf::err().rdbuf(archivo.rdbuf());
        }
    }
    ~RegistroEnArchivo()
    {
        if (cerrAnterior != nullptr) std::cerr.rdbuf(cerrAnterior);
        if (sfErrAnterior != nullptr) sf::err().rdbuf(sfErrAnterior);
    }
};

int main()
{
    const unsigned int ANCHO = 1280;
    const unsigned int ALTO = 720;
#ifdef _WIN32
    RegistroEnArchivo registro("orbit_fall_registro.txt");
#endif

    Vista vista(ANCHO, ALTO, "Orbit Fall");
    vista.cargarRecursos();   // si falta algo, lo anota en el registro, avisa en el menú y sigue

#ifdef ORBIT_CON_BOX2D
    // El mapa de cada sector es más grande que la pantalla; la cámara de la Vista sigue a la nave.
    Modelo modelo(reglas::ANCHO_MUNDO, reglas::LARGO_SECTOR);
    Game juego(modelo, vista);
    juego.ejecutar();
#else
    // DEMO sin Modelo: prueba SFML, rutas, audio, fuentes y los marcos del HUD sin Box2D.
    // La nave se mueve con WASD/flechas, Espacio suena el disparo y Escape cierra.
    // Para jugar de verdad: elegir el target "Juego-Debug" en Code::Blocks.
    vista.probarSonido();   // disparo.ogg al arrancar
    vista.setTamanoMundo(static_cast<float>(ANCHO), static_cast<float>(ALTO));

    float x = ANCHO / 2.0f;
    float y = ALTO * 0.7f;
    float vx = 0.0f;
    float vy = 0.0f;
    bool espacioAntes = false;
    auto anterior = std::chrono::steady_clock::now();
    while (vista.estaAbierta())
    {
        vista.procesarEventos();
        Entrada entrada = vista.leerEntrada();
        if (entrada.salir)
        {
            vista.cerrar();
            break;
        }

        auto ahora = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(ahora - anterior).count();
        anterior = ahora;
        if (dt > 0.05f)
        {
            dt = 0.05f;
        }

        const float VELOCIDAD = 420.0f;   // píxeles por segundo
        vx = ((entrada.derecha ? 1.0f : 0.0f) - (entrada.izquierda ? 1.0f : 0.0f)) * VELOCIDAD;
        vy = ((entrada.abajo ? 1.0f : 0.0f) - (entrada.arriba ? 1.0f : 0.0f)) * VELOCIDAD;
        x = std::min(std::max(x + vx * dt, 0.0f), static_cast<float>(ANCHO));
        y = std::min(std::max(y + vy * dt, 0.0f), static_cast<float>(ALTO));
        if (entrada.disparar && !espacioAntes)
        {
            vista.alDisparar(x, y - 36.0f);
        }
        espacioAntes = entrada.disparar;

        vista.actualizarAnimaciones(dt);
        vista.actualizarCamara(x, y, vx, vy, dt);
        vista.limpiar();
        vista.dibujarFondo();
        vista.empezarMundo();
        vista.dibujarNave(x, y, 0.0f, 0, std::abs(vx) + std::abs(vy), vx / VELOCIDAD, false);
        vista.dibujarEfectos();
        vista.dibujarHUD(DatosHUD());   // HUD de ejemplo (valores por defecto)
        vista.mostrar();
    }
#endif

    return 0;
}
