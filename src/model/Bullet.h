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

        TipoBala getTipo() const;
        bool esDelJugador() const;
        int getTipoEnemigo() const;
        int getDanio() const;
};

#endif
