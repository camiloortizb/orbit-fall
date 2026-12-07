// Tests del Modelo con Tau: sin ventana y sin SFML (solo std + Box2D).
#include <tau/tau.h>
#include <algorithm>
#include <cmath>

// Tau no trae "casi igual" para decimales: |a - b| <= tolerancia.
#ifndef CHECK_NEAR
#define CHECK_NEAR(a, b, tolerancia) CHECK_LE(std::abs(static_cast<double>(a) - static_cast<double>(b)), (tolerancia))
#endif
#include <cmath>
#include "Modelo.h"
#include "Constantes.h"
#include "Geometria.h"
#include "IAEnemigo.h"

TAU_MAIN()

namespace
{
    const double DT = 1.0 / 60.0;

    void avanzar(Modelo & m, double segundos)
    {
        for (double t = 0.0; t < segundos; t += DT)
        {
            m.actualizar(DT);
        }
    }
}

// ---------------------------------------------------------------- estado inicial

TEST(Modelo, arrancaEnSector1ConTodoLleno)
{
    Modelo m(72, 360, 42);
    CHECK_EQ(m.getSector(), 1);
    CHECK_EQ(m.getPuntos(), 0);
    CHECK_EQ(m.getVidas(), reglas::VIDAS_INICIALES);
    CHECK_EQ(m.getCombustible(), reglas::COMBUSTIBLE_MAXIMO);
    CHECK_EQ(m.getCasco(), reglas::CASCO_MAXIMO);
    CHECK_EQ(m.getEscudo(), reglas::ESCUDO_MAXIMO);
    CHECK_FALSE(m.estaPausado());
    CHECK_TRUE(m.getArma() == TipoBala::Laser);
}

TEST(Modelo, dispararCreaUnaBalaYAvisaElEvento)
{
    Modelo m(72, 360, 42);
    m.disparar();
    CHECK_EQ(m.getBalas().size(), 1u);
    REQUIRE_EQ(m.getEventos().size(), 1u);
    CHECK_TRUE(m.getEventos()[0].tipo == TipoEvento::Disparo);
}

TEST(Modelo, noDisparaDosVecesSeguidasPorElEnfriamiento)
{
    Modelo m(72, 360, 42);
    m.disparar();
    m.disparar();
    CHECK_EQ(m.getBalas().size(), 1u);
}

TEST(Modelo, enPausaNoAvanzaNiDispara)
{
    Modelo m(72, 360, 42);
    m.alternarPausa();
    CHECK_TRUE(m.estaPausado());
    m.disparar();
    avanzar(m, 3.0);
    CHECK_EQ(m.getBalas().size(), 0u);
    CHECK_EQ(m.getEnemigos().size(), 0u);
}

TEST(Modelo, conElTiempoLleganOleadas)
{
    Modelo m(72, 360, 42);
    avanzar(m, reglas::PRIMERA_OLEADA + 0.2);
    CHECK_GE(m.getEnemigos().size(), 2u);
}

// ---------------------------------------------------------------- movimiento arcade

TEST(Movimiento, aceleraHaciaLaDireccionSinPasarseDelMaximo)
{
    b2Vec2 v(0.0f, 0.0f);
    for (int i = 0; i < 120; i++)
    {
        v = Player::siguienteVelocidad(v, b2Vec2(1.0f, 0.0f), DT, reglas::VELOCIDAD_MAXIMA);
    }
    CHECK_LT(std::abs(v.x - reglas::VELOCIDAD_MAXIMA), 1e-3);
    CHECK_LT(std::abs(v.y), 1e-6);
}

TEST(Movimiento, llegaALaVelocidadMaximaEnMenosDeUnCuartoDeSegundo)
{
    b2Vec2 v(0.0f, 0.0f);
    for (int i = 0; i < 15; i++)   // 0.25 s
    {
        v = Player::siguienteVelocidad(v, b2Vec2(0.0f, -1.0f), DT, reglas::VELOCIDAD_MAXIMA);
    }
    CHECK_GT(v.Length(), reglas::VELOCIDAD_MAXIMA * 0.99);
}

TEST(Movimiento, alSoltarFrenaRapidoPocoDerrape)
{
    b2Vec2 v(15.0f, 0.0f);
    for (int i = 0; i < 30; i++)   // medio segundo sin tocar nada
    {
        v = Player::siguienteVelocidad(v, b2Vec2(0.0f, 0.0f), DT, reglas::VELOCIDAD_MAXIMA);
    }
    CHECK_LT(v.Length(), 1.0);
}

TEST(Movimiento, laDiagonalNoEsMasRapida)
{
    b2Vec2 v(0.0f, 0.0f);
    for (int i = 0; i < 120; i++)
    {
        v = Player::siguienteVelocidad(v, b2Vec2(1.0f, 1.0f), DT, reglas::VELOCIDAD_MAXIMA);
    }
    CHECK_LT(v.Length(), reglas::VELOCIDAD_MAXIMA + 1e-3);
}

TEST(Modelo, laNaveVaDirectoHaciaArribaSinGirar)
{
    Modelo m(72, 360, 42);
    m.setAparicionesActivas(false);
    double yAntes = m.getJugador().getY();
    double xAntes = m.getJugador().getX();
    for (int i = 0; i < 60; i++)
    {
        m.mover(0.0, -1.0);
        m.actualizar(DT);
    }
    CHECK_LT(m.getJugador().getY(), yAntes - 10.0);
    CHECK_LT(std::abs(m.getJugador().getX() - xAntes), 1e-3);
}

TEST(Modelo, elBordeFrenaYNoHayEnvoltura)
{
    Modelo m(72, 360, 42);
    m.setAparicionesActivas(false);
    for (int i = 0; i < 60 * 6; i++)   // 6 s a la izquierda: chocaría el borde varias veces
    {
        m.mover(-1.0, 0.0);
        m.actualizar(DT);
    }
    CHECK_GE(m.getJugador().getX(), reglas::MARGEN_BORDE - 1e-3);
    CHECK_LT(m.getJugador().getX(), 2.0);   // sigue pegada a la izquierda (no apareció del otro lado)

    for (int i = 0; i < 60 * 3; i++)   // abajo: arranca cerca del borde de abajo
    {
        m.mover(0.0, 1.0);
        m.actualizar(DT);
    }
    CHECK_LE(m.getJugador().getY(), m.getLargo() - reglas::MARGEN_BORDE + 1e-3);
}

TEST(Modelo, elNitroGastaCombustibleYTieneEnfriamiento)
{
    Modelo m(72, 360, 42);
    m.setAparicionesActivas(false);
    m.mover(1.0, 0.0);
    m.nitro();
    double despuesDelPrimero = m.getCombustible();
    CHECK_LT(despuesDelPrimero, reglas::COMBUSTIBLE_MAXIMO - reglas::COSTO_NITRO + 1e-6);
    m.nitro();   // todavía en enfriamiento
    CHECK_EQ(m.getCombustible(), despuesDelPrimero);
    m.actualizar(DT);
    CHECK_GT(m.getJugador().getVelocidad(), reglas::VELOCIDAD_MAXIMA);
}

TEST(Modelo, laNarizMiraAlPuntoApuntado)
{
    Modelo m(72, 360, 42);
    m.setAparicionesActivas(false);
    double x = m.getJugador().getX();
    double y = m.getJugador().getY();
    m.apuntarA(x + 10.0, y);   // a la derecha: ángulo pi/2
    avanzar(m, 0.5);
    CHECK_LT(std::abs(m.getJugador().getAngulo() - geo::PI / 2.0), 1e-3);
}

// ---------------------------------------------------------------- progreso del sector

TEST(Sector, avanzarPorElMapaSubeElProgreso)
{
    Modelo m(72, 360, 42);
    m.setAparicionesActivas(false);
    CHECK_LT(m.getProgresoSector(), 0.01);
    for (int i = 0; i < 120; i++)
    {
        m.mover(0.0, -1.0);
        m.actualizar(DT);
    }
    CHECK_GT(m.getProgresoSector(), 0.05);
}

TEST(Sector, llegarArribaPasaAlSiguienteSector)
{
    Modelo m(72, 60, 42);   // mapa cortito para el test
    m.setAparicionesActivas(false);
    bool huboCambio = false;
    for (int i = 0; i < 60 * 8 && !huboCambio; i++)
    {
        m.mover(0.0, -1.0);
        m.actualizar(DT);
        for (const auto & evento : m.getEventos())
        {
            if (evento.tipo == TipoEvento::CambioSector) huboCambio = true;
        }
        m.limpiarEventos();
    }
    CHECK_TRUE(huboCambio);
    CHECK_EQ(m.getSector(), 2);
    CHECK_LT(m.getProgresoSector(), 0.05);   // arranca el mapa de nuevo
}

TEST(Enemigos, cadaNivelDaPuntosDistintos)
{
    CHECK_LT(reglas::PUNTOS_ENEMIGO[static_cast<int>(TipoEnemigo::Basico)],
             reglas::PUNTOS_ENEMIGO[static_cast<int>(TipoEnemigo::Jefe)]);
    CHECK_LT(reglas::PUNTOS_ENEMIGO[static_cast<int>(TipoEnemigo::Jefe)],
             reglas::PUNTOS_ENEMIGO[static_cast<int>(TipoEnemigo::Elite)]);
}

TEST(Enemigos, unaBalaQueLePegaLoDerribaYSumaPuntos)
{
    Modelo m(72, 360, 42);
    m.setAparicionesActivas(false);
    double x = m.getJugador().getX();
    double y = m.getJugador().getY();
    m.agregarEnemigoParaPrueba(x, y - 6.0, TipoEnemigo::Basico);
    for (int i = 0; i < 120 && !m.getEnemigos().empty(); i++)
    {
        const Enemy & enemigo = *m.getEnemigos().front();
        m.apuntarA(enemigo.getX(), enemigo.getY());   // como con el mouse
        m.disparar();
        m.actualizar(DT);
    }
    CHECK_EQ(m.getPuntos(), reglas::PUNTOS_ENEMIGO[0]);
    CHECK_EQ(m.getBajasEnSector(), 1);
}

TEST(Modelo, elEscudoAbsorbeAntesQueElCasco)
{
    Modelo m(72, 360, 42);
    m.setAparicionesActivas(false);
    double x = m.getJugador().getX();
    double y = m.getJugador().getY();
    m.agregarEnemigoParaPrueba(x, y, TipoEnemigo::Jefe);   // choque inmediato
    m.actualizar(DT);
    CHECK_LT(m.getEscudo(), reglas::ESCUDO_MAXIMO);
    CHECK_EQ(m.getCasco(), reglas::CASCO_MAXIMO);
}

// ---------------------------------------------------------------- IA (determinista)

TEST(IA, punteriaConAnticipacionApuntaAdelanteDelBlanco)
{
    double angulo;
    // Blanco 10 m arriba, moviéndose a la derecha: hay que apuntar un poco a la derecha.
    bool hay = geo::apuntarConAnticipacion(b2Vec2(0, 0), b2Vec2(0, -10), b2Vec2(5, 0), 15.0, angulo);
    CHECK_TRUE(hay);
    CHECK_GT(angulo, 0.1);
    CHECK_LT(angulo, geo::PI / 2.0);
    // Blanco quieto: apunta derecho.
    geo::apuntarConAnticipacion(b2Vec2(0, 0), b2Vec2(0, -10), b2Vec2(0, 0), 15.0, angulo);
    CHECK_LT(std::abs(angulo), 1e-6);
}

TEST(IA, elBasicoSeAcercaYDespuesAmetralla)
{
    IAEnemigo ia(TipoEnemigo::Basico, 7);
    Percepcion p;
    p.posicion = b2Vec2(0, 0);
    p.jugadorPosicion = b2Vec2(0, 30);
    ComandoIA lejos = ia.pensar(p, DT);
    CHECK_TRUE(ia.getEstado() == EstadoIA::Acercarse);
    CHECK_GT(lejos.velocidadDeseada.y, 0.0f);   // va hacia el jugador

    p.jugadorPosicion = b2Vec2(0, 9);
    ia.pensar(p, DT);
    CHECK_TRUE(ia.getEstado() == EstadoIA::Ametrallar);
}

TEST(IA, laMismaSemillaDaElMismoComportamiento)
{
    IAEnemigo a(TipoEnemigo::Basico, 123);
    IAEnemigo b(TipoEnemigo::Basico, 123);
    Percepcion p;
    p.posicion = b2Vec2(3, 2);
    p.jugadorPosicion = b2Vec2(-5, 20);
    for (int i = 0; i < 100; i++)
    {
        ComandoIA ca = a.pensar(p, DT);
        ComandoIA cb = b.pensar(p, DT);
        CHECK_EQ(ca.velocidadDeseada.x, cb.velocidadDeseada.x);
        CHECK_EQ(ca.disparos.size(), cb.disparos.size());
    }
}

TEST(IA, elEliteEsquivaUnaBalaQueLeVaAPegar)
{
    IAEnemigo ia(TipoEnemigo::Elite, 3);
    Percepcion p;
    p.posicion = b2Vec2(0, 0);
    p.jugadorPosicion = b2Vec2(0, 9);
    p.balasJugador.push_back({b2Vec2(0, 5), b2Vec2(0, -30)});   // viene derecho hacia él
    ComandoIA comando = ia.pensar(p, DT);
    CHECK_TRUE(ia.getEstado() == EstadoIA::Esquivar);
    CHECK_TRUE(comando.directo);
    CHECK_GT(std::abs(comando.velocidadDeseada.x), 10.0f);   // se corre de costado
}

TEST(IA, elEliteNoEsquivaUnaBalaQuePasaLejos)
{
    IAEnemigo ia(TipoEnemigo::Elite, 3);
    Percepcion p;
    p.posicion = b2Vec2(0, 0);
    p.jugadorPosicion = b2Vec2(0, 9);
    p.balasJugador.push_back({b2Vec2(6, 5), b2Vec2(0, -30)});
    ia.pensar(p, DT);
    CHECK_TRUE(ia.getEstado() == EstadoIA::Orbitar);
}

TEST(IA, elJefeCambiaDeFaseSegunLaVida)
{
    CHECK_EQ(IAEnemigo::faseJefe(1.0), 1);
    CHECK_EQ(IAEnemigo::faseJefe(0.5), 2);
    CHECK_EQ(IAEnemigo::faseJefe(0.2), 3);
}

TEST(IA, elJefeTiraAbanicoYEnFase2EmbisteEInvoca)
{
    IAEnemigo ia(TipoEnemigo::Jefe, 1);
    Percepcion p;
    p.posicion = b2Vec2(0, 0);
    p.jugadorPosicion = b2Vec2(0, 12);
    p.fraccionVida = 0.5;
    size_t maxBalas = 0;
    bool embistio = false;
    int invocados = 0;
    for (int i = 0; i < 60 * 8; i++)
    {
        ComandoIA c = ia.pensar(p, DT);
        maxBalas = std::max(maxBalas, c.disparos.size());
        invocados += c.invocar;
        if (ia.getEstado() == EstadoIA::Embestir) embistio = true;
    }
    CHECK_EQ(maxBalas, 5u);
    CHECK_TRUE(embistio);
    CHECK_GE(invocados, 2);
}

TEST(IA, laSeparacionAlejaDeUnVecinoPegado)
{
    IAEnemigo ia(TipoEnemigo::Elite, 2);
    Percepcion p;
    p.posicion = b2Vec2(0, 0);
    p.jugadorPosicion = b2Vec2(0, 9);   // a la distancia de órbita: sin corrección radial
    ComandoIA sinVecino = ia.pensar(p, DT);
    IAEnemigo ia2(TipoEnemigo::Elite, 2);
    p.vecinos.push_back(b2Vec2(0.5f, 0.0f));   // vecino pegado a la derecha
    ComandoIA conVecino = ia2.pensar(p, DT);
    CHECK_LT(conVecino.velocidadDeseada.x, sinVecino.velocidadDeseada.x);   // lo empuja a la izquierda
}

TEST(Modelo, guardarYCargarConservaLosDatos)
{
    Modelo m(72, 360, 42);
    DatosPartida datos;
    datos.sector = 2;
    datos.puntos = 1700;
    datos.vidas = 2;
    datos.nave = 1;
    datos.arma = 1;
    m.cargarPartida(datos);
    CHECK_EQ(m.getDatosPartida().sector, 2);
    CHECK_EQ(m.getDatosPartida().puntos, 1700);
    CHECK_EQ(m.getVidas(), 2);
    CHECK_TRUE(m.getJugador().getNave() == TipoNave::Nivel2);
}

// ================================================================ RONDA 2

// ---------------------------------------------------------------- dificultad

TEST(Dificultad, laPrimeraOleadaDaUnRespiroYTraePocos)
{
    Modelo m(72, 480, 5);
    avanzar(m, reglas::PRIMERA_OLEADA - 0.1);
    CHECK_EQ(m.getEnemigos().size(), 0u);
    avanzar(m, 0.2);
    CHECK_EQ(static_cast<int>(m.getEnemigos().size()), reglas::OLEADA_INICIAL[0]);
}

TEST(Dificultad, laRampaSumaUnEnemigoCadaDosOleadasHastaElMaximo)
{
    Modelo m(72, 480, 5);
    m.setAparicionesActivas(true);
    CHECK_EQ(m.enemigosPorOleada(), reglas::OLEADA_INICIAL[0]);
    avanzar(m, reglas::PRIMERA_OLEADA + 0.1 + reglas::INTERVALO_OLEADA[0]);   // 2 oleadas
    CHECK_EQ(m.getOleadasEnSector(), 2);
    CHECK_EQ(m.enemigosPorOleada(), reglas::OLEADA_INICIAL[0] + 1);
    for (int s = 0; s < 3; s++)
    {
        CHECK_LE(reglas::OLEADA_INICIAL[s], reglas::OLEADA_MAXIMA[s]);
        CHECK_LE(reglas::MAXIMO_EN_PANTALLA[s], reglas::MAXIMO_ENEMIGOS);
        if (s > 0)
        {
            CHECK_GE(reglas::MAXIMO_EN_PANTALLA[s], reglas::MAXIMO_EN_PANTALLA[s - 1]);   // cada sector, más difícil
            CHECK_LE(reglas::INTERVALO_OLEADA[s], reglas::INTERVALO_OLEADA[s - 1]);
        }
    }
}

TEST(Dificultad, enElSector1NuncaHayMasQueElTopeEnPantalla)
{
    Modelo m(72, 480, 9);
    int maximoVisto = 0;
    for (int i = 0; i < 60 * 90 && !m.esGameOver(); i++)
    {
        m.actualizar(DT);
        maximoVisto = std::max(maximoVisto, static_cast<int>(m.getEnemigos().size()));
    }
    CHECK_LE(maximoVisto, reglas::MAXIMO_EN_PANTALLA[0]);
    CHECK_GT(maximoVisto, 0);
}

TEST(Dificultad, lasOleadasEntranRepartidasAlrededorYNoAmontonadas)
{
    Modelo m(72, 480, 11);
    m.setAparicionesActivas(false);
    m.mover(0, -1);
    avanzar(m, 8.0);   // al medio del mapa, lejos de los bordes
    m.mover(0, 0);
    avanzar(m, 1.0);
    m.setAparicionesActivas(true);
    double jx = m.getJugador().getX();
    double jy = m.getJugador().getY();
    avanzar(m, reglas::PRIMERA_OLEADA);   // el temporizador ya estaba corriendo: llega al menos una oleada
    REQUIRE_GE(m.getEnemigos().size(), 2u);
    double sx = 0.0, sy = 0.0;
    for (const auto & e : m.getEnemigos())
    {
        double dx = e->getX() - jx, dy = e->getY() - jy;
        double largo = std::sqrt(dx * dx + dy * dy);
        sx += dx / largo;
        sy += dy / largo;
    }
    double n = static_cast<double>(m.getEnemigos().size());
    // Si entraran todos por el mismo lado, el promedio de direcciones daría ~1. Repartidos, da cerca de 0.
    CHECK_LT(std::sqrt(sx * sx + sy * sy) / n, 0.6);
}

TEST(Dificultad, alPerderUnaVidaQuedaInvulnerableUnRatoYDespuesNo)
{
    Modelo m(72, 480, 3);
    m.setAparicionesActivas(false);
    m.herirJugadorParaPrueba(1000.0);
    CHECK_EQ(m.getVidas(), reglas::VIDAS_INICIALES - 1);
    CHECK_TRUE(m.estaInvulnerable());
    avanzar(m, reglas::INVULNERABLE_REAPARICION - 0.1);
    CHECK_TRUE(m.estaInvulnerable());
    m.herirJugadorParaPrueba(1000.0);     // mientras titila, no le pasa nada
    CHECK_EQ(m.getVidas(), reglas::VIDAS_INICIALES - 1);
    avanzar(m, 0.2);
    CHECK_FALSE(m.estaInvulnerable());
}

TEST(Dificultad, lasBalasEnemigasSonMasLentasQueLasTuyas)
{
    CHECK_LT(reglas::VELOCIDAD_BALA_ENEMIGA, reglas::VELOCIDAD_BALA / 2.0);
    Modelo m(72, 480, 3);
    m.setAparicionesActivas(false);
    double x = m.getJugador().getX(), y = m.getJugador().getY();
    m.agregarEnemigoParaPrueba(x, y - 9.0, TipoEnemigo::Basico);
    for (int i = 0; i < 60 * 5; i++)
    {
        m.actualizar(DT);
        for (const auto & b : m.getBalas())
        {
            if (!b->esDelJugador())
            {
                double v = std::sqrt(b->getVelocidadX() * b->getVelocidadX() + b->getVelocidadY() * b->getVelocidadY());
                CHECK_NEAR(v, reglas::VELOCIDAD_BALA_ENEMIGA, 0.01);
                return;
            }
        }
    }
    CHECK_TRUE(false);   // en 5 s tendría que haber disparado
}

namespace
{
    int disparosEnemigosEn(int sector, double segundos)
    {
        Modelo m(72, 480, 21);
        DatosPartida d;
        d.sector = sector;
        m.cargarPartida(d);
        m.setAparicionesActivas(false);
        m.limpiarEventos();
        double x = m.getJugador().getX(), y = m.getJugador().getY();
        m.agregarEnemigoParaPrueba(x, y - 10.0, TipoEnemigo::Basico);
        int disparos = 0;
        for (double t = 0.0; t < segundos; t += DT)
        {
            m.actualizar(DT);
            for (const auto & e : m.getEventos())
                if (e.tipo == TipoEvento::DisparoEnemigo) disparos++;
            m.limpiarEventos();
        }
        return disparos;
    }
}

TEST(Dificultad, enElSector1LosEnemigosDisparanMenosSeguidoQueEnEl3)
{
    CHECK_LT(disparosEnemigosEn(1, 12.0), disparosEnemigosEn(3, 12.0));
}

// ---------------------------------------------------------------- victoria

namespace
{
    // Sube derecho hasta terminar el sector actual (sin enemigos).
    void subirHastaElFinal(Modelo & m)
    {
        int sector = m.getSector();
        for (int i = 0; i < 60 * 60 && m.getSector() == sector && !m.esVictoria(); i++)
        {
            m.mover(0, -1);
            m.actualizar(DT);
        }
    }
}

TEST(Victoria, completarElSector3EsVictoriaConBonoPorVidas)
{
    Modelo m(72, 480, 4);
    DatosPartida d;
    d.sector = 3;
    d.puntos = 1000;
    d.vidas = 2;
    m.cargarPartida(d);
    m.setAparicionesActivas(false);
    subirHastaElFinal(m);
    REQUIRE_TRUE(m.esVictoria());
    CHECK_EQ(m.getPuntos(), 1000 + 2 * reglas::BONO_POR_VIDA);
    bool avisada = false;
    for (const auto & e : m.getEventos())
        if (e.tipo == TipoEvento::Victoria) { avisada = true; CHECK_EQ(e.valor, m.getPuntos()); }
    CHECK_TRUE(avisada);
    // Ganada la partida, el mundo queda quieto: ni se mueve ni dispara ni suma.
    int puntos = m.getPuntos();
    m.disparar();
    avanzar(m, 2.0);
    CHECK_EQ(m.getPuntos(), puntos);
    CHECK_EQ(m.getBalas().size(), 0u);
    CHECK_EQ(m.getSector(), 3);
}

TEST(Victoria, losSectores1y2NoSonVictoria)
{
    Modelo m(72, 480, 4);
    m.setAparicionesActivas(false);
    subirHastaElFinal(m);
    CHECK_EQ(m.getSector(), 2);
    CHECK_FALSE(m.esVictoria());
}

TEST(Victoria, reiniciarDespuesDeGanarVuelveATodoDeCero)
{
    Modelo m(72, 480, 4);
    DatosPartida d;
    d.sector = 3;
    d.nave = 2;
    m.cargarPartida(d);
    m.setAparicionesActivas(false);
    subirHastaElFinal(m);
    REQUIRE_TRUE(m.esVictoria());
    m.reiniciar();
    CHECK_FALSE(m.esVictoria());
    CHECK_EQ(m.getSector(), 1);
    CHECK_EQ(m.getPuntos(), 0);
    CHECK_TRUE(m.getJugador().getNave() == TipoNave::Nivel1);
    CHECK_TRUE(m.getArma() == TipoBala::Laser);
}

// ---------------------------------------------------------------- naves

TEST(Naves, aLos500PuntosPasaANave2ConDobleYMasCasco)
{
    Modelo m(72, 480, 4);
    m.setAparicionesActivas(false);
    m.sumarPuntosParaPrueba(reglas::UMBRAL_NAVE2 - 1);
    CHECK_TRUE(m.getJugador().getNave() == TipoNave::Nivel1);
    m.sumarPuntosParaPrueba(1);
    CHECK_TRUE(m.getJugador().getNave() == TipoNave::Nivel2);
    CHECK_TRUE(m.getArma() == TipoBala::Doble);
    CHECK_EQ(m.getCascoMaximo(), reglas::CASCO_NAVE[1]);
    CHECK_EQ(m.getCasco(), reglas::CASCO_NAVE[1]);   // venía lleno: la diferencia se suma
    m.disparar();
    CHECK_EQ(m.getBalas().size(), 2u);                // el doble tira dos balas
}

TEST(Naves, laNave3PidePuntosYTambienBajas)
{
    Modelo m(72, 480, 4);
    m.setAparicionesActivas(false);
    DatosPartida d;
    d.nave = 1;
    d.puntos = reglas::UMBRAL_NAVE3_PUNTOS + 100;
    d.enemigosDestruidos = reglas::UMBRAL_NAVE3_ENEMIGOS - 1;
    m.cargarPartida(d);
    m.sumarPuntosParaPrueba(0);
    CHECK_TRUE(m.getJugador().getNave() == TipoNave::Nivel2);   // le falta 1 baja
    CHECK_FALSE(m.tieneMisil());
    d.enemigosDestruidos = reglas::UMBRAL_NAVE3_ENEMIGOS;
    m.cargarPartida(d);
    m.sumarPuntosParaPrueba(0);
    CHECK_TRUE(m.getJugador().getNave() == TipoNave::Nivel3);
    CHECK_TRUE(m.getArma() == TipoBala::Plasma);
    CHECK_TRUE(m.tieneMisil());
}

TEST(Naves, cadaNaveEsMasRapidaDisparaMasSeguidoYAguantaMas)
{
    for (int i = 1; i < 3; i++)
    {
        CHECK_GT(reglas::VELOCIDAD_NAVE[i], reglas::VELOCIDAD_NAVE[i - 1]);
        CHECK_LT(reglas::ENFRIAMIENTO_NAVE[i], reglas::ENFRIAMIENTO_NAVE[i - 1]);
        CHECK_GT(reglas::CASCO_NAVE[i], reglas::CASCO_NAVE[i - 1]);
        CHECK_GT(reglas::ARMA_NAVE[i], reglas::ARMA_NAVE[i - 1]);
    }
    Modelo m(72, 480, 4);
    m.setAparicionesActivas(false);
    DatosPartida d;
    d.nave = 2;
    m.cargarPartida(d);
    m.mover(1, 0);
    avanzar(m, 1.0);
    CHECK_NEAR(m.getJugador().getVelocidadX(), reglas::VELOCIDAD_NAVE[2], 0.05);
}

TEST(Naves, elMisilSoloEsDeLaNave3YPersigueAlEnemigo)
{
    Modelo m(72, 480, 4);
    m.setAparicionesActivas(false);
    m.dispararMisil();
    CHECK_EQ(m.getBalas().size(), 0u);   // Nave 1: no tiene misil

    DatosPartida d;
    d.nave = 2;
    m.cargarPartida(d);
    m.setAparicionesActivas(false);
    double x = m.getJugador().getX(), y = m.getJugador().getY();
    m.agregarEnemigoParaPrueba(x + 9.0, y - 7.0, TipoEnemigo::Basico);   // al costado: un tiro derecho no le pega
    m.dispararMisil();
    REQUIRE_EQ(m.getBalas().size(), 1u);
    CHECK_TRUE(m.getBalas()[0]->esMisil());
    m.dispararMisil();
    CHECK_EQ(m.getBalas().size(), 1u);   // enfriamiento
    for (int i = 0; i < 120 && !m.getEnemigos().empty(); i++) m.actualizar(DT);
    CHECK_EQ(m.getEnemigos().size(), 0u);
    CHECK_EQ(m.getBajasEnSector(), 1);
}

// ---------------------------------------------------------------- pickups

TEST(Pickups, elDeCascoReparaSinPasarseDelMaximo)
{
    Modelo m(72, 480, 4);
    m.setAparicionesActivas(false);
    m.herirJugadorParaPrueba(reglas::ESCUDO_MAXIMO + 50.0);   // escudo 0, casco 50
    CHECK_NEAR(m.getCasco(), 50.0, 1e-9);
    m.agregarPickupParaPrueba(m.getJugador().getX(), m.getJugador().getY(), TipoPickup::Casco);
    m.actualizar(DT);
    CHECK_NEAR(m.getCasco(), 50.0 + reglas::PICKUP_CASCO, 1e-9);
    CHECK_EQ(m.getPickups().size(), 0u);
    for (int i = 0; i < 5; i++)
    {
        m.agregarPickupParaPrueba(m.getJugador().getX(), m.getJugador().getY(), TipoPickup::Casco);
        m.actualizar(DT);
    }
    CHECK_EQ(m.getCasco(), m.getCascoMaximo());
}

TEST(Pickups, escudoYCombustible)
{
    Modelo m(72, 480, 4);
    m.setAparicionesActivas(false);
    m.herirJugadorParaPrueba(30.0);
    m.agregarPickupParaPrueba(m.getJugador().getX(), m.getJugador().getY(), TipoPickup::Escudo);
    m.actualizar(DT);
    CHECK_EQ(m.getEscudo(), reglas::ESCUDO_MAXIMO);
    m.nitro();
    avanzar(m, 0.3);
    double antes = m.getCombustible();
    m.agregarPickupParaPrueba(m.getJugador().getX(), m.getJugador().getY(), TipoPickup::Combustible);
    m.actualizar(DT);
    CHECK_GT(m.getCombustible(), antes);
    CHECK_LE(m.getCombustible(), reglas::COMBUSTIBLE_MAXIMO);
}

TEST(Pickups, elDeArmaDaElArmaSiguienteUnRato)
{
    Modelo m(72, 480, 4);
    m.setAparicionesActivas(false);
    m.agregarPickupParaPrueba(m.getJugador().getX(), m.getJugador().getY(), TipoPickup::Arma);
    m.actualizar(DT);
    CHECK_TRUE(m.getArma() == TipoBala::Doble);
    CHECK_GT(m.getArmaExtra01(), 0.9);
    avanzar(m, reglas::DURACION_ARMA_EXTRA + 0.1);
    CHECK_TRUE(m.getArma() == TipoBala::Laser);
}

TEST(Pickups, desaparecenSolosYElImanLosAcerca)
{
    Modelo m(72, 480, 4);
    m.setAparicionesActivas(false);
    double x = m.getJugador().getX(), y = m.getJugador().getY();
    m.agregarPickupParaPrueba(x + 20.0, y - 20.0, TipoPickup::Casco);   // lejos: no lo agarra
    m.agregarPickupParaPrueba(x + reglas::RADIO_IMAN - 0.5, y, TipoPickup::Escudo);   // cerca: viene solo
    m.actualizar(DT);
    REQUIRE_EQ(m.getPickups().size(), 2u);
    CHECK_LT(m.getPickups()[1].x, x + reglas::RADIO_IMAN - 0.5);
    avanzar(m, 1.0);
    CHECK_EQ(m.getPickups().size(), 1u);   // el cercano ya lo juntó
    avanzar(m, reglas::VIDA_PICKUP);
    CHECK_EQ(m.getPickups().size(), 0u);   // el lejano se venció
}

TEST(Pickups, elJefeSiempreSueltaUno)
{
    CHECK_EQ(reglas::PROBABILIDAD_PICKUP[static_cast<int>(TipoEnemigo::Jefe)], 1.0);
}

// ---------------------------------------------------------------- combo

TEST(Combo, bajasSeguidasMultiplicanLosPuntosYSeCortaConElTiempo)
{
    Modelo m(72, 480, 4);
    m.setAparicionesActivas(false);
    double x = m.getJugador().getX(), y = m.getJugador().getY();
    for (int i = 0; i < 5; i++) m.agregarEnemigoParaPrueba(x, y, TipoEnemigo::Basico);   // 5 chocan a la vez
    m.limpiarEventos();
    m.actualizar(DT);
    m.actualizar(DT);
    CHECK_EQ(m.getEnemigos().size(), 0u);
    CHECK_EQ(m.getCombo(), 5);
    CHECK_EQ(m.getMultiplicador(), 2);
    CHECK_EQ(m.getPuntos(), 3 * 10 + 2 * 20);   // las 3 primeras x1, la 4ª y la 5ª x2
    bool aviso = false;
    for (const auto & e : m.getEventos()) if (e.tipo == TipoEvento::Combo && e.valor == 2) aviso = true;
    CHECK_TRUE(aviso);
    avanzar(m, reglas::VENTANA_COMBO + 0.1);
    CHECK_EQ(m.getCombo(), 0);
    CHECK_EQ(m.getMultiplicador(), 1);
}

TEST(Combo, elMultiplicadorTieneTope)
{
    CHECK_EQ(1 + 100 / reglas::BAJAS_POR_MULTIPLICADOR > reglas::MULTIPLICADOR_MAXIMO, true);
    Modelo m(72, 480, 4);
    m.setAparicionesActivas(false);
    double x = m.getJugador().getX(), y = m.getJugador().getY();
    for (int i = 0; i < 14; i++) m.agregarEnemigoParaPrueba(x, y, TipoEnemigo::Basico);
    m.actualizar(DT);
    m.actualizar(DT);
    CHECK_EQ(m.getMultiplicador(), reglas::MULTIPLICADOR_MAXIMO);
}

// ---------------------------------------------------------------- sensación de juego

TEST(Sensacion, unaBalaEmpujaAlEnemigoYLoHaceDestellar)
{
    Modelo m(72, 480, 4);
    m.setAparicionesActivas(false);
    double x = m.getJugador().getX(), y = m.getJugador().getY();
    m.agregarEnemigoParaPrueba(x, y - 7.0, TipoEnemigo::Jefe);   // 30 de vida: aguanta varios tiros
    bool golpeado = false;
    for (int i = 0; i < 60 && !golpeado; i++)
    {
        const Enemy & e = *m.getEnemigos().front();
        m.apuntarA(e.getX(), e.getY());
        m.disparar();
        m.actualizar(DT);
        golpeado = m.getEnemigos().front()->getVida() < reglas::VIDA_ENEMIGO[1];
    }
    REQUIRE_TRUE(golpeado);
    CHECK_GT(m.getEnemigos().front()->getDestello(), 0.0);
    avanzar(m, reglas::DESTELLO_GOLPE + 0.05);
    CHECK_EQ(m.getEnemigos().front()->getDestello(), 0.0);
}

TEST(Sensacion, alRecibirUnGolpeLaNaveSaleDespedida)
{
    Modelo m(72, 480, 4);
    m.setAparicionesActivas(false);
    m.herirJugadorParaPrueba(5.0);   // "viene de arriba": la empuja hacia abajo
    CHECK_GT(m.getJugador().getVelocidadY(), 5.0);
}

TEST(Sensacion, laPunteriaEsSuaveYNoSePasa)
{
    Modelo m(72, 480, 4);
    m.setAparicionesActivas(false);
    double x = m.getJugador().getX(), y = m.getJugador().getY();
    m.apuntarA(x + 10.0, y);   // 90° a la derecha
    m.actualizar(DT);
    double primerPaso = m.getJugador().getAngulo();
    CHECK_GT(primerPaso, 0.0);
    CHECK_LT(primerPaso, geo::PI / 2.0);     // no salta de golpe
    avanzar(m, 0.4);
    CHECK_NEAR(m.getJugador().getAngulo(), geo::PI / 2.0, 0.02);   // y llega rápido
}
