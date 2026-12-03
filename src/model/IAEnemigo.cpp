#include "IAEnemigo.h"
#include "Constantes.h"
#include "Geometria.h"
#include <cmath>

IAEnemigo::IAEnemigo(TipoEnemigo tipo, unsigned int semilla)
    : tipo(tipo),
      estado(tipo == TipoEnemigo::Basico ? EstadoIA::Acercarse
             : tipo == TipoEnemigo::Elite ? EstadoIA::Orbitar : EstadoIA::Flotar),
      enfriamiento(1.0 + (semilla % 7) * 0.15),
      sentido((semilla % 2 == 0) ? 1 : -1),
      fase((semilla % 360) * geo::PI / 180.0)
{
}

EstadoIA IAEnemigo::getEstado() const
{
    return estado;
}

int IAEnemigo::getSentido() const
{
    return sentido;
}

int IAEnemigo::faseJefe(double fraccionVida)
{
    if (fraccionVida > 0.66) return 1;
    if (fraccionVida > 0.33) return 2;
    return 3;
}

void IAEnemigo::cambiarEstado(EstadoIA nuevo)
{
    estado = nuevo;
    tiempoEnEstado = 0.0;
}

b2Vec2 IAEnemigo::separacion(const Percepcion & p) const
{
    // Cada vecino muy cerca "empuja" en sentido contrario: así no se apilan.
    b2Vec2 empuje(0.0f, 0.0f);
    for (const b2Vec2 & vecino : p.vecinos)
    {
        b2Vec2 lejos = p.posicion - vecino;
        float distancia = lejos.Length();
        if (distancia > 1e-4f && distancia < reglas::SEPARACION)
        {
            float fuerza = static_cast<float>((reglas::SEPARACION - distancia) / reglas::SEPARACION);
            empuje += (fuerza / distancia) * lejos;
        }
    }
    return 6.0f * empuje;
}

ComandoIA IAEnemigo::pensar(const Percepcion & p, double dt)
{
    reloj += dt;
    tiempoEnEstado += dt;
    enfriamiento -= dt;

    ComandoIA comando;
    comando.anguloMirada = geo::anguloHacia(p.posicion, p.jugadorPosicion);

    switch (tipo)
    {
        case TipoEnemigo::Basico: pensarBasico(p, dt, comando); break;
        case TipoEnemigo::Elite:  pensarElite(p, dt, comando);  break;
        case TipoEnemigo::Jefe:   pensarJefe(p, dt, comando);   break;
    }

    if (!comando.directo)
    {
        comando.velocidadDeseada += separacion(p);
    }
    return comando;
}

// ---------------------------------------------------------------- básico

void IAEnemigo::pensarBasico(const Percepcion & p, double dt, ComandoIA & comando)
{
    (void)dt;
    const double velocidad = reglas::VELOCIDAD_ENEMIGO[0];
    b2Vec2 haciaJugador = p.jugadorPosicion - p.posicion;
    double distancia = haciaJugador.Length();
    b2Vec2 frente = geo::normalizar(haciaJugador);
    b2Vec2 costado = geo::perpendicular(frente);

    if (estado == EstadoIA::Acercarse)
    {
        // Avanza hacia el jugador zigzagueando (seno): no es un blanco fácil.
        float zigzag = static_cast<float>(std::sin(reloj * 2.5 + fase) * velocidad * 0.8);
        comando.velocidadDeseada = static_cast<float>(velocidad) * frente + zigzag * costado;
        if (distancia < reglas::DISTANCIA_PREFERIDA_BASICO + 2.0)
        {
            cambiarEstado(EstadoIA::Ametrallar);
        }
    }
    else   // Ametrallar
    {
        // Se mueve de costado y corrige la distancia para quedarse a ~10 m.
        if (tiempoEnEstado > 1.6 + 0.3 * sentido)
        {
            sentido = -sentido;
            tiempoEnEstado = 0.0;
        }
        float correccion = static_cast<float>((distancia - reglas::DISTANCIA_PREFERIDA_BASICO) * 0.9);
        comando.velocidadDeseada = static_cast<float>(sentido * velocidad * 0.7) * costado + correccion * frente;
        if (distancia > reglas::DISTANCIA_ACERCARSE)
        {
            cambiarEstado(EstadoIA::Acercarse);
        }
    }
    comando.velocidadDeseada = geo::limitar(comando.velocidadDeseada, velocidad);

    if (enfriamiento <= 0.0 && distancia < reglas::ALCANCE_DISPARO)
    {
        double angulo;
        geo::apuntarConAnticipacion(p.posicion, p.jugadorPosicion, p.jugadorVelocidad,
                                    reglas::VELOCIDAD_BALA_ENEMIGA, angulo);
        comando.disparos.push_back(angulo);
        enfriamiento = reglas::ENFRIAMIENTO_BASICO * factorCadencia;
    }
}

// ---------------------------------------------------------------- élite

bool IAEnemigo::balaPorPegar(const Percepcion & p, b2Vec2 & esquive) const
{
    // Para cada bala: ¿en los próximos ANTICIPACION_ESQUIVE s pasa a menos de RADIO_ESQUIVE m?
    for (const auto & bala : p.balasJugador)
    {
        b2Vec2 posicionBala = bala.first;
        b2Vec2 velocidadBala = bala.second;
        double v2 = b2Dot(velocidadBala, velocidadBala);
        if (v2 < 1e-6)
        {
            continue;
        }
        double t = b2Dot(p.posicion - posicionBala, velocidadBala) / v2;   // momento de máxima cercanía
        if (t <= 0.0 || t > reglas::ANTICIPACION_ESQUIVE)
        {
            continue;
        }
        b2Vec2 masCerca = posicionBala + static_cast<float>(t) * velocidadBala;
        b2Vec2 desvio = p.posicion - masCerca;
        if (desvio.Length() < static_cast<float>(reglas::RADIO_ESQUIVE))
        {
            // Se corre perpendicular a la bala, hacia el lado en el que ya estaba.
            b2Vec2 lado = geo::perpendicular(geo::normalizar(velocidadBala));
            if (b2Dot(lado, desvio) < 0.0f)
            {
                lado = -lado;
            }
            esquive = lado;
            return true;
        }
    }
    return false;
}

void IAEnemigo::pensarElite(const Percepcion & p, double dt, ComandoIA & comando)
{
    const double velocidad = reglas::VELOCIDAD_ENEMIGO[2];
    b2Vec2 haciaJugador = p.jugadorPosicion - p.posicion;
    double distancia = haciaJugador.Length();
    b2Vec2 frente = geo::normalizar(haciaJugador);
    b2Vec2 costado = geo::perpendicular(frente);

    b2Vec2 esquive;
    if (estado != EstadoIA::Esquivar && balaPorPegar(p, esquive))
    {
        direccionEsquive = esquive;
        cambiarEstado(EstadoIA::Esquivar);
    }

    if (estado == EstadoIA::Esquivar)
    {
        comando.velocidadDeseada = static_cast<float>(reglas::VELOCIDAD_ESQUIVE) * direccionEsquive;
        comando.directo = true;
        if (tiempoEnEstado >= reglas::DURACION_ESQUIVE)
        {
            sentido = -sentido;   // después de esquivar, orbita para el otro lado
            cambiarEstado(EstadoIA::Orbitar);
        }
    }
    else   // Orbitar
    {
        float radial = static_cast<float>((distancia - reglas::RADIO_ORBITA_ELITE) * 1.2);
        comando.velocidadDeseada = static_cast<float>(sentido * velocidad) * costado + radial * frente;
        comando.velocidadDeseada = geo::limitar(comando.velocidadDeseada, velocidad);
    }

    // Ráfaga de 3 tiros cada ENFRIAMIENTO_RAFAGA.
    if (rafagaRestante == 0 && enfriamiento <= 0.0 && distancia < reglas::ALCANCE_DISPARO)
    {
        rafagaRestante = 3;
        relojRafaga = 0.0;
        enfriamiento = reglas::ENFRIAMIENTO_RAFAGA * factorCadencia;
    }
    if (rafagaRestante > 0)
    {
        relojRafaga -= dt;
        if (relojRafaga <= 0.0)
        {
            double angulo;
            geo::apuntarConAnticipacion(p.posicion, p.jugadorPosicion, p.jugadorVelocidad,
                                        reglas::VELOCIDAD_BALA_ENEMIGA, angulo);
            comando.disparos.push_back(angulo);
            rafagaRestante--;
            relojRafaga = 0.12;
        }
    }
}

// ---------------------------------------------------------------- jefe

void IAEnemigo::pensarJefe(const Percepcion & p, double dt, ComandoIA & comando)
{
    const double velocidad = reglas::VELOCIDAD_ENEMIGO[1];
    int faseActual = faseJefe(p.fraccionVida);
    enfriamientoEmbestida -= dt;
    enfriamientoInvocar -= dt;

    switch (estado)
    {
        case EstadoIA::Preparar:
            // Se frena y "apunta" (la Vista puede hacerlo titilar). Después embiste.
            comando.velocidadDeseada = b2Vec2(0.0f, 0.0f);
            comando.anguloMirada = geo::anguloHacia(p.posicion, objetivoEmbestida);
            if (tiempoEnEstado > 0.6)
            {
                cambiarEstado(EstadoIA::Embestir);
            }
            return;
        case EstadoIA::Embestir:
            comando.velocidadDeseada = 17.0f * geo::normalizar(objetivoEmbestida - p.posicion);
            comando.anguloMirada = geo::anguloHacia(p.posicion, objetivoEmbestida);
            comando.directo = true;
            if (tiempoEnEstado > 0.8)
            {
                cambiarEstado(EstadoIA::Recuperar);
            }
            return;
        case EstadoIA::Recuperar:
            comando.velocidadDeseada = b2Vec2(0.0f, 0.0f);
            if (tiempoEnEstado > 0.7)
            {
                cambiarEstado(EstadoIA::Flotar);
            }
            return;
        default:
            break;
    }

    // Flotar: se queda delante (arriba) del jugador, balanceándose de lado a lado.
    b2Vec2 puntoIdeal(p.jugadorPosicion.x + static_cast<float>(std::sin(reloj * 0.6 + fase) * 8.0),
                      p.jugadorPosicion.y - 11.0f);
    b2Vec2 hacia = puntoIdeal - p.posicion;
    comando.velocidadDeseada = geo::limitar(1.5f * hacia, velocidad * (faseActual == 3 ? 1.5 : 1.0));

    // Abanico de balas: más balas y más seguido en cada fase.
    int balas = (faseActual == 3) ? 7 : 5;
    double cadencia = (faseActual == 1) ? 1.6 : (faseActual == 2 ? 1.4 : 1.1);
    if (enfriamiento <= 0.0)
    {
        double centro = geo::anguloHacia(p.posicion, p.jugadorPosicion);
        double apertura = 0.9;
        for (int i = 0; i < balas; i++)
        {
            comando.disparos.push_back(centro - apertura / 2.0 + apertura * i / (balas - 1));
        }
        enfriamiento = cadencia * factorCadencia;
    }

    if (faseActual >= 2)
    {
        if (enfriamientoEmbestida <= 0.0)
        {
            objetivoEmbestida = p.jugadorPosicion;
            enfriamientoEmbestida = (faseActual == 3) ? 3.5 : 4.5;
            cambiarEstado(EstadoIA::Preparar);
        }
        if (enfriamientoInvocar <= 0.0)
        {
            comando.invocar = 2;
            enfriamientoInvocar = (faseActual == 3) ? 6.0 : 7.0;
        }
    }
}

void IAEnemigo::setFactorCadencia(double factor)
{
    factorCadencia = factor > 0.1 ? factor : 0.1;
}
