#ifndef ENTIDAD_H
#define ENTIDAD_H

#include <box2d/box2d.h>
#include "Tipos.h"

// MODELO: base común de Player, Enemy y Bullet. Envuelve un cuerpo de Box2D.
// El cuerpo es del b2World (lo crea y lo destruye el Modelo); la entidad solo lo usa.
// En el userData del cuerpo se guarda un puntero a la entidad, así en un choque
// sabemos quién chocó con quién.
class Entidad
{
    protected:
        b2Body * cuerpo;
        bool destruida = false;

    public:
        explicit Entidad(b2Body * cuerpo);
        virtual ~Entidad() = default;

        Entidad(const Entidad &) = delete;              // el puntero del userData
        Entidad & operator=(const Entidad &) = delete;  // tiene que quedar fijo

        virtual TipoEntidad getTipoEntidad() const = 0;

        double getX() const;          // metros
        double getY() const;          // metros
        double getAngulo() const;     // radianes
        double getVelocidad() const;  // módulo, m/s
        b2Body * getCuerpo() const;

        bool estaDestruida() const;
        void marcarDestruida();   // se borra al final del actualizar(), nunca en medio de Step()

        static Entidad * desdeCuerpo(b2Body * cuerpo);   // lee el userData
};

// Categorías para el filtro de choques de Box2D.
namespace categoria
{
    constexpr uint16 JUGADOR = 0x0001;
    constexpr uint16 ENEMIGO = 0x0002;
    constexpr uint16 BALA_JUGADOR = 0x0004;
    constexpr uint16 BALA_ENEMIGA = 0x0008;
}

#endif
