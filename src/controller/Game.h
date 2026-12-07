#ifndef GAME_H
#define GAME_H

#include <string>
#include "Entrada.h"
#include "Modelo.h"
#include "Vista.h"

// CONTROLADOR: lleva el ritmo del juego. Cada vuelta del bucle:
//  1. atiende los eventos de la ventana y lee la Entrada,
//  2. traduce la Entrada en órdenes al Modelo (según el estado: menú, jugando, game over),
//  3. avanza el Modelo con dt (std::chrono, tope 0.05 s),
//  4. traduce los eventos del Modelo en sonidos/animaciones de la Vista,
//  5. le pasa a la Vista solo números (píxeles, grados, ints, DatosHUD) para dibujar.
// Es el único que conoce a los dos; Modelo y Vista no se conocen entre sí.
class Game
{
    private:
        // Bienvenida -> Controles -> Menu -> Jugando -> GameOver / Victoria.
        enum class Estado { Bienvenida, Controles, Menu, Jugando, GameOver, Victoria };

        Modelo & modelo;
        Vista & vista;
        Estado estado = Estado::Bienvenida;
        bool controlesDesdeBienvenida = true;   // la pantalla de controles vuelve al menú en los dos casos

        // Para detectar "recién apretada" (si no, P pausaría y despausaría 60 veces por segundo).
        Entrada anterior;
        bool confirmandoSalida = false;
        bool estabaPausadoAntesDeSalir = false;
        int record = 0;             // mejor puntaje (archivo ARCHIVO_RECORD)
        bool nuevoRecord = false;   // la partida que terminó superó el récord

        void procesarBienvenida(const Entrada & entrada);
        void procesarControles(const Entrada & entrada);
        void procesarMenu(const Entrada & entrada);
        void procesarArmas(const Entrada & entrada);   // 1-4, Q y rueda del mouse
        void irA(Estado nuevo);
        void procesarJuego(const Entrada & entrada);
        void procesarFinDePartida(const Entrada & entrada);   // game over o victoria
        void terminarPartida(Estado fin);
        void volverAlMenu();
        void cargarRecord();
        void guardarRecord() const;
        void empezarPartida(bool continuar);
        void reenviarEventos();      // eventos del Modelo -> Vista
        void actualizarCamara(double dt);
        void dibujar();
        DatosHUD armarHUD() const;
        bool guardarPartida() const;
        bool cargarPartida();
        bool hayPartidaGuardada() const;
        bool recienApretada(bool ahora, bool antes) const;

        float aPixeles(double metros) const;

    public:
        // Escala Box2D <-> pantalla. Con 1280x720 px se ven ~42.7 x 24 m del mapa.
        static constexpr double PIXELES_POR_METRO = 30.0;
        static constexpr double DT_MAXIMO = 0.05;
        static constexpr const char * ARCHIVO_PARTIDA = "partida_guardada.txt";
        static constexpr const char * ARCHIVO_RECORD = "record.txt";

        Game(Modelo & modelo, Vista & vista);

        void ejecutar();   // bucle principal
};

#endif
