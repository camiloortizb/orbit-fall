#include "Entidad.h"

Entidad::Entidad(b2Body * cuerpo)
    : cuerpo(cuerpo)
{
    cuerpo->GetUserData().pointer = reinterpret_cast<uintptr_t>(this);
}

double Entidad::getX() const
{
    return cuerpo->GetPosition().x;
}

double Entidad::getY() const
{
    return cuerpo->GetPosition().y;
}

double Entidad::getAngulo() const
{
    return cuerpo->GetAngle();
}

double Entidad::getVelocidad() const
{
    return cuerpo->GetLinearVelocity().Length();
}

b2Body * Entidad::getCuerpo() const
{
    return cuerpo;
}

bool Entidad::estaDestruida() const
{
    return destruida;
}

void Entidad::marcarDestruida()
{
    destruida = true;
}

Entidad * Entidad::desdeCuerpo(b2Body * cuerpo)
{
    return reinterpret_cast<Entidad *>(cuerpo->GetUserData().pointer);
}
