#ifndef PLAYER_H
#define PLAYER_H

#include "Entidad.h"
#include "Constantes.h"

// MODELO: la nave del jugador. Controles arcade:
// - se mueve DIRECTO hacia donde apretás (arriba/abajo/izquierda/derecha de la pantalla),
//   con aceleración alta y amortiguación fuerte al soltar (responde rápido, casi no derrapa);
// - la nariz apunta a un ángulo objetivo (el mouse, o la dirección de movimiento);
// - Shift = nitro: un empujón largo (reglas::DURACION_NITRO) que multiplica la velocidad
//   máxima (reglas::FACTOR_NITRO); al terminar se recarga (reglas::RECARGA_NITRO).
class Player : public Entidad
{
    private:
        TipoNave nave = TipoNave::Nivel1;
        b2Vec2 direccion{0.0f, 0.0f};    // lo que pide el jugador este cuadro (-1..1 en x e y)
        double anguloObjetivo = 0.0;
        double tiempoNitro = 0.0;        // > 0 mientras dura el nitro
        double recargaNitro = 0.0;       // > 0 mientras se recarga (empieza cuando el nitro termina)
        b2Vec2 sentidoNitro{0.0f, -1.0f};   // hacia dónde empuja el nitro si soltás las flechas

    public:
        Player(b2World & mundo, double x, double y);

        TipoEntidad getTipoEntidad() const override;

        // Cuenta pura (sin Box2D): la velocidad del próximo cuadro. La usan actualizar() y los tests.
        static b2Vec2 siguienteVelocidad(b2Vec2 velocidad, b2Vec2 direccion, double dt, double velocidadMaxima,
                                         double aceleracion = reglas::ACELERACION);

        void setDireccion(double dx, double dy);
        void setAnguloObjetivo(double angulo);
        bool intentarNitro();            // true si arrancó (el Modelo cobra el combustible)
        void actualizar(double dt, bool conCombustible);   // velocidad + giro de la nariz
        void reaparecer(double x, double y);
        void detener();

        void evolucionar(TipoNave nueva);
        void empujar(double vx, double vy);   // retroceso al recibir un golpe (se suma a la velocidad)
        TipoNave getNave() const;
        // Lo que cambia con cada nave (ver reglas::VELOCIDAD_NAVE, ENFRIAMIENTO_NAVE, CASCO_NAVE, ARMA_NAVE):
        double getVelocidadMaxima() const;
        double getEnfriamientoDisparo() const;
        double getCascoMaximo() const;
        TipoBala getArmaBase() const;
        b2Vec2 getDireccion() const;
        bool estaMoviendose() const;     // si el jugador está apretando alguna dirección
        bool enNitro() const;
        bool nitroListo() const;         // ni activo ni recargando
        double getNitroRestante01() const;   // mientras está activo: 1 al arrancar, 0 al terminar
        double getNitroListo() const;        // 0 a 1 (1 = listo para usar); mientras está activo, 0
        double getVelocidadX() const;
        double getVelocidadY() const;

        double getPuntaX() const;        // punta del cañón, de donde salen las balas
        double getPuntaY() const;
};

#endif
