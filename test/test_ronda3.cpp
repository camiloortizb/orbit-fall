// Tests de la ronda 3 (pedido de Camilo): avanzar solo con el sector despejado, salto al hiperespacio,
// armas nuevas desbloqueables (rayo láser, orbe, multibala), puntería precisa y nitro.
// Todo sin ventana (std + Box2D). TAU_MAIN está en test_modelo.cpp.
#include <tau/tau.h>
#include <algorithm>
#include <cmath>

#ifndef CHECK_NEAR
#define CHECK_NEAR(a, b, tolerancia) CHECK_LE(std::abs(static_cast<double>(a) - static_cast<double>(b)), (tolerancia))
#endif
#include "Modelo.h"
#include "Arsenal.h"
#include "Constantes.h"
#include "Geometria.h"

namespace
{
    const double CUADRO = 1.0 / 60.0;

    void correr(Modelo & m, double segundos)
    {
        for (double t = 0.0; t < segundos; t += CUADRO) m.actualizar(CUADRO);
    }

    int contarEventos(const Modelo & m, TipoEvento tipo)
    {
        return static_cast<int>(std::count_if(m.getEventos().begin(), m.getEventos().end(),
                                              [tipo](const EventoModelo & e) { return e.tipo == tipo; }));
    }

    // Sube derecho hasta la salida del sector (o hasta que pase "segundos").
    void subirHastaArriba(Modelo & m, double segundos)
    {
        for (double t = 0.0; t < segundos && !m.llegoALaSalida(); t += CUADRO)
        {
            m.mover(0.0, -1.0);
            m.actualizar(CUADRO);
        }
        m.mover(0.0, 0.0);
    }

    // Mata a todos los enemigos vivos chocándolos contra la nave (un básico muere con el choque).
    void chocarTodos(Modelo & m)
    {
        for (int i = 0; i < 30 && !m.getEnemigos().empty(); i++)
        {
            for (const auto & e : m.getEnemigos())
            {
                e->getCuerpo()->SetTransform(
                    b2Vec2(static_cast<float>(m.getJugador().getX()), static_cast<float>(m.getJugador().getY())), 0.0f);
            }
            m.actualizar(CUADRO);
        }
    }

    double anguloDeVelocidad(const Bullet & b)
    {
        return std::atan2(b.getVelocidadX(), -b.getVelocidadY());
    }

    // Sin oleadas y con estos puntos (desbloquea las armas que correspondan).
    void prepararConPuntos(Modelo & m, int puntos)
    {
        m.setAparicionesActivas(false);
        m.sumarPuntosParaPrueba(puntos);
        m.limpiarEventos();
    }
}

// ================================================================ avanzar de sector

TEST(Avance, llegarArribaConNavesVivasNoPasaDeSectorYAvisaCuantasFaltan)
{
    Modelo m(72, 60, 42);   // mapa cortito
    m.setAparicionesActivas(false);
    double x = m.getJugador().getX();
    m.agregarEnemigoParaPrueba(x + 25.0, 30.0, TipoEnemigo::Jefe);   // un jefe: no muere de un choque
    bool aviso = false;
    for (int i = 0; i < 60 * 8; i++)
    {
        m.mover(0.0, -1.0);
        m.actualizar(CUADRO);
        for (const auto & e : m.getEventos())
            if (e.tipo == TipoEvento::SectorBloqueado) { aviso = true; CHECK_EQ(e.valor, 1); }
        m.limpiarEventos();
    }
    CHECK_TRUE(m.llegoALaSalida());
    CHECK_TRUE(aviso);
    CHECK_EQ(m.getSector(), 1);
    CHECK_FALSE(m.estaEnSalto());
    CHECK_EQ(m.getNavesRestantes(), 1);
}

TEST(Avance, alDerribarLaUltimaNaveArribaSaltaAlSectorSiguiente)
{
    Modelo m(72, 60, 42);
    m.setAparicionesActivas(false);
    m.agregarEnemigoParaPrueba(m.getJugador().getX() + 20.0, 40.0, TipoEnemigo::Basico);
    subirHastaArriba(m, 8.0);
    REQUIRE_TRUE(m.llegoALaSalida());
    CHECK_EQ(m.getSector(), 1);
    chocarTodos(m);   // el básico muere al chocar
    CHECK_EQ(m.getNavesRestantes(), 0);
    CHECK_TRUE(m.estaEnSalto() || m.getSector() == 2);
    correr(m, reglas::DURACION_SALTO + 0.1);
    CHECK_EQ(m.getSector(), 2);
}

TEST(Avance, conOleadasHayQueDerribarElCupoEnteroYNuncaSalenDeMas)
{
    Modelo m(reglas::ANCHO_MUNDO, reglas::LARGO_SECTOR, 7);
    CHECK_EQ(m.getNavesRestantes(), reglas::BAJAS_POR_SECTOR);
    CHECK_EQ(m.getNavesDelSector(), reglas::BAJAS_POR_SECTOR);
    // Bot simple: apunta al más cercano y dispara (en el sector 1 no hay jefe, no hay invocaciones).
    bool invarianteOk = true;
    bool paso = false;
    for (int c = 0; c < 60 * 60 * 6 && !m.esGameOver(); c++)
    {
        const Enemy * cercano = nullptr;
        double mejor = 1e18;
        for (const auto & e : m.getEnemigos())
        {
            double dx = e->getX() - m.getJugador().getX(), dy = e->getY() - m.getJugador().getY();
            if (dx * dx + dy * dy < mejor) { mejor = dx * dx + dy * dy; cercano = e.get(); }
        }
        if (cercano != nullptr) m.apuntarA(cercano->getX(), cercano->getY());
        m.mover(std::sin(c * 0.02), 0.0);
        m.disparar();
        m.actualizar(CUADRO);
        m.limpiarEventos();
        if (m.getSector() != 1 || m.estaEnSalto()) { paso = true; break; }
        int vivos = static_cast<int>(m.getEnemigos().size());
        if (vivos + m.getBajasEnSector() > reglas::BAJAS_POR_SECTOR) invarianteOk = false;
        if (m.getNavesRestantes() != reglas::BAJAS_POR_SECTOR - m.getBajasEnSector()) invarianteOk = false;
    }
    CHECK_TRUE(invarianteOk);
    REQUIRE_TRUE(paso);   // derribó las 25 y recién ahí pasó
    CHECK_EQ(m.getBajasEnSector(), reglas::BAJAS_POR_SECTOR);
}

TEST(Avance, losEnemigosNoPuedenQuedarFueraDelMapa)
{
    Modelo m(72, 480, 3);
    m.setAparicionesActivas(false);
    m.agregarEnemigoParaPrueba(-15.0, 470.0, TipoEnemigo::Basico);
    m.agregarEnemigoParaPrueba(90.0, 470.0, TipoEnemigo::Elite);
    m.actualizar(CUADRO);
    for (const auto & e : m.getEnemigos())
    {
        CHECK_GE(e->getX(), 1.0 - 1e-3);
        CHECK_LE(e->getX(), m.getAncho() - 1.0 + 1e-3);
    }
}

// ================================================================ salto al hiperespacio

TEST(Salto, completarElSectorEmpiezaUnSaltoQueBloqueaLosControlesYTerminaEnElSectorNuevo)
{
    Modelo m(72, 60, 42);
    m.setAparicionesActivas(false);
    bool empezo = false;
    for (int i = 0; i < 60 * 8 && !empezo; i++)
    {
        m.mover(0.0, -1.0);
        m.actualizar(CUADRO);
        for (const auto & e : m.getEventos())
            if (e.tipo == TipoEvento::SaltoHiperespacio) { empezo = true; CHECK_EQ(e.valor, 2); }
        m.limpiarEventos();
    }
    REQUIRE_TRUE(empezo);
    CHECK_TRUE(m.estaEnSalto());
    CHECK_EQ(m.getSector(), 1);              // todavía viajando
    CHECK_LT(m.getSalto01(), 0.1);
    m.disparar();
    m.nitro();
    CHECK_EQ(m.getBalas().size(), 0u);       // durante el salto no se dispara
    CHECK_FALSE(m.getJugador().enNitro());
    correr(m, reglas::DURACION_SALTO / 2.0);
    CHECK_GT(m.getSalto01(), 0.4);
    CHECK_LT(m.getSalto01(), 0.6);
    CHECK_EQ(m.getSector(), 1);
    m.limpiarEventos();
    correr(m, reglas::DURACION_SALTO / 2.0 + 0.05);
    CHECK_FALSE(m.estaEnSalto());
    CHECK_EQ(m.getSector(), 2);
    CHECK_EQ(contarEventos(m, TipoEvento::CambioSector), 1);
    CHECK_EQ(m.getSalto01(), 0.0);
}

TEST(Salto, elSector3TerminaEnVictoriaSinSalto)
{
    Modelo m(72, 60, 4);
    DatosPartida d;
    d.sector = 3;
    m.cargarPartida(d);
    m.setAparicionesActivas(false);
    subirHastaArriba(m, 8.0);
    m.actualizar(CUADRO);
    CHECK_TRUE(m.esVictoria());
    CHECK_FALSE(m.estaEnSalto());
}

TEST(Salto, laPausaCongelaElSalto)
{
    Modelo m(72, 60, 42);
    m.setAparicionesActivas(false);
    for (int i = 0; i < 60 * 8 && !m.estaEnSalto(); i++) { m.mover(0.0, -1.0); m.actualizar(CUADRO); }
    REQUIRE_TRUE(m.estaEnSalto());
    double antes = m.getSalto01();
    m.alternarPausa();
    correr(m, 3.0);
    CHECK_EQ(m.getSalto01(), antes);
    CHECK_EQ(m.getSector(), 1);
}

// ================================================================ armas nuevas

TEST(Armas, losUmbralesSuben)
{
    CHECK_EQ(reglas::PUNTOS_ARMA[0], 0);
    for (int i = 1; i < CANTIDAD_ARMAS; i++)
    {
        CHECK_GT(reglas::PUNTOS_ARMA[i], reglas::PUNTOS_ARMA[i - 1]);
        CHECK_NE(reglas::PUNTOS_ARMA[i], reglas::UMBRAL_NAVE2);        // cada premio llega por separado
        CHECK_NE(reglas::PUNTOS_ARMA[i], reglas::UMBRAL_NAVE3_PUNTOS);
    }
}

TEST(Armas, seDesbloqueanPorPuntosAcumuladosYAvisanUnaSolaVez)
{
    Modelo m(72, 480, 8);
    m.setAparicionesActivas(false);
    CHECK_TRUE(m.getArsenal().estaDesbloqueada(TipoArma::Canon));
    CHECK_FALSE(m.getArsenal().estaDesbloqueada(TipoArma::Rayo));
    CHECK_EQ(m.getArsenal().getProximoUmbral(), reglas::PUNTOS_ARMA[1]);
    m.seleccionarArma(TipoArma::Rayo);   // bloqueada: no cambia
    CHECK_TRUE(m.getArmaSeleccionada() == TipoArma::Canon);

    m.sumarPuntosParaPrueba(reglas::PUNTOS_ARMA[1] - 1);
    CHECK_FALSE(m.getArsenal().estaDesbloqueada(TipoArma::Rayo));
    m.limpiarEventos();
    m.sumarPuntosParaPrueba(1);
    CHECK_TRUE(m.getArsenal().estaDesbloqueada(TipoArma::Rayo));
    REQUIRE_EQ(contarEventos(m, TipoEvento::ArmaDesbloqueada), 1);
    m.limpiarEventos();
    m.sumarPuntosParaPrueba(0);
    CHECK_EQ(contarEventos(m, TipoEvento::ArmaDesbloqueada), 0);   // no se repite

    // De un saque (por ejemplo un jefe con combo) se pueden desbloquear dos.
    m.sumarPuntosParaPrueba(reglas::PUNTOS_ARMA[3]);
    CHECK_EQ(contarEventos(m, TipoEvento::ArmaDesbloqueada), 2);
    CHECK_TRUE(m.getArsenal().estaDesbloqueada(TipoArma::Multibala));
    CHECK_EQ(m.getArsenal().getProximoUmbral(), -1);
}

TEST(Armas, cargarPartidaDesbloqueaSinCartelYReiniciarLasBloquea)
{
    Modelo m(72, 480, 8);
    DatosPartida d;
    d.puntos = reglas::PUNTOS_ARMA[2];
    d.nave = 1;
    m.cargarPartida(d);
    m.setAparicionesActivas(false);
    m.limpiarEventos();
    m.actualizar(CUADRO);
    CHECK_EQ(contarEventos(m, TipoEvento::ArmaDesbloqueada), 0);
    CHECK_TRUE(m.getArsenal().estaDesbloqueada(TipoArma::Orbe));
    CHECK_FALSE(m.getArsenal().estaDesbloqueada(TipoArma::Multibala));
    m.seleccionarArma(TipoArma::Orbe);
    m.reiniciar();
    CHECK_TRUE(m.getArmaSeleccionada() == TipoArma::Canon);
    CHECK_FALSE(m.getArsenal().estaDesbloqueada(TipoArma::Rayo));
}

TEST(Armas, siguienteYAnteriorSoloRecorrenLasDesbloqueadas)
{
    Arsenal a;
    a.siguiente();
    CHECK_TRUE(a.getSeleccionada() == TipoArma::Canon);   // solo hay una
    a.actualizarDesbloqueos(reglas::PUNTOS_ARMA[2]);      // cañón, rayo, orbe
    a.siguiente();
    CHECK_TRUE(a.getSeleccionada() == TipoArma::Rayo);
    a.siguiente();
    CHECK_TRUE(a.getSeleccionada() == TipoArma::Orbe);
    a.siguiente();
    CHECK_TRUE(a.getSeleccionada() == TipoArma::Canon);   // da la vuelta sin pasar por multibala
    a.anterior();
    CHECK_TRUE(a.getSeleccionada() == TipoArma::Orbe);
    CHECK_FALSE(a.seleccionar(TipoArma::Multibala));
    CHECK_TRUE(a.seleccionar(TipoArma::Rayo));
    CHECK_FALSE(a.seleccionar(static_cast<TipoArma>(9)));  // valor loco: nada
    CHECK_TRUE(a.getSeleccionada() == TipoArma::Rayo);
}

TEST(Armas, cambiarDeArmaAvisa)
{
    Modelo m(72, 480, 8);
    prepararConPuntos(m, reglas::PUNTOS_ARMA[3]);
    m.seleccionarArma(TipoArma::Multibala);
    REQUIRE_EQ(contarEventos(m, TipoEvento::CambioArma), 1);
    CHECK_EQ(m.getEventos().back().valor, static_cast<int>(TipoArma::Multibala));
    m.limpiarEventos();
    m.seleccionarArma(TipoArma::Multibala);   // la misma: no avisa
    CHECK_EQ(contarEventos(m, TipoEvento::CambioArma), 0);
}

TEST(Armas, elRayoLePegaATodosLosDeLaLineaYNoALosDeCostado)
{
    Modelo m(72, 480, 8);
    prepararConPuntos(m, reglas::PUNTOS_ARMA[1]);
    m.seleccionarArma(TipoArma::Rayo);
    double x = m.getJugador().getX(), y = m.getJugador().getY();
    m.agregarEnemigoParaPrueba(x, y - 5.0, TipoEnemigo::Jefe);
    m.agregarEnemigoParaPrueba(x, y - 10.0, TipoEnemigo::Jefe);
    m.agregarEnemigoParaPrueba(x, y - 15.0, TipoEnemigo::Jefe);
    m.agregarEnemigoParaPrueba(x + 6.0, y - 10.0, TipoEnemigo::Jefe);   // de costado
    m.agregarEnemigoParaPrueba(x, y - reglas::ALCANCE_RAYO - 4.0, TipoEnemigo::Jefe);   // fuera de alcance
    m.apuntarA(x, y - 30.0);
    m.disparar();
    const auto & e = m.getEnemigos();
    int vidaLlena = reglas::VIDA_ENEMIGO[1];
    CHECK_EQ(e[0]->getVida(), vidaLlena - reglas::DANIO_RAYO);
    CHECK_EQ(e[1]->getVida(), vidaLlena - reglas::DANIO_RAYO);
    CHECK_EQ(e[2]->getVida(), vidaLlena - reglas::DANIO_RAYO);
    CHECK_EQ(e[3]->getVida(), vidaLlena);
    CHECK_EQ(e[4]->getVida(), vidaLlena);
    RayoLaser rayo = m.getRayo();
    CHECK_TRUE(rayo.activo);
    CHECK_NEAR(std::hypot(rayo.x1 - rayo.x0, rayo.y1 - rayo.y0), reglas::ALCANCE_RAYO, 1e-6);
    CHECK_EQ(contarEventos(m, TipoEvento::Disparo), 1);
    CHECK_EQ(m.getBalas().size(), 0u);   // es instantáneo: no crea balas
}

TEST(Armas, elRayoRespetaSuCadenciaYSeApagaAlSoltar)
{
    Modelo m(72, 480, 8);
    prepararConPuntos(m, reglas::PUNTOS_ARMA[1]);
    m.seleccionarArma(TipoArma::Rayo);
    double x = m.getJugador().getX(), y = m.getJugador().getY();
    m.agregarEnemigoParaPrueba(x, y - 8.0, TipoEnemigo::Jefe);
    m.apuntarA(x, y - 30.0);
    m.disparar();
    m.disparar();   // mismo cuadro: no vuelve a pegar
    CHECK_EQ(m.getEnemigos()[0]->getVida(), reglas::VIDA_ENEMIGO[1] - 1);
    // Mantener 1 s: pega ≈ 1 / ENFRIAMIENTO_RAYO veces.
    int antes = m.getEnemigos()[0]->getVida();
    for (int i = 0; i < 60; i++)
    {
        m.getEnemigos()[0]->getCuerpo()->SetTransform(b2Vec2(static_cast<float>(x), static_cast<float>(y - 8.0)), 0.0f);
        m.apuntarA(x, y - 30.0);
        m.disparar();
        m.actualizar(CUADRO);
    }
    int pulsos = antes - m.getEnemigos()[0]->getVida();
    CHECK_GE(pulsos, static_cast<int>(1.0 / reglas::ENFRIAMIENTO_RAYO) - 1);
    CHECK_LE(pulsos, static_cast<int>(1.0 / reglas::ENFRIAMIENTO_RAYO) + 1);
    correr(m, reglas::RAYO_VISIBLE + 0.05);   // soltaste el clic
    CHECK_FALSE(m.getRayo().activo);
}

TEST(Armas, elOrbeEsLentoGrandeYAtraviesaVariosEnemigos)
{
    CHECK_LT(reglas::VELOCIDAD_ORBE, reglas::VELOCIDAD_BALA);
    CHECK_GT(reglas::RADIO_ORBE, reglas::RADIO_BALA * 2.0);
    Modelo m(72, 480, 8);
    prepararConPuntos(m, reglas::PUNTOS_ARMA[2]);
    m.seleccionarArma(TipoArma::Orbe);
    double x = m.getJugador().getX(), y = m.getJugador().getY();
    for (int i = 0; i < 3; i++) m.agregarEnemigoParaPrueba(x, y - 5.0 - 3.0 * i, TipoEnemigo::Basico);
    m.apuntarA(x, y - 30.0);
    m.disparar();
    REQUIRE_EQ(m.getBalas().size(), 1u);
    const Bullet & orbe = *m.getBalas()[0];
    CHECK_TRUE(orbe.getTipo() == TipoBala::Orbe);
    CHECK_TRUE(orbe.esPerforante());
    CHECK_NEAR(std::hypot(orbe.getVelocidadX(), orbe.getVelocidadY()), reglas::VELOCIDAD_ORBE, 1e-3);
    m.disparar();
    CHECK_EQ(m.getBalas().size(), 1u);   // enfriamiento del orbe
    for (int i = 0; i < 90 && !m.getEnemigos().empty(); i++)
    {
        // Los dejamos quietos en fila (la IA los separaría): se prueba que el orbe atraviesa.
        for (size_t k = 0; k < m.getEnemigos().size(); k++)
        {
            const auto & e = m.getEnemigos()[k];
            e->getCuerpo()->SetTransform(b2Vec2(static_cast<float>(x), static_cast<float>(e->getY())), 0.0f);
            e->getCuerpo()->SetLinearVelocity(b2Vec2(0.0f, 0.0f));
        }
        m.actualizar(CUADRO);
    }
    CHECK_EQ(m.getBajasEnSector(), 3);   // un solo orbe los derribó a los tres
    CHECK_EQ(m.getBalas().size(), 1u);   // y sigue de largo (le quedan golpes)
}

TEST(Armas, laMultibalaTiraUnAbanicoQueLimpiaUnGrupo)
{
    Modelo m(72, 480, 8);
    prepararConPuntos(m, reglas::PUNTOS_ARMA[3]);
    m.seleccionarArma(TipoArma::Multibala);
    double x = m.getJugador().getX(), y = m.getJugador().getY();
    m.apuntarA(x, y - 30.0);
    m.disparar();
    REQUIRE_EQ(static_cast<int>(m.getBalas().size()), reglas::BALAS_MULTIBALA);
    double minimo = 1e9, maximo = -1e9;
    for (const auto & b : m.getBalas())
    {
        double a = geo::envolverAngulo(anguloDeVelocidad(*b));
        minimo = std::min(minimo, a);
        maximo = std::max(maximo, a);
    }
    CHECK_NEAR(maximo - minimo, reglas::ABANICO_MULTIBALA, 1e-3);
    CHECK_NEAR((maximo + minimo) / 2.0, 0.0, 1e-3);   // centrado en la mira

    // Un grupo de 5 básicos en arco, a 6 m: un par de disparos los limpia.
    Modelo g(72, 480, 8);
    prepararConPuntos(g, reglas::PUNTOS_ARMA[3]);
    g.seleccionarArma(TipoArma::Multibala);
    x = g.getJugador().getX();
    y = g.getJugador().getY();
    for (int i = -2; i <= 2; i++)
        g.agregarEnemigoParaPrueba(x + std::sin(i * 0.2) * 6.0, y - std::cos(i * 0.2) * 6.0, TipoEnemigo::Basico);
    for (int i = 0; i < 60 && !g.getEnemigos().empty(); i++)
    {
        g.apuntarA(x, y - 30.0);
        g.disparar();
        g.actualizar(CUADRO);
    }
    CHECK_EQ(g.getBajasEnSector(), 5);
}

TEST(Armas, cadaArmaTieneSuCadencia)
{
    CHECK_EQ(Arsenal::enfriamientoDe(TipoArma::Canon, 0.16), 0.16);
    CHECK_EQ(Arsenal::enfriamientoDe(TipoArma::Rayo, 0.16), reglas::ENFRIAMIENTO_RAYO);
    CHECK_EQ(Arsenal::enfriamientoDe(TipoArma::Orbe, 0.16), reglas::ENFRIAMIENTO_ORBE);
    CHECK_EQ(Arsenal::enfriamientoDe(TipoArma::Multibala, 0.16), reglas::ENFRIAMIENTO_MULTIBALA);
    // Las fuertes disparan más lento que el cañón.
    CHECK_GT(reglas::ENFRIAMIENTO_ORBE, reglas::ENFRIAMIENTO_NAVE[0]);
    CHECK_GT(reglas::ENFRIAMIENTO_MULTIBALA, reglas::ENFRIAMIENTO_NAVE[0]);

    Modelo m(72, 480, 8);
    prepararConPuntos(m, reglas::PUNTOS_ARMA[3]);
    m.seleccionarArma(TipoArma::Multibala);
    m.disparar();
    CHECK_LT(m.getArmaLista01(), 0.05);
    correr(m, reglas::ENFRIAMIENTO_MULTIBALA * 0.5);
    m.disparar();
    CHECK_EQ(static_cast<int>(m.getBalas().size()), reglas::BALAS_MULTIBALA);   // todavía no
    CHECK_GT(m.getArmaLista01(), 0.3);
    correr(m, reglas::ENFRIAMIENTO_MULTIBALA * 0.5 + 0.05);
    CHECK_EQ(m.getArmaLista01(), 1.0);
    m.disparar();
    CHECK_EQ(static_cast<int>(m.getBalas().size()), 2 * reglas::BALAS_MULTIBALA);
}

TEST(Armas, distanciaASegmento)
{
    CHECK_NEAR(geo::distanciaASegmento(0, 5, 0, 0, 0, 10), 0.0, 1e-12);    // encima
    CHECK_NEAR(geo::distanciaASegmento(3, 5, 0, 0, 0, 10), 3.0, 1e-12);    // de costado
    CHECK_NEAR(geo::distanciaASegmento(0, 14, 0, 0, 0, 10), 4.0, 1e-12);   // pasado el final
    CHECK_NEAR(geo::distanciaASegmento(3, 4, 0, 0, 0, 0), 5.0, 1e-12);     // segmento de largo 0
}

// ================================================================ puntería precisa

TEST(Punteria, laBalaSaleDeLaPuntaExactoHaciaLaMira)
{
    Modelo m(72, 480, 5);
    m.setAparicionesActivas(false);
    double x = m.getJugador().getX(), y = m.getJugador().getY();
    double mx = x + 8.0, my = y - 3.0;
    m.apuntarA(mx, my);
    m.disparar();   // la nariz todavía no giró (el giro es suave), pero el tiro va igual a la mira
    REQUIRE_EQ(m.getBalas().size(), 1u);
    const Bullet & b = *m.getBalas()[0];
    double esperado = std::atan2(mx - m.getJugador().getPuntaX(), -(my - m.getJugador().getPuntaY()));
    CHECK_NEAR(anguloDeVelocidad(b), esperado, 1e-4);
    CHECK_NEAR(b.getX(), m.getJugador().getPuntaX(), 1e-4);
    CHECK_NEAR(b.getY(), m.getJugador().getPuntaY(), 1e-4);
}

TEST(Punteria, sinMouseDisparaHaciaDondeMiraLaNariz)
{
    Modelo m(72, 480, 5);
    m.setAparicionesActivas(false);
    double x = m.getJugador().getX(), y = m.getJugador().getY();
    m.apuntarA(x + 8.0, y);
    m.apuntarSegunMovimiento();   // dejó el mouse: manda la nariz
    m.disparar();
    REQUIRE_EQ(m.getBalas().size(), 1u);
    CHECK_NEAR(anguloDeVelocidad(*m.getBalas()[0]), m.getJugador().getAngulo(), 1e-4);
}

TEST(Punteria, mantenerElClicDisparaSeguidoRespetandoLaCadencia)
{
    Modelo m(72, 480, 5);
    m.setAparicionesActivas(false);
    int disparos = 0;
    for (int i = 0; i < 60; i++)   // 1 s con el clic apretado
    {
        m.apuntarA(m.getJugador().getX(), 0.0);
        m.disparar();
        disparos += contarEventos(m, TipoEvento::Disparo);
        m.limpiarEventos();
        m.actualizar(CUADRO);
    }
    int esperados = static_cast<int>(std::ceil(1.0 / reglas::ENFRIAMIENTO_NAVE[0]));
    CHECK_GE(disparos, esperados - 1);
    CHECK_LE(disparos, esperados + 1);
}

// ================================================================ nitro

TEST(Nitro, duraMasYDaUnSaltoDeVelocidadDeVerdad)
{
    CHECK_GE(reglas::DURACION_NITRO, 1.5);
    CHECK_GE(reglas::FACTOR_NITRO, 2.0);
    Modelo m(72, 480, 6);
    m.setAparicionesActivas(false);
    m.mover(1.0, 0.0);
    correr(m, 0.5);
    double normal = m.getJugador().getVelocidad();
    m.nitro();
    m.actualizar(CUADRO);
    CHECK_TRUE(m.getJugador().enNitro());
    CHECK_GT(m.getJugador().getVelocidad(), normal * 2.0);   // el salto se siente ya
    m.mover(0.0, -1.0);
    correr(m, reglas::DURACION_NITRO - 0.2);
    CHECK_TRUE(m.getJugador().enNitro());   // sigue empujando
    CHECK_NEAR(m.getJugador().getVelocidad(), reglas::VELOCIDAD_NAVE[0] * reglas::FACTOR_NITRO, 0.5);
    CHECK_GT(m.getJugador().getNitroRestante01(), 0.0);
    correr(m, 0.3);
    CHECK_FALSE(m.getJugador().enNitro());
    correr(m, 1.0);
    CHECK_LE(m.getJugador().getVelocidad(), reglas::VELOCIDAD_NAVE[0] + 0.01);   // vuelve a la normal
}

TEST(Nitro, tieneRecargaYLaBarraLoMuestra)
{
    Modelo m(72, 480, 6);
    m.setAparicionesActivas(false);
    CHECK_EQ(m.getJugador().getNitroListo(), 1.0);
    m.mover(1.0, 0.0);
    m.nitro();
    CHECK_EQ(m.getJugador().getNitroListo(), 0.0);
    correr(m, reglas::DURACION_NITRO + 0.05);
    CHECK_FALSE(m.getJugador().enNitro());
    double combustible = m.getCombustible();
    m.limpiarEventos();
    m.nitro();   // recargando
    CHECK_EQ(contarEventos(m, TipoEvento::Nitro), 0);
    CHECK_NEAR(m.getCombustible(), combustible, 1e-9);
    correr(m, reglas::RECARGA_NITRO / 2.0);
    CHECK_NEAR(m.getJugador().getNitroListo(), 0.5, 0.05);
    correr(m, reglas::RECARGA_NITRO / 2.0 + 0.05);
    CHECK_EQ(m.getJugador().getNitroListo(), 1.0);
    combustible = m.getCombustible();
    m.nitro();
    CHECK_EQ(contarEventos(m, TipoEvento::Nitro), 1);
    CHECK_NEAR(m.getCombustible(), combustible - reglas::COSTO_NITRO, 1e-9);
}

TEST(Nitro, sinCombustibleNoArranca)
{
    Modelo m(reglas::ANCHO_MUNDO, reglas::LARGO_SECTOR, 3);
    m.setAparicionesActivas(false);
    for (int c = 0; c < 60 * 75; c++) { m.mover(c % 240 < 120 ? 1 : -1, 0); m.actualizar(CUADRO); }
    REQUIRE_LT(m.getCombustible(), reglas::COSTO_NITRO);
    m.nitro();
    CHECK_FALSE(m.getJugador().enNitro());
}
