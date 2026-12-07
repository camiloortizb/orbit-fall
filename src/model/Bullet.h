#ifndef BULLET_H
#define BULLET_H

#include "Entidad.h"

// MODELO: una bala, del jugador o de un enemigo. Vive un rato y desaparece.
class Bullet : public Entidad
{
    private:
        TipoBala tipo;
        bool delJugador;
        int tipoEnemigo;     // para las balas enemigas: qué enemigo la tiró (la Vista elige el dibujo)
        double tiempoRestante;
        int golpesRestantes;          // el orbe atraviesa varios enemigos; las demás se apagan al primer golpe
        bool tieneObjetivo = false;   // solo el misil: hacia dónde persigue este cuadro
        b2Vec2 objetivo{0.0f, 0.0f};

    public:
        // angulo en radianes (0 = hacia arriba). tipoEnemigo solo importa si delJugador es false.
        Bullet(b2World & mundo, double x, double y, double angulo,
               TipoBala tipo, bool delJugador, int tipoEnemigo = 0);

        double getVelocidadX() const;
        double getVelocidadY() const;

        TipoEntidad getTipoEntidad() const override;

        void actualizar(double dt);   // descuenta vida; al llegar a 0 se marca destruida. El misil dobla hacia su objetivo.
        void setObjetivo(double x, double y);   // el Modelo le pasa el enemigo más cercano (solo misiles)
        void sinObjetivo();
        bool esMisil() const;
        bool esPerforante() const;     // el orbe: no se destruye al primer golpe
        // Anota un golpe a un enemigo. Devuelve true si con esto la bala se apagó (y la marca destruida).
        bool registrarGolpe();

        // Lo que cambia con cada tipo (velocidad, radio y vida). Funciones puras: las usan los tests.
        static double velocidadDe(TipoBala tipo, bool delJugador);
        static double radioDe(TipoBala tipo, bool delJugador);
        static double vidaDe(TipoBala tipo, bool delJugador);

        TipoBala getTipo() const;
        bool esDelJugador() const;
        int getTipoEnemigo() const;
        int getDanio() const;
};

#endif
