#ifndef ENEMY_H
#define ENEMY_H

#include "Entidad.h"
#include "IAEnemigo.h"

// MODELO: una nave enemiga. Tres niveles (básico, jefe, élite) con distinta
// vida, velocidad y puntos. Lo que decide hacer lo piensa su IAEnemigo;
// acá solo se aplica al cuerpo de Box2D (velocidad con aceleración limitada).
class Enemy : public Entidad
{
    private:
        TipoEnemigo tipo;
        int vida;
        double destello = 0.0;   // > 0 justo después de recibir un golpe (la Vista lo dibuja blanco)
        IAEnemigo ia;

    public:
        Enemy(b2World & mundo, double x, double y, TipoEnemigo tipo, unsigned int semilla);

        TipoEntidad getTipoEntidad() const override;

        // Piensa y aplica el movimiento. Devuelve el comando (el Modelo crea las balas e invocaciones).
        ComandoIA actualizar(const Percepcion & percepcion, double dt);

        // Resta vida; devuelve true si con esto quedó destruido.
        bool recibirDanio(int danio);
        void empujar(b2Vec2 cambioVelocidad);     // retroceso al recibir una bala
        void setFactorCadencia(double factor);   // dificultad: >1 dispara menos seguido
        double getDestello() const;              // 0 a 1 (1 = recién golpeado)

        TipoEnemigo getTipo() const;
        int getPuntos() const;   // los que gana el jugador al derribarlo
        int getVida() const;
        double getFraccionVida() const;
        double getRadio() const;
        EstadoIA getEstado() const;
};

#endif
