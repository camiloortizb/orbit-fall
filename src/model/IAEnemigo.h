#ifndef IAENEMIGO_H
#define IAENEMIGO_H

#include <box2d/box2d.h>
#include <utility>
#include <vector>
#include "Tipos.h"

// MODELO: el "cerebro" de un enemigo. Es matemática pura: recibe lo que el enemigo
// percibe (Percepcion) y devuelve qué quiere hacer (ComandoIA). No toca Box2D ni el mundo,
// así que se puede probar con Tau pasando datos inventados.
//
// Máquinas de estados por tipo:
//  - Básico : Acercarse (zigzag senoidal) -> Ametrallar (se mueve de costado manteniendo
//             distancia) -> vuelve a Acercarse si te alejás. Dispara con anticipación.
//  - Élite  : Orbitar alrededor del jugador -> Esquivar (paso al costado si una bala tuya
//             le va a pegar) -> Orbitar. Dispara en ráfagas de 3.
//  - Jefe   : fases por vida (1: >66 %, 2: 33-66 %, 3: <33 %). Flota delante tuyo y tira
//             abanicos; desde la fase 2 embiste (Preparar -> Embestir -> Recuperar) e invoca básicos.

enum class EstadoIA
{
    Acercarse,
    Ametrallar,
    Orbitar,
    Esquivar,
    Flotar,
    Preparar,
    Embestir,
    Recuperar
};

struct Percepcion
{
    b2Vec2 posicion{0.0f, 0.0f};
    b2Vec2 velocidad{0.0f, 0.0f};
    b2Vec2 jugadorPosicion{0.0f, 0.0f};
    b2Vec2 jugadorVelocidad{0.0f, 0.0f};
    double fraccionVida = 1.0;                                 // 0 a 1
    std::vector<b2Vec2> vecinos;                               // otros enemigos cercanos
    std::vector<std::pair<b2Vec2, b2Vec2>> balasJugador;       // posición y velocidad de balas cercanas
};

struct ComandoIA
{
    b2Vec2 velocidadDeseada{0.0f, 0.0f};
    double anguloMirada = 0.0;          // hacia dónde mira (para dibujarlo)
    std::vector<double> disparos;       // ángulos de las balas que dispara en este cuadro
    int invocar = 0;                    // cuántos básicos invoca (jefe)
    bool directo = false;               // true = la velocidad se aplica sin suavizar (embestida, esquive)
};

class IAEnemigo
{
    private:
        TipoEnemigo tipo;
        EstadoIA estado;
        double reloj = 0.0;
        double tiempoEnEstado = 0.0;
        double enfriamiento;
        double factorCadencia = 1.0;     // >1 = dispara menos seguido (dificultad por sector)
        double enfriamientoEmbestida = 4.0;
        double enfriamientoInvocar = 6.0;
        int rafagaRestante = 0;
        double relojRafaga = 0.0;
        int sentido;                     // +1 / -1: hacia qué lado ametralla u orbita
        double fase;                     // desfasaje del zigzag, para que no se muevan todos igual
        b2Vec2 direccionEsquive{0.0f, 0.0f};
        b2Vec2 objetivoEmbestida{0.0f, 0.0f};

        void cambiarEstado(EstadoIA nuevo);
        b2Vec2 separacion(const Percepcion & p) const;

        void pensarBasico(const Percepcion & p, double dt, ComandoIA & comando);
        void pensarElite(const Percepcion & p, double dt, ComandoIA & comando);
        void pensarJefe(const Percepcion & p, double dt, ComandoIA & comando);
        bool balaPorPegar(const Percepcion & p, b2Vec2 & esquive) const;

    public:
        // La semilla solo decide el lado y el desfasaje iniciales: misma semilla, mismo comportamiento.
        IAEnemigo(TipoEnemigo tipo, unsigned int semilla);

        ComandoIA pensar(const Percepcion & percepcion, double dt);

        void setFactorCadencia(double factor);
        EstadoIA getEstado() const;
        int getSentido() const;
        static int faseJefe(double fraccionVida);   // 1, 2 o 3
};

#endif
