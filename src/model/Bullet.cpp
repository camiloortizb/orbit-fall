#include "Bullet.h"
#include "Constantes.h"
#include "Geometria.h"
#include <cmath>

namespace
{
    b2Body * crearCuerpoBala(b2World & mundo, double x, double y, double angulo, bool delJugador, TipoBala tipo)
    {
        b2BodyDef definicion;
        definicion.type = b2_dynamicBody;
        definicion.position.Set(static_cast<float>(x), static_cast<float>(y));
        definicion.angle = static_cast<float>(angulo);
        definicion.bullet = true;   // detección continua: no atraviesa enemigos a alta velocidad
        definicion.fixedRotation = true;
        b2Body * cuerpo = mundo.CreateBody(&definicion);

        b2CircleShape circulo;
        circulo.m_radius = static_cast<float>(reglas::RADIO_BALA);
        b2FixtureDef fixture;
        fixture.shape = &circulo;
        fixture.density = 0.1f;
        fixture.isSensor = true;
        if (delJugador)
        {
            fixture.filter.categoryBits = categoria::BALA_JUGADOR;
            fixture.filter.maskBits = categoria::ENEMIGO;
        }
        else
        {
            fixture.filter.categoryBits = categoria::BALA_ENEMIGA;
            fixture.filter.maskBits = categoria::JUGADOR;
        }
        cuerpo->CreateFixture(&fixture);

        double velocidad = delJugador ? reglas::VELOCIDAD_BALA : reglas::VELOCIDAD_BALA_ENEMIGA;
        if (delJugador && tipo == TipoBala::Misil)
        {
            velocidad = reglas::VELOCIDAD_MISIL;
        }
        cuerpo->SetLinearVelocity(b2Vec2(static_cast<float>(std::sin(angulo) * velocidad),
                                         static_cast<float>(-std::cos(angulo) * velocidad)));
        return cuerpo;
    }
}

Bullet::Bullet(b2World & mundo, double x, double y, double angulo,
               TipoBala tipo, bool delJugador, int tipoEnemigo)
    : Entidad(crearCuerpoBala(mundo, x, y, angulo, delJugador, tipo)),
      tipo(tipo),
      delJugador(delJugador),
      tipoEnemigo(tipoEnemigo),
      tiempoRestante(!delJugador ? reglas::VIDA_BALA_ENEMIGA
                                 : (tipo == TipoBala::Misil ? reglas::VIDA_MISIL : reglas::VIDA_BALA))
{
}

double Bullet::getVelocidadX() const
{
    return cuerpo->GetLinearVelocity().x;
}

double Bullet::getVelocidadY() const
{
    return cuerpo->GetLinearVelocity().y;
}

TipoEntidad Bullet::getTipoEntidad() const
{
    return TipoEntidad::Bala;
}

void Bullet::actualizar(double dt)
{
    tiempoRestante -= dt;
    if (tiempoRestante <= 0.0)
    {
        marcarDestruida();
    }
    if (esMisil() && tieneObjetivo)
    {
        // Teledirigido: gira hacia el objetivo, como mucho GIRO_MISIL rad/s (no dobla en seco).
        b2Vec2 posicion = cuerpo->GetPosition();
        double actual = cuerpo->GetAngle();
        double deseado = geo::anguloHacia(posicion, objetivo);
        double nuevo = geo::girarHacia(actual, deseado, reglas::GIRO_MISIL * dt);
        cuerpo->SetTransform(posicion, static_cast<float>(nuevo));
        cuerpo->SetLinearVelocity(static_cast<float>(reglas::VELOCIDAD_MISIL) * geo::direccion(nuevo));
    }
}

void Bullet::setObjetivo(double x, double y)
{
    if (std::isfinite(x) && std::isfinite(y))
    {
        objetivo.Set(static_cast<float>(x), static_cast<float>(y));
        tieneObjetivo = true;
    }
}

void Bullet::sinObjetivo()
{
    tieneObjetivo = false;
}

bool Bullet::esMisil() const
{
    return delJugador && tipo == TipoBala::Misil;
}

TipoBala Bullet::getTipo() const
{
    return tipo;
}

bool Bullet::esDelJugador() const
{
    return delJugador;
}

int Bullet::getTipoEnemigo() const
{
    return tipoEnemigo;
}

int Bullet::getDanio() const
{
    // Láser 1, Doble 1 (pero son dos balas), Plasma 2, Misil 4 (reglas::DANIO_BALA).
    return delJugador ? reglas::DANIO_BALA[static_cast<int>(tipo)] : 1;
}
