#include "Enemy.h"
#include "Constantes.h"
#include "Geometria.h"
#include <algorithm>
#include <cmath>

namespace
{
    b2Body * crearCuerpoEnemigo(b2World & mundo, double x, double y, TipoEnemigo tipo)
    {
        int indice = static_cast<int>(tipo);

        b2BodyDef definicion;
        definicion.type = b2_dynamicBody;
        definicion.position.Set(static_cast<float>(x), static_cast<float>(y));
        definicion.fixedRotation = true;
        b2Body * cuerpo = mundo.CreateBody(&definicion);

        b2CircleShape circulo;
        circulo.m_radius = static_cast<float>(reglas::RADIO_ENEMIGO[indice]);
        b2FixtureDef fixture;
        fixture.shape = &circulo;
        fixture.density = 1.0f;
        fixture.isSensor = true;
        fixture.filter.categoryBits = categoria::ENEMIGO;
        fixture.filter.maskBits = categoria::JUGADOR | categoria::BALA_JUGADOR;
        cuerpo->CreateFixture(&fixture);
        return cuerpo;
    }
}

Enemy::Enemy(b2World & mundo, double x, double y, TipoEnemigo tipo, unsigned int semilla)
    : Entidad(crearCuerpoEnemigo(mundo, x, y, tipo)),
      tipo(tipo),
      vida(reglas::VIDA_ENEMIGO[static_cast<int>(tipo)]),
      ia(tipo, semilla)
{
}

TipoEntidad Enemy::getTipoEntidad() const
{
    return TipoEntidad::Enemigo;
}

ComandoIA Enemy::actualizar(const Percepcion & percepcion, double dt)
{
    ComandoIA comando = ia.pensar(percepcion, dt);
    destello = std::max(0.0, destello - dt);

    b2Vec2 velocidad = cuerpo->GetLinearVelocity();
    if (comando.directo)
    {
        velocidad = comando.velocidadDeseada;
    }
    else
    {
        // "Steering": se acerca a la velocidad deseada con aceleración limitada (curvas suaves).
        double aceleracion = reglas::ACELERACION_ENEMIGO[static_cast<int>(tipo)];
        velocidad += geo::limitar(comando.velocidadDeseada - velocidad, aceleracion * dt);
    }
    cuerpo->SetLinearVelocity(velocidad);
    cuerpo->SetTransform(cuerpo->GetPosition(), static_cast<float>(comando.anguloMirada));
    return comando;
}

bool Enemy::recibirDanio(int danio)
{
    vida -= danio;
    destello = reglas::DESTELLO_GOLPE;
    if (vida <= 0)
    {
        marcarDestruida();
        return true;
    }
    return false;
}

TipoEnemigo Enemy::getTipo() const { return tipo; }
int Enemy::getPuntos() const { return reglas::PUNTOS_ENEMIGO[static_cast<int>(tipo)]; }
int Enemy::getVida() const { return vida; }
double Enemy::getRadio() const { return reglas::RADIO_ENEMIGO[static_cast<int>(tipo)]; }
EstadoIA Enemy::getEstado() const { return ia.getEstado(); }

double Enemy::getFraccionVida() const
{
    return static_cast<double>(vida) / reglas::VIDA_ENEMIGO[static_cast<int>(tipo)];
}

void Enemy::empujar(b2Vec2 cambioVelocidad)
{
    if (std::isfinite(cambioVelocidad.x) && std::isfinite(cambioVelocidad.y))
    {
        cuerpo->SetLinearVelocity(cuerpo->GetLinearVelocity() + cambioVelocidad);
    }
}

void Enemy::setFactorCadencia(double factor)
{
    ia.setFactorCadencia(factor);
}

double Enemy::getDestello() const
{
    return destello / reglas::DESTELLO_GOLPE;
}
