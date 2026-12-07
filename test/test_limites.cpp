// Tests "al límite" del Modelo: estrés, entradas extremas, bordes, sesiones largas,
// casos raros de la IA y archivos rotos. Todo sin ventana (std + Box2D) y en pocos segundos.
// TAU_MAIN está en test_modelo.cpp.
#include <tau/tau.h>
#include <algorithm>
#include <cmath>

// Tau no trae "casi igual" para decimales: |a - b| <= tolerancia.
#ifndef CHECK_NEAR
#define CHECK_NEAR(a, b, tolerancia) CHECK_LE(std::abs(static_cast<double>(a) - static_cast<double>(b)), (tolerancia))
#endif
#include <climits>
#include <cmath>
#include <limits>
#include "Modelo.h"
#include "Constantes.h"
#include "Geometria.h"
#include "IAEnemigo.h"
#include "Partida.h"

namespace
{
    const double PASO = 1.0 / 60.0;

    bool finito(double v) { return std::isfinite(v); }

    // Revisa que no haya NaN/infinitos en nada y que los contadores estén en rango.
    bool estadoSano(const Modelo & m)
    {
        const Player & j = m.getJugador();
        if (!finito(j.getX()) || !finito(j.getY()) || !finito(j.getAngulo())
            || !finito(j.getVelocidadX()) || !finito(j.getVelocidadY())) return false;
        if (j.getX() < 0.0 || j.getX() > m.getAncho() || j.getY() < 0.0 || j.getY() > m.getLargo()) return false;
        for (const auto & e : m.getEnemigos())
            if (!finito(e->getX()) || !finito(e->getY()) || !finito(e->getAngulo())) return false;
        for (const auto & b : m.getBalas())
            if (!finito(b->getX()) || !finito(b->getY())) return false;
        for (const auto & p : m.getPickups())
            if (!finito(p.x) || !finito(p.y)) return false;
        if (!finito(m.getCombustible()) || m.getCombustible() < 0.0 || m.getCombustible() > reglas::COMBUSTIBLE_MAXIMO) return false;
        if (!finito(m.getCasco()) || m.getCasco() > m.getCascoMaximo()) return false;
        if (!finito(m.getEscudo()) || m.getEscudo() < 0.0 || m.getEscudo() > reglas::ESCUDO_MAXIMO) return false;
        if (m.getPuntos() < 0 || m.getPuntos() > reglas::PUNTOS_MAXIMOS) return false;
        if (m.getSector() < 1 || m.getSector() > reglas::SECTOR_MAXIMO) return false;
        if (m.getVidas() < 0 || m.getVidas() > 9) return false;
        if (static_cast<int>(m.getBalas().size()) > reglas::MAXIMO_BALAS) return false;
        if (static_cast<int>(m.getPickups().size()) > reglas::MAXIMO_PICKUPS) return false;
        return true;
    }

    // Jugador automático simple: apunta al enemigo más cercano, dispara siempre, zigzaguea,
    // sube despacio, usa nitro cada tanto y tira misiles si puede. Determinista (sin azar propio).
    void pasoDelBot(Modelo & m, int cuadro)
    {
        const Player & j = m.getJugador();
        const Enemy * cercano = nullptr;
        double mejor = 1e18;
        for (const auto & e : m.getEnemigos())
        {
            double dx = e->getX() - j.getX(), dy = e->getY() - j.getY();
            if (dx * dx + dy * dy < mejor) { mejor = dx * dx + dy * dy; cercano = e.get(); }
        }
        double t = cuadro * PASO;
        double dx = std::sin(t * 1.3);
        double dy = (cuadro / 120) % 3 == 0 ? 0.6 : -0.8;   // casi siempre sube, a veces retrocede
        if (j.getX() < 6.0) dx = 1.0;
        if (j.getX() > m.getAncho() - 6.0) dx = -1.0;
        m.mover(dx, dy);
        if (cercano != nullptr) m.apuntarA(cercano->getX(), cercano->getY());
        else m.apuntarSegunMovimiento();
        m.disparar();
        if (cuadro % 150 == 0) m.nitro();
        if (cuadro % 40 == 0) m.dispararMisil();
    }

    struct ResultadoSesion
    {
        int partidas = 0;
        int victorias = 0;
        long long puntosTotales = 0;
        long long bajasTotales = 0;
        int maximoEnemigos = 0;
        int maximoBalas = 0;
        bool sano = true;
        bool puntosNuncaBajan = true;
    };

    ResultadoSesion jugarSesion(unsigned int semilla, double minutos)
    {
        ResultadoSesion r;
        Modelo m(reglas::ANCHO_MUNDO, reglas::LARGO_SECTOR, semilla);
        int puntosAntes = 0;
        int cuadros = static_cast<int>(minutos * 60.0 * 60.0);
        for (int c = 0; c < cuadros; c++)
        {
            pasoDelBot(m, c);
            m.actualizar(PASO);
            m.limpiarEventos();
            if (m.getPuntos() < puntosAntes) r.puntosNuncaBajan = false;
            puntosAntes = m.getPuntos();
            r.maximoEnemigos = std::max(r.maximoEnemigos, static_cast<int>(m.getEnemigos().size()));
            r.maximoBalas = std::max(r.maximoBalas, static_cast<int>(m.getBalas().size()));
            if (c % 30 == 0 && !estadoSano(m)) r.sano = false;
            if (m.esGameOver() || m.esVictoria())
            {
                r.partidas++;
                if (m.esVictoria()) r.victorias++;
                r.puntosTotales += m.getPuntos();
                r.bajasTotales += m.getEnemigosDestruidos();
                m.reiniciar();
                puntosAntes = 0;
            }
        }
        r.puntosTotales += m.getPuntos();
        r.bajasTotales += m.getEnemigosDestruidos();
        return r;
    }
}

// ---------------------------------------------------------------- estrés

TEST(Estres, doscientosEnemigosYLluviaDeBalasSinNaNNiCuelgues)
{
    Modelo m(reglas::ANCHO_MUNDO, reglas::LARGO_SECTOR, 77);
    m.setAparicionesActivas(false);
    double cx = m.getJugador().getX(), cy = m.getJugador().getY();
    for (int i = 0; i < 200; i++)
    {
        double a = i * 0.7;
        double r = 6.0 + (i % 20);
        m.agregarEnemigoParaPrueba(cx + std::sin(a) * r, cy - 15.0 - std::cos(a) * r,
                                   static_cast<TipoEnemigo>(i % 3));
    }
    bool sano = true;
    for (int c = 0; c < 60 * 6; c++)
    {
        m.mover(std::sin(c * 0.05), std::cos(c * 0.05));
        m.apuntarA(cx + std::sin(c * 0.1) * 10.0, cy - 10.0);
        m.disparar();
        m.actualizar(PASO);
        m.limpiarEventos();
        if (!estadoSano(m) && !m.esGameOver()) sano = false;
    }
    CHECK_TRUE(sano);
    CHECK_LE(static_cast<int>(m.getBalas().size()), reglas::MAXIMO_BALAS);
    CHECK_LT(m.getEnemigos().size(), 200u + 1u);   // las invocaciones del jefe respetan el tope
}

TEST(Estres, conElTiempoLasBalasSeLimpianSolas)
{
    Modelo m(reglas::ANCHO_MUNDO, reglas::LARGO_SECTOR, 3);
    m.setAparicionesActivas(false);
    for (int c = 0; c < 60 * 5; c++) { m.apuntarA(m.getJugador().getX() + std::sin(c * 0.3), 0.0); m.disparar(); m.actualizar(PASO); }
    CHECK_GT(m.getBalas().size(), 0u);
    for (int c = 0; c < 60 * 4; c++) m.actualizar(PASO);   // más que la vida de cualquier bala
    CHECK_EQ(m.getBalas().size(), 0u);
}

// Ronda 3: antes el enemigo lejano desaparecía; ahora hay que derribar a todas las naves del sector,
// así que vuelve a entrar justo afuera de la pantalla (del mismo lado) y sigue contando como "restante".
TEST(Estres, losEnemigosQueQuedanMuyLejosVuelvenAEntrar)
{
    Modelo m(reglas::ANCHO_MUNDO, reglas::LARGO_SECTOR, 3);
    m.setAparicionesActivas(false);
    double jx = m.getJugador().getX(), jy = m.getJugador().getY();
    m.agregarEnemigoParaPrueba(jx, jy - reglas::DISTANCIA_DESAPARECER - 5.0, TipoEnemigo::Basico);
    m.actualizar(PASO);
    m.actualizar(PASO);
    REQUIRE_EQ(m.getEnemigos().size(), 1u);
    const Enemy & e = *m.getEnemigos().front();
    double distancia = std::hypot(e.getX() - jx, e.getY() - jy);
    CHECK_LT(distancia, reglas::DISTANCIA_APARICION + 1.0);
    CHECK_LT(e.getY(), jy);                 // volvió por arriba, por donde se había ido
    CHECK_EQ(m.getPuntos(), 0);             // irse no da puntos
    CHECK_EQ(m.getNavesRestantes(), 1);     // y sigue faltando derribarla
}

// ---------------------------------------------------------------- entradas extremas

TEST(Extremos, dtCeroNegativoNaNEInfinitoNoHacenNada)
{
    Modelo m(reglas::ANCHO_MUNDO, reglas::LARGO_SECTOR, 3);
    double x = m.getJugador().getX(), y = m.getJugador().getY();
    m.mover(1, 1);
    const double raros[] = {0.0, -1.0, -1e9, std::numeric_limits<double>::quiet_NaN(),
                            -std::numeric_limits<double>::infinity()};
    for (double dt : raros) m.actualizar(dt);
    CHECK_EQ(m.getJugador().getX(), x);
    CHECK_EQ(m.getJugador().getY(), y);
    CHECK_TRUE(estadoSano(m));
}

TEST(Extremos, unDtEnormeSeRecortaYNoTeletransporta)
{
    Modelo m(reglas::ANCHO_MUNDO, reglas::LARGO_SECTOR, 3);
    m.setAparicionesActivas(false);
    double y = m.getJugador().getY();
    double combustible = m.getCombustible();
    m.mover(0, -1);
    m.actualizar(1e9);
    m.actualizar(std::numeric_limits<double>::infinity());
    CHECK_TRUE(estadoSano(m));
    CHECK_LT(y - m.getJugador().getY(), 2.0 * reglas::DT_MAXIMO * reglas::VELOCIDAD_NAVE[0] + 0.01);
    CHECK_GE(m.getCombustible(), combustible - 2.0 * reglas::DT_MAXIMO * reglas::CONSUMO_POR_SEGUNDO - 1e-9);
    CHECK_EQ(m.getSector(), 1);
}

TEST(Extremos, todasLasTeclasALaVezYEntradasLocas)
{
    Modelo m(reglas::ANCHO_MUNDO, reglas::LARGO_SECTOR, 3);
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    bool sano = true;
    for (int c = 0; c < 60 * 5; c++)
    {
        // Izquierda+derecha y arriba+abajo a la vez se anulan (0, 0); además, valores absurdos.
        switch (c % 4)
        {
            case 0: m.mover(0, 0); break;
            case 1: m.mover(1e12, -1e12); break;
            case 2: m.mover(nan, inf); break;
            default: m.mover(-inf, nan); break;
        }
        m.apuntarA(c % 2 ? nan : 1e300, c % 3 ? -inf : 5.0);
        m.apuntarSegunMovimiento();
        m.disparar();
        m.dispararMisil();
        m.nitro();
        if (c % 50 == 0) { m.alternarPausa(); m.alternarPausa(); }
        m.actualizar(PASO);
        if (!estadoSano(m)) sano = false;
        double v = std::hypot(m.getJugador().getVelocidadX(), m.getJugador().getVelocidadY());
        // Ni con nitro (y un golpe encima) pasa del máximo de la nave más rápida x FACTOR_NITRO.
        if (v > reglas::VELOCIDAD_NAVE[2] * reglas::FACTOR_NITRO + reglas::EMPUJE_GOLPE_JUGADOR + 0.01) sano = false;
    }
    CHECK_TRUE(sano);
}

TEST(Extremos, spamDeNitroSinCombustibleNoHaceNadaNiBajaDeCero)
{
    Modelo m(reglas::ANCHO_MUNDO, reglas::LARGO_SECTOR, 3);
    m.setAparicionesActivas(false);
    int nitros = 0;
    for (int c = 0; c < 60 * 30; c++)
    {
        m.mover(c % 120 < 60 ? 1 : -1, 0);
        m.nitro();
        m.actualizar(PASO);
        for (const auto & e : m.getEventos()) if (e.tipo == TipoEvento::Nitro) nitros++;
        m.limpiarEventos();
        CHECK_GE(m.getCombustible(), 0.0);
    }
    // Con 100 de combustible y 15 por nitro, como mucho 6 nitros (más lo que se gasta moviéndose).
    CHECK_LE(nitros, static_cast<int>(reglas::COMBUSTIBLE_MAXIMO / reglas::COSTO_NITRO));
    CHECK_LT(m.getCombustible(), reglas::COSTO_NITRO);
    m.limpiarEventos();
    m.nitro();
    CHECK_EQ(m.getEventos().size(), 0u);
}

TEST(Extremos, sinCombustibleLaNaveVaAMediaMaquina)
{
    Modelo m(reglas::ANCHO_MUNDO, reglas::LARGO_SECTOR, 3);
    m.setAparicionesActivas(false);
    for (int c = 0; c < 60 * 75; c++) { m.mover(c % 240 < 120 ? 1 : -1, 0); m.actualizar(PASO); }
    REQUIRE_EQ(m.getCombustible(), 0.0);
    m.mover(1, 0);
    for (int c = 0; c < 60; c++) m.actualizar(PASO);
    CHECK_LE(std::abs(m.getJugador().getVelocidadX()),
             reglas::VELOCIDAD_NAVE[0] * reglas::FACTOR_SIN_COMBUSTIBLE + 0.01);
    CHECK_GT(std::abs(m.getJugador().getVelocidadX()), 1.0);   // pero se sigue moviendo
}

// ---------------------------------------------------------------- bordes

TEST(Bordes, elPuntajeNoDesbordaNiBaja)
{
    Modelo m(reglas::ANCHO_MUNDO, reglas::LARGO_SECTOR, 3);
    m.setAparicionesActivas(false);
    m.sumarPuntosParaPrueba(LLONG_MAX / 2);
    m.sumarPuntosParaPrueba(LLONG_MAX / 2);
    CHECK_EQ(m.getPuntos(), reglas::PUNTOS_MAXIMOS);
    m.sumarPuntosParaPrueba(-1000000);
    CHECK_EQ(m.getPuntos(), reglas::PUNTOS_MAXIMOS);
    CHECK_TRUE(m.getJugador().getNave() == TipoNave::Nivel2);   // la Nave 3 además pide bajas
}

TEST(Bordes, laNaveNoSaleDelMapaPorNingunaEsquina)
{
    const double dirs[4][2] = {{-1, 1}, {1, 1}, {-1, 0}, {1, 0}};
    for (const auto & d : dirs)
    {
        Modelo m(reglas::ANCHO_MUNDO, reglas::LARGO_SECTOR, 3);
        m.setAparicionesActivas(false);
        for (int c = 0; c < 60 * 6; c++)
        {
            m.mover(d[0], d[1]);
            if (c % 80 == 0) m.nitro();
            m.actualizar(PASO);
        }
        const Player & j = m.getJugador();
        CHECK_GE(j.getX(), reglas::MARGEN_BORDE - 1e-3);
        CHECK_LE(j.getX(), m.getAncho() - reglas::MARGEN_BORDE + 1e-3);
        CHECK_LE(j.getY(), m.getLargo() - reglas::MARGEN_BORDE + 1e-3);
        CHECK_TRUE(estadoSano(m));
    }
}

TEST(Bordes, sinVidasEsGameOverYReiniciarDejaTodoComoNuevo)
{
    Modelo m(reglas::ANCHO_MUNDO, reglas::LARGO_SECTOR, 3);
    m.sumarPuntosParaPrueba(700);   // Nave 2
    for (int i = 0; i < reglas::VIDAS_INICIALES; i++)
    {
        m.herirJugadorParaPrueba(1e6);
        for (int c = 0; c < 120; c++) m.actualizar(PASO);   // pasa la invulnerabilidad
    }
    REQUIRE_TRUE(m.esGameOver());
    CHECK_EQ(m.getVidas(), 0);
    int puntos = m.getPuntos();
    m.disparar();
    m.nitro();
    m.alternarPausa();
    for (int c = 0; c < 60; c++) m.actualizar(PASO);
    CHECK_EQ(m.getPuntos(), puntos);
    CHECK_FALSE(m.estaPausado());

    m.reiniciar();
    CHECK_FALSE(m.esGameOver());
    CHECK_EQ(m.getVidas(), reglas::VIDAS_INICIALES);
    CHECK_EQ(m.getPuntos(), 0);
    CHECK_EQ(m.getSector(), 1);
    CHECK_EQ(m.getCombo(), 0);
    CHECK_EQ(m.getCasco(), reglas::CASCO_NAVE[0]);
    CHECK_EQ(m.getEscudo(), reglas::ESCUDO_MAXIMO);
    CHECK_EQ(m.getCombustible(), reglas::COMBUSTIBLE_MAXIMO);
    CHECK_EQ(m.getEnemigos().size(), 0u);
    CHECK_EQ(m.getBalas().size(), 0u);
    CHECK_EQ(m.getPickups().size(), 0u);
    CHECK_EQ(m.getOleadasEnSector(), 0);
    CHECK_TRUE(m.getJugador().getNave() == TipoNave::Nivel1);
    CHECK_TRUE(m.getArma() == TipoBala::Laser);
}

TEST(Bordes, lasVidasNuncaBajanDeCero)
{
    Modelo m(reglas::ANCHO_MUNDO, reglas::LARGO_SECTOR, 3);
    for (int i = 0; i < 20; i++) { m.herirJugadorParaPrueba(1e9); for (int c = 0; c < 100; c++) m.actualizar(PASO); }
    CHECK_EQ(m.getVidas(), 0);
    CHECK_EQ(m.getCasco(), 0.0);
}

// ---------------------------------------------------------------- sesiones largas

TEST(Sesion, doceMinutosDeBotSinRomperNadaYConTopesRespetados)
{
    ResultadoSesion r = jugarSesion(2026, 12.0);
    CHECK_TRUE(r.sano);
    CHECK_TRUE(r.puntosNuncaBajan);
    CHECK_LE(r.maximoEnemigos, reglas::MAXIMO_ENEMIGOS);
    CHECK_LE(r.maximoBalas, reglas::MAXIMO_BALAS);
    CHECK_GT(r.bajasTotales, 50);      // el bot de verdad juega
    CHECK_GT(r.puntosTotales, 500);
}

TEST(Sesion, conLaMismaSemillaLaPartidaEsIdentica)
{
    ResultadoSesion a = jugarSesion(99, 3.0);
    ResultadoSesion b = jugarSesion(99, 3.0);
    CHECK_EQ(a.puntosTotales, b.puntosTotales);
    CHECK_EQ(a.bajasTotales, b.bajasTotales);
    CHECK_EQ(a.partidas, b.partidas);
    CHECK_EQ(a.maximoEnemigos, b.maximoEnemigos);
}

// ---------------------------------------------------------------- IA: casos raros

TEST(IABorde, conElJugadorJustoEncimaNoDevuelveNaN)
{
    for (int tipo = 0; tipo < 3; tipo++)
    {
        IAEnemigo ia(static_cast<TipoEnemigo>(tipo), 5);
        Percepcion p;
        p.posicion = b2Vec2(10, 10);
        p.jugadorPosicion = b2Vec2(10, 10);
        p.vecinos.push_back(b2Vec2(10, 10));                          // un vecino en el mismo lugar
        p.balasJugador.push_back({b2Vec2(10, 10), b2Vec2(0, 0)});    // una bala quieta encima
        for (int i = 0; i < 300; i++)
        {
            p.fraccionVida = 1.0 - i / 300.0;   // el jefe pasa por las 3 fases
            ComandoIA c = ia.pensar(p, PASO);
            CHECK_TRUE(std::isfinite(c.velocidadDeseada.x) && std::isfinite(c.velocidadDeseada.y));
            CHECK_TRUE(std::isfinite(c.anguloMirada));
            for (double a : c.disparos) CHECK_TRUE(std::isfinite(a));
        }
    }
}

TEST(IABorde, balaJustoEnElRadioDeEsquiveNoEsquivaYApenasAdentroSi)
{
    // Esquiva si la bala va a pasar a MENOS de RADIO_ESQUIVE (estricto).
    const float r = static_cast<float>(reglas::RADIO_ESQUIVE);
    {
        IAEnemigo ia(TipoEnemigo::Elite, 3);
        Percepcion p;
        p.posicion = b2Vec2(0, 0);
        p.jugadorPosicion = b2Vec2(0, 9);
        p.balasJugador.push_back({b2Vec2(r, 5), b2Vec2(0, -30)});
        ia.pensar(p, PASO);
        CHECK_TRUE(ia.getEstado() == EstadoIA::Orbitar);
    }
    {
        IAEnemigo ia(TipoEnemigo::Elite, 3);
        Percepcion p;
        p.posicion = b2Vec2(0, 0);
        p.jugadorPosicion = b2Vec2(0, 9);
        p.balasJugador.push_back({b2Vec2(r - 0.05f, 5), b2Vec2(0, -30)});
        ia.pensar(p, PASO);
        CHECK_TRUE(ia.getEstado() == EstadoIA::Esquivar);
    }
}

TEST(IABorde, unaBalaQueYaPasoOLlegaTardeNoSeEsquiva)
{
    IAEnemigo ia(TipoEnemigo::Elite, 3);
    Percepcion p;
    p.posicion = b2Vec2(0, 0);
    p.jugadorPosicion = b2Vec2(0, 9);
    p.balasJugador.push_back({b2Vec2(0, -3), b2Vec2(0, -30)});   // ya pasó (se aleja)
    p.balasJugador.push_back({b2Vec2(0, 40), b2Vec2(0, -30)});   // llega en 1.3 s: todavía no
    ia.pensar(p, PASO);
    CHECK_TRUE(ia.getEstado() == EstadoIA::Orbitar);
}

TEST(IABorde, punteriaSinSolucionApuntaDirecto)
{
    // El blanco se escapa más rápido que la bala: no hay intercepción, apunta derecho.
    double angulo = 99.0;
    bool hay = geo::apuntarConAnticipacion(b2Vec2(0, 0), b2Vec2(0, -10), b2Vec2(0, -50), 11.0, angulo);
    CHECK_FALSE(hay);
    CHECK_NEAR(angulo, 0.0, 1e-9);
    // Blanco encima del tirador: ángulo finito.
    geo::apuntarConAnticipacion(b2Vec2(3, 3), b2Vec2(3, 3), b2Vec2(0, 0), 11.0, angulo);
    CHECK_TRUE(std::isfinite(angulo));
}

TEST(IABorde, angulosEnormesOrotosSeNormalizan)
{
    CHECK_NEAR(geo::envolverAngulo(1e12), std::remainder(1e12, 2.0 * geo::PI), 1e-3);
    CHECK_EQ(geo::envolverAngulo(std::numeric_limits<double>::quiet_NaN()), 0.0);
    CHECK_EQ(geo::envolverAngulo(std::numeric_limits<double>::infinity()), 0.0);
    CHECK_NEAR(geo::envolverAngulo(3.0 * geo::PI), geo::PI, 1e-9);
}

// ---------------------------------------------------------------- partida guardada y récord

TEST(Archivo, idaYVueltaConservaTodo)
{
    DatosPartida d;
    d.sector = 2; d.puntos = 1234; d.vidas = 2; d.enemigosDestruidos = 77; d.nave = 1; d.arma = 1; d.combustible = 42.0;
    DatosPartida leida;
    REQUIRE_TRUE(partida::desdeTexto(partida::aTexto(d), leida));
    CHECK_EQ(leida.sector, 2);
    CHECK_EQ(leida.puntos, 1234);
    CHECK_EQ(leida.vidas, 2);
    CHECK_EQ(leida.enemigosDestruidos, 77);
    CHECK_EQ(leida.nave, 1);
    CHECK_NEAR(leida.combustible, 42.0, 1e-9);
}

TEST(Archivo, vacioOBasuraNoEsUnaPartida)
{
    DatosPartida d;
    CHECK_FALSE(partida::desdeTexto("", d));
    CHECK_FALSE(partida::desdeTexto("\n\n   \n", d));
    CHECK_FALSE(partida::desdeTexto("hola mundo\nsector tres\npuntos 12abc\n\x01\x02\xff", d));
    CHECK_FALSE(partida::desdeTexto("combustible nan\ncombustible inf\n", d));
}

TEST(Archivo, valoresLocosSeCorrigenYLoQueFaltaQuedaPorDefecto)
{
    DatosPartida d;
    REQUIRE_TRUE(partida::desdeTexto("sector 99\r\nvidas -5\r\npuntos 99999999999999\r\nnave 7\r\ncombustible 500\r\n", d));
    CHECK_EQ(d.sector, reglas::SECTOR_MAXIMO);
    CHECK_EQ(d.vidas, 1);
    CHECK_EQ(d.puntos, reglas::PUNTOS_MAXIMOS);
    CHECK_EQ(d.nave, 2);
    CHECK_EQ(d.combustible, reglas::COMBUSTIBLE_MAXIMO);
    CHECK_EQ(d.enemigosDestruidos, 0);   // no estaba: por defecto

    DatosPartida corta;
    REQUIRE_TRUE(partida::desdeTexto("  sector   2  ", corta));   // espacios de más y sin \n final
    CHECK_EQ(corta.sector, 2);
    CHECK_EQ(corta.vidas, reglas::VIDAS_INICIALES);
}

TEST(Archivo, elModeloCorrigeDatosImposiblesAlCargar)
{
    Modelo m(reglas::ANCHO_MUNDO, reglas::LARGO_SECTOR, 3);
    DatosPartida d;
    d.sector = -4; d.puntos = -100; d.vidas = 0; d.nave = 55; d.arma = -2;
    d.combustible = std::numeric_limits<double>::quiet_NaN();
    m.cargarPartida(d);
    CHECK_EQ(m.getSector(), 1);
    CHECK_EQ(m.getPuntos(), 0);
    CHECK_EQ(m.getVidas(), 1);
    CHECK_TRUE(m.getJugador().getNave() == TipoNave::Nivel3);
    CHECK_TRUE(m.getArma() == TipoBala::Plasma);
    CHECK_EQ(m.getCombustible(), reglas::COMBUSTIBLE_MAXIMO);
    CHECK_TRUE(estadoSano(m));
}

TEST(Archivo, recordRotoEsCero)
{
    CHECK_EQ(partida::recordDesdeTexto("1500\n"), 1500);
    CHECK_EQ(partida::recordDesdeTexto(" 1500\r\n"), 1500);
    CHECK_EQ(partida::recordDesdeTexto(""), 0);
    CHECK_EQ(partida::recordDesdeTexto("abc"), 0);
    CHECK_EQ(partida::recordDesdeTexto("-50"), 0);
    CHECK_EQ(partida::recordDesdeTexto("99999999999999999999999"), 0);   // ni entra en long long
    CHECK_EQ(partida::recordDesdeTexto("123456789"), reglas::PUNTOS_MAXIMOS);
    CHECK_EQ(partida::recordDesdeTexto(partida::recordATexto(4321)), 4321);
}
