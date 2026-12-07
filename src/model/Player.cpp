#include "Player.h"
#include "Constantes.h"
#include "Geometria.h"
#include <algorithm>
#include <cmath>

namespace
{
    b2Body * crearCuerpoJugador(b2World & mundo, double x, double y)
    {
        b2BodyDef definicion;
        definicion.type = b2_dynamicBody;
        definicion.position.Set(static_cast<float>(x), static_cast<float>(y));
        definicion.fixedRotation = true;   // el ángulo lo maneja el Modelo (mira al mouse)
        b2Body * cuerpo = mundo.CreateBody(&definicion);

        b2PolygonShape caja;
        caja.SetAsBox(static_cast<float>(reglas::MEDIO_ANCHO_NAVE),
                      static_cast<float>(reglas::MEDIO_ALTO_NAVE));
        b2FixtureDef fixture;
        fixture.shape = &caja;
        fixture.density = 1.0f;
        fixture.isSensor = true;   // detectamos choques pero no queremos rebotes
        fixture.filter.categoryBits = categoria::JUGADOR;
        fixture.filter.maskBits = categoria::ENEMIGO | categoria::BALA_ENEMIGA;
        cuerpo->CreateFixture(&fixture);
        return cuerpo;
    }
}

Player::Player(b2World & mundo, double x, double y)
    : Entidad(crearCuerpoJugador(mundo, x, y))
{
}

TipoEntidad Player::getTipoEntidad() const
{
    return TipoEntidad::Jugador;
}

b2Vec2 Player::siguienteVelocidad(b2Vec2 velocidad, b2Vec2 direccion, double dt, double velocidadMaxima,
                                  double aceleracion)
{
    if (direccion.Length() > 1e-4f)
    {
        // Acelera hacia (dirección * máxima), como mucho aceleracion*dt por cuadro.
        b2Vec2 objetivo = static_cast<float>(velocidadMaxima) * geo::normalizar(direccion);
        b2Vec2 cambio = geo::limitar(objetivo - velocidad, aceleracion * dt);
        return velocidad + cambio;
    }
    // Sin input: frena exponencialmente (amortiguación fuerte = poco derrape).
    float factor = static_cast<float>(std::exp(-reglas::AMORTIGUACION * dt));
    b2Vec2 nueva = factor * velocidad;
    if (nueva.Length() < 0.05f)
    {
        nueva.SetZero();
    }
    return nueva;
}

void Player::setDireccion(double dx, double dy)
{
    // Entradas raras (NaN, infinito, 1000) se acotan a -1..1: la nave nunca va más rápido que su máximo.
    auto acotar = [](double v) { return std::isfinite(v) ? std::clamp(v, -1.0, 1.0) : 0.0; };
    direccion.Set(static_cast<float>(acotar(dx)), static_cast<float>(acotar(dy)));
}

void Player::setAnguloObjetivo(double angulo)
{
    if (std::isfinite(angulo))
    {
        anguloObjetivo = geo::envolverAngulo(angulo);
    }
}

bool Player::intentarNitro()
{
    if (!nitroListo())
    {
        return false;
    }
    // Salto de velocidad inmediato: arranca ya a la velocidad del nitro (se siente el empujón).
    sentidoNitro = direccion.Length() > 1e-4f ? geo::normalizar(direccion) : geo::direccion(getAngulo());
    cuerpo->SetLinearVelocity(static_cast<float>(getVelocidadMaxima() * reglas::FACTOR_NITRO) * sentidoNitro);
    tiempoNitro = reglas::DURACION_NITRO;
    return true;
}

void Player::actualizar(double dt, bool conCombustible)
{
    if (tiempoNitro > 0.0)
    {
        tiempoNitro -= dt;
        if (tiempoNitro <= 0.0)
        {
            tiempoNitro = 0.0;
            recargaNitro = reglas::RECARGA_NITRO;   // la recarga arranca cuando se termina
        }
    }
    else
    {
        recargaNitro = std::max(0.0, recargaNitro - dt);
    }

    if (tiempoNitro > 0.0)
    {
        // Con nitro: máxima x FACTOR_NITRO y aceleración fuerte. Se puede doblar con las flechas;
        // si las soltás, sigue empujando hacia donde iba.
        if (direccion.Length() > 1e-4f)
        {
            sentidoNitro = geo::normalizar(direccion);
        }
        double maxima = getVelocidadMaxima() * reglas::FACTOR_NITRO;
        cuerpo->SetLinearVelocity(siguienteVelocidad(cuerpo->GetLinearVelocity(), sentidoNitro, dt, maxima,
                                                     reglas::ACELERACION_NITRO));
    }
    else
    {
        double maxima = getVelocidadMaxima() * (conCombustible ? 1.0 : reglas::FACTOR_SIN_COMBUSTIBLE);
        b2Vec2 velocidad = cuerpo->GetLinearVelocity();
        // Al terminar el nitro la velocidad puede ser mayor que la máxima: baja de a poco.
        if (velocidad.Length() > maxima)
        {
            velocidad = geo::limitar(velocidad, std::max(maxima, velocidad.Length() - 120.0 * dt));
        }
        cuerpo->SetLinearVelocity(siguienteVelocidad(velocidad, direccion, dt, maxima));
    }

    // Puntería suave: cada cuadro recorre una fracción fija de lo que falta (suavizado exponencial),
    // así los giros grandes son rápidos y los ajustes chicos no tiemblan. Nunca más rápido que VELOCIDAD_GIRO.
    double actual = cuerpo->GetAngle();
    double falta = geo::envolverAngulo(anguloObjetivo - actual);
    double paso = falta * (1.0 - std::exp(-reglas::SUAVIZADO_PUNTERIA * dt));
    double maximoPaso = reglas::VELOCIDAD_GIRO * dt;
    paso = std::clamp(paso, -maximoPaso, maximoPaso);
    cuerpo->SetTransform(cuerpo->GetPosition(), static_cast<float>(geo::envolverAngulo(actual + paso)));
}

void Player::reaparecer(double x, double y)
{
    cuerpo->SetTransform(b2Vec2(static_cast<float>(x), static_cast<float>(y)), 0.0f);
    detener();
    recargaNitro = 0.0;   // sector nuevo o partida nueva: nitro listo
    anguloObjetivo = 0.0;
    destruida = false;
}

void Player::detener()
{
    cuerpo->SetLinearVelocity(b2Vec2(0.0f, 0.0f));
    direccion.SetZero();
    if (tiempoNitro > 0.0)
    {
        recargaNitro = reglas::RECARGA_NITRO;   // un nitro cortado (golpe fatal) igual se recarga
    }
    tiempoNitro = 0.0;
}

void Player::evolucionar(TipoNave nueva)
{
    // Cada nave tiene su velocidad, cadencia, casco y arma (reglas::VELOCIDAD_NAVE, ENFRIAMIENTO_NAVE...).
    nave = nueva;
}

TipoNave Player::getNave() const { return nave; }
double Player::getVelocidadMaxima() const { return reglas::VELOCIDAD_NAVE[static_cast<int>(nave)]; }
double Player::getEnfriamientoDisparo() const { return reglas::ENFRIAMIENTO_NAVE[static_cast<int>(nave)]; }
double Player::getCascoMaximo() const { return reglas::CASCO_NAVE[static_cast<int>(nave)]; }
TipoBala Player::getArmaBase() const { return static_cast<TipoBala>(reglas::ARMA_NAVE[static_cast<int>(nave)]); }

void Player::empujar(double vx, double vy)
{
    if (std::isfinite(vx) && std::isfinite(vy))
    {
        cuerpo->SetLinearVelocity(cuerpo->GetLinearVelocity() + b2Vec2(static_cast<float>(vx), static_cast<float>(vy)));
    }
}
b2Vec2 Player::getDireccion() const { return direccion; }
bool Player::estaMoviendose() const { return direccion.Length() > 1e-4f; }
bool Player::enNitro() const { return tiempoNitro > 0.0; }
bool Player::nitroListo() const { return tiempoNitro <= 0.0 && recargaNitro <= 0.0; }
double Player::getNitroRestante01() const { return std::clamp(tiempoNitro / reglas::DURACION_NITRO, 0.0, 1.0); }

double Player::getNitroListo() const
{
    if (tiempoNitro > 0.0)
    {
        return 0.0;
    }
    return std::clamp(1.0 - recargaNitro / reglas::RECARGA_NITRO, 0.0, 1.0);
}
double Player::getVelocidadX() const { return cuerpo->GetLinearVelocity().x; }
double Player::getVelocidadY() const { return cuerpo->GetLinearVelocity().y; }

double Player::getPuntaX() const
{
    return getX() + std::sin(getAngulo()) * reglas::MEDIO_ALTO_NAVE;
}

double Player::getPuntaY() const
{
    return getY() - std::cos(getAngulo()) * reglas::MEDIO_ALTO_NAVE;
}
