#include "Modelo.h"
#include "Constantes.h"
#include "Geometria.h"
#include "Partida.h"
#include <algorithm>
#include <cmath>

// ---------------------------------------------------------------- choques

void ListenerContactos::BeginContact(b2Contact * contacto)
{
    Entidad * a = Entidad::desdeCuerpo(contacto->GetFixtureA()->GetBody());
    Entidad * b = Entidad::desdeCuerpo(contacto->GetFixtureB()->GetBody());
    if (a != nullptr && b != nullptr)
    {
        choques.push_back({a, b});
    }
}

// ---------------------------------------------------------------- armado

Modelo::Modelo(double anchoMetros, double largoMetros, unsigned int semilla)
    : ancho(anchoMetros),
      largo(largoMetros),
      mundo(b2Vec2(0.0f, 0.0f)),   // espacio: sin gravedad
      vidas(reglas::VIDAS_INICIALES),
      proximoJefe(reglas::PUNTOS_ENTRE_JEFES),
      combustible(reglas::COMBUSTIBLE_MAXIMO),
      casco(reglas::CASCO_MAXIMO),
      escudo(reglas::ESCUDO_MAXIMO),
      azar(semilla != 0 ? semilla : std::random_device{}())
{
    mundo.SetContactListener(&listener);
    jugador = std::make_unique<Player>(mundo, xInicial(), yInicial());
}

double Modelo::xInicial() const { return ancho / 2.0; }
double Modelo::yInicial() const { return largo - 8.0; }

void Modelo::reiniciar()
{
    for (auto & enemigo : enemigos) mundo.DestroyBody(enemigo->getCuerpo());
    for (auto & bala : balas) mundo.DestroyBody(bala->getCuerpo());
    enemigos.clear();
    balas.clear();
    pickups.clear();
    eventos.clear();
    listener.choques.clear();

    sector = 1;
    puntos = 0;
    vidas = reglas::VIDAS_INICIALES;
    enemigosDestruidos = 0;
    bajasEnSector = 0;
    proximoJefe = reglas::PUNTOS_ENTRE_JEFES;
    combustible = reglas::COMBUSTIBLE_MAXIMO;
    casco = reglas::CASCO_MAXIMO;
    escudo = reglas::ESCUDO_MAXIMO;
    invulnerable = 0.0;
    pausado = false;
    gameOver = false;
    victoria = false;
    arma = TipoBala::Laser;
    enfriamientoDisparo = 0.0;
    enfriamientoMisil = 0.0;
    armaExtra = 0.0;
    tiempoOleada = reglas::PRIMERA_OLEADA;
    oleadasEnSector = 0;
    anguloOleada = 0.0;
    combo = 0;
    tiempoCombo = 0.0;
    tiempoSinDanio = 0.0;
    enfriamientoTotal = reglas::ENFRIAMIENTO_DISPARO;
    arsenal.reiniciar();
    generadosEnSector = 0;
    saltoRestante = 0.0;
    avisoBloqueo = false;
    rayoVisible = 0.0;
    hayMira = false;
    jugador->evolucionar(TipoNave::Nivel1);
    jugador->reaparecer(xInicial(), yInicial());
}

void Modelo::cargarPartida(const DatosPartida & datosLeidos)
{
    DatosPartida datos = partida::corregir(datosLeidos);   // valores locos de un archivo tocado a mano
    reiniciar();
    puntos = datos.puntos;
    vidas = datos.vidas;
    enemigosDestruidos = datos.enemigosDestruidos;
    jugador->evolucionar(static_cast<TipoNave>(datos.nave));
    arma = jugador->getArmaBase();   // el arma sale de la nave (el dato "arma" queda por compatibilidad)
    casco = jugador->getCascoMaximo();
    proximoJefe = (puntos / reglas::PUNTOS_ENTRE_JEFES + 1) * reglas::PUNTOS_ENTRE_JEFES;
    empezarSector(datos.sector);
    combustible = datos.combustible;
    arsenal.sincronizar(puntos);   // las armas ya ganadas vienen desbloqueadas (sin cartel)
}

void Modelo::setAparicionesActivas(bool activas)
{
    aparicionesActivas = activas;
}

void Modelo::agregarEnemigoParaPrueba(double x, double y, TipoEnemigo tipo)
{
    agregarEnemigo(x, y, tipo);
}

void Modelo::agregarPickupParaPrueba(double x, double y, TipoPickup tipo)
{
    Pickup pickup;
    pickup.tipo = tipo;
    pickup.x = x;
    pickup.y = y;
    pickup.vida = reglas::VIDA_PICKUP;
    pickups.push_back(pickup);
}

void Modelo::herirJugadorParaPrueba(double danio)
{
    danarJugador(danio, jugador->getX(), jugador->getY() - 1.0);
}

void Modelo::sumarPuntosParaPrueba(long long cantidad)
{
    sumarPuntos(cantidad);
    revisarProgreso();
}

// ---------------------------------------------------------------- órdenes

void Modelo::mover(double dx, double dy)
{
    if (!puedeActuar())
    {
        jugador->setDireccion(0.0, 0.0);
        return;
    }
    jugador->setDireccion(dx, dy);
}

void Modelo::apuntarA(double x, double y)
{
    if (!std::isfinite(x) || !std::isfinite(y))
    {
        return;
    }
    hayMira = true;   // desde ahora los disparos van exacto hacia la mira
    miraX = x;
    miraY = y;
    double dx = x - jugador->getX();
    double dy = y - jugador->getY();
    if (dx * dx + dy * dy > 0.25)   // si el mouse está encima de la nave, no cambia
    {
        jugador->setAnguloObjetivo(std::atan2(dx, -dy));
    }
}

void Modelo::apuntarSegunMovimiento()
{
    hayMira = false;   // sin mouse: se dispara hacia donde mira la nariz
    b2Vec2 direccion = jugador->getDireccion();
    if (direccion.Length() > 1e-4f)
    {
        jugador->setAnguloObjetivo(geo::anguloDe(direccion));
    }
}

void Modelo::nitro()
{
    if (!puedeActuar() || combustible < reglas::COSTO_NITRO)
    {
        return;
    }
    if (jugador->intentarNitro())
    {
        combustible -= reglas::COSTO_NITRO;
        invulnerable = std::max(invulnerable, reglas::INVULNERABLE_NITRO);   // al arrancar atraviesa balas
        emitir(TipoEvento::Nitro, jugador->getX(), jugador->getY());
    }
}

bool Modelo::puedeActuar() const
{
    return !pausado && !gameOver && !victoria && saltoRestante <= 0.0;
}

double Modelo::anguloDeDisparo() const
{
    // Puntería precisa: con el mouse, la bala sale de la punta del cañón EXACTO hacia la mira,
    // aunque la nariz todavía esté terminando de girar (el giro es suave).
    if (hayMira)
    {
        double dx = miraX - jugador->getPuntaX();
        double dy = miraY - jugador->getPuntaY();
        double minimo = reglas::DISTANCIA_MINIMA_MIRA;
        if (std::isfinite(dx) && std::isfinite(dy) && dx * dx + dy * dy > minimo * minimo)
        {
            return std::atan2(dx, -dy);
        }
    }
    return jugador->getAngulo();
}

void Modelo::disparar()
{
    if (!puedeActuar())
    {
        return;
    }
    double angulo = anguloDeDisparo();
    TipoArma elegida = arsenal.getSeleccionada();
    if (elegida == TipoArma::Rayo)
    {
        // Mientras mantenés el clic el rayo se ve (y sigue a la mira); el daño va por pulsos.
        rayoVisible = reglas::RAYO_VISIBLE;
        rayoAngulo = angulo;
    }
    if (enfriamientoDisparo > 0.0)
    {
        return;
    }
    int balasLibres = reglas::MAXIMO_BALAS - static_cast<int>(balas.size());
    // Cada nave tiene su cadencia; con el plasma (más daño) se dispara un poco más lento.
    double esperaCanon = jugador->getEnfriamientoDisparo() * (arma == TipoBala::Plasma ? 1.25 : 1.0);
    double x = jugador->getPuntaX();
    double y = jugador->getPuntaY();

    switch (elegida)
    {
        case TipoArma::Rayo:
            dispararRayo(angulo);
            break;
        case TipoArma::Orbe:
            if (balasLibres < 1) return;
            balas.push_back(std::make_unique<Bullet>(mundo, x, y, angulo, TipoBala::Orbe, true));
            emitir(TipoEvento::Disparo, x, y, static_cast<int>(TipoBala::Orbe));
            break;
        case TipoArma::Multibala:
            if (balasLibres < reglas::BALAS_MULTIBALA) return;
            dispararMultibala(angulo);
            break;
        case TipoArma::Canon:
            if (balasLibres < (arma == TipoBala::Doble ? 2 : 1)) return;
            dispararCanon(angulo);
            break;
    }
    enfriamientoDisparo = Arsenal::enfriamientoDe(elegida, esperaCanon);
    enfriamientoTotal = enfriamientoDisparo;
}

void Modelo::dispararCanon(double angulo)
{
    double x = jugador->getPuntaX();
    double y = jugador->getPuntaY();
    if (arma == TipoBala::Doble)
    {
        // Dos balas, una a cada lado de la punta.
        double lado = 0.35;
        double dx = std::cos(angulo) * lado;
        double dy = std::sin(angulo) * lado;
        balas.push_back(std::make_unique<Bullet>(mundo, x - dx, y - dy, angulo, arma, true));
        balas.push_back(std::make_unique<Bullet>(mundo, x + dx, y + dy, angulo, arma, true));
    }
    else
    {
        balas.push_back(std::make_unique<Bullet>(mundo, x, y, angulo, arma, true));
    }
    emitir(TipoEvento::Disparo, x, y, static_cast<int>(arma));
}

void Modelo::dispararRayo(double angulo)
{
    // Instantáneo (hitscan): un segmento desde la punta; le pega a TODOS los enemigos que toca.
    double x0 = jugador->getPuntaX();
    double y0 = jugador->getPuntaY();
    double x1 = x0 + std::sin(angulo) * reglas::ALCANCE_RAYO;
    double y1 = y0 - std::cos(angulo) * reglas::ALCANCE_RAYO;
    for (auto & enemigo : enemigos)
    {
        if (enemigo->estaDestruida())
        {
            continue;
        }
        double distancia = geo::distanciaASegmento(enemigo->getX(), enemigo->getY(), x0, y0, x1, y1);
        if (distancia <= enemigo->getRadio() + reglas::ANCHO_RAYO)
        {
            if (enemigo->recibirDanio(reglas::DANIO_RAYO))
            {
                derribar(*enemigo);
            }
        }
    }
    emitir(TipoEvento::Disparo, x0, y0, static_cast<int>(TipoBala::Rayo));
}

void Modelo::dispararMultibala(double angulo)
{
    // Abanico parejo de BALAS_MULTIBALA balas, centrado en la mira.
    double x = jugador->getPuntaX();
    double y = jugador->getPuntaY();
    int cantidad = reglas::BALAS_MULTIBALA;
    for (int i = 0; i < cantidad; i++)
    {
        double fraccion = cantidad > 1 ? static_cast<double>(i) / (cantidad - 1) - 0.5 : 0.0;
        double desvio = fraccion * reglas::ABANICO_MULTIBALA;
        balas.push_back(std::make_unique<Bullet>(mundo, x, y, angulo + desvio, TipoBala::Multibala, true));
    }
    emitir(TipoEvento::Disparo, x, y, static_cast<int>(TipoBala::Multibala));
}

void Modelo::seleccionarArma(TipoArma nueva)
{
    if (gameOver || victoria || nueva == arsenal.getSeleccionada())
    {
        return;
    }
    if (arsenal.seleccionar(nueva))
    {
        emitir(TipoEvento::CambioArma, 0.0, 0.0, static_cast<int>(nueva));
    }
}

void Modelo::siguienteArma()
{
    TipoArma antes = arsenal.getSeleccionada();
    arsenal.siguiente();
    if (arsenal.getSeleccionada() != antes)
    {
        emitir(TipoEvento::CambioArma, 0.0, 0.0, static_cast<int>(arsenal.getSeleccionada()));
    }
}

void Modelo::anteriorArma()
{
    TipoArma antes = arsenal.getSeleccionada();
    arsenal.anterior();
    if (arsenal.getSeleccionada() != antes)
    {
        emitir(TipoEvento::CambioArma, 0.0, 0.0, static_cast<int>(arsenal.getSeleccionada()));
    }
}

void Modelo::dispararMisil()
{
    if (!puedeActuar() || !tieneMisil() || enfriamientoMisil > 0.0
        || static_cast<int>(balas.size()) >= reglas::MAXIMO_BALAS)
    {
        return;
    }
    enfriamientoMisil = reglas::ENFRIAMIENTO_MISIL;
    double x = jugador->getPuntaX();
    double y = jugador->getPuntaY();
    balas.push_back(std::make_unique<Bullet>(mundo, x, y, jugador->getAngulo(), TipoBala::Misil, true));
    emitir(TipoEvento::Disparo, x, y, static_cast<int>(TipoBala::Misil));
}

void Modelo::alternarPausa()
{
    if (gameOver || victoria)
    {
        return;
    }
    pausado = !pausado;
    if (pausado)
    {
        jugador->setDireccion(0.0, 0.0);
    }
    emitir(TipoEvento::Pausa, 0.0, 0.0, pausado ? 1 : 0);
}

// ---------------------------------------------------------------- bucle

void Modelo::actualizar(double dt)
{
    // dt raro (0, negativo, NaN) no hace nada; uno enorme se recorta: el juego nunca "salta".
    if (pausado || gameOver || victoria || !(dt > 0.0))
    {
        return;
    }
    dt = std::min(dt, reglas::DT_MAXIMO);

    // Salto al hiperespacio: el mundo queda quieto (la Vista estira las estrellas) y al final
    // arranca el sector nuevo.
    if (saltoRestante > 0.0)
    {
        saltoRestante -= dt;
        if (saltoRestante <= 0.0)
        {
            saltoRestante = 0.0;
            empezarSector(sector + 1);
        }
        return;
    }

    rayoVisible = std::max(0.0, rayoVisible - dt);
    enfriamientoDisparo = std::max(0.0, enfriamientoDisparo - dt);
    enfriamientoMisil = std::max(0.0, enfriamientoMisil - dt);
    invulnerable = std::max(0.0, invulnerable - dt);
    armaExtra = std::max(0.0, armaExtra - dt);
    tiempoCombo = std::max(0.0, tiempoCombo - dt);
    if (tiempoCombo <= 0.0)
    {
        combo = 0;
    }
    actualizarArma();

    // Combustible: moverse gasta; sin combustible la nave va a media velocidad.
    if (jugador->estaMoviendose())
    {
        combustible = std::max(0.0, combustible - reglas::CONSUMO_POR_SEGUNDO * dt);
    }
    jugador->actualizar(dt, combustible > 0.0);

    // Escudo: se recarga si hace un rato que no te pegan.
    tiempoSinDanio += dt;
    if (tiempoSinDanio > reglas::ESPERA_RECARGA_ESCUDO)
    {
        escudo = std::min(reglas::ESCUDO_MAXIMO, escudo + reglas::RECARGA_ESCUDO * dt);
    }

    if (aparicionesActivas)
    {
        tiempoOleada -= dt;
        if (tiempoOleada <= 0.0)
        {
            lanzarOleada();
            tiempoOleada = reglas::INTERVALO_OLEADA[sector - 1];
        }
    }

    actualizarEnemigos(dt);
    actualizarMisiles();
    for (auto & bala : balas)
    {
        bala->actualizar(dt);
        if (fueraDelMapa(*bala, 2.0))
        {
            bala->marcarDestruida();
        }
    }

    mundo.Step(static_cast<float>(dt), 8, 3);
    limitarAlMapa();
    limitarEnemigosAlMapa();

    resolverChoques();
    borrarDestruidos();
    actualizarPickups(dt);
    revisarProgreso();
}

// ---------------------------------------------------------------- enemigos

b2Vec2 Modelo::puntoDeAparicion(double angulo) const
{
    // En un círculo alrededor del jugador (≈ el centro de la cámara), justo fuera de la pantalla.
    // Si el punto cae fuera del mapa (jugador pegado a un borde), se refleja al otro lado del jugador
    // en vez de pegarlo al borde: así no se amontonan todos en la misma pared.
    b2Vec2 centro(static_cast<float>(jugador->getX()), static_cast<float>(jugador->getY()));
    b2Vec2 desvio = static_cast<float>(reglas::DISTANCIA_APARICION) * geo::direccion(angulo);
    b2Vec2 punto = centro + desvio;
    if (punto.x < 2.0f || punto.x > ancho - 2.0) punto.x = centro.x - desvio.x;
    if (punto.y < 2.0f || punto.y > largo - 2.0) punto.y = centro.y - desvio.y;
    punto.x = static_cast<float>(std::clamp<double>(punto.x, 2.0, ancho - 2.0));
    punto.y = static_cast<float>(std::clamp<double>(punto.y, 2.0, largo - 2.0));
    return punto;
}

void Modelo::agregarEnemigo(double x, double y, TipoEnemigo tipo)
{
    std::uniform_int_distribution<unsigned int> semilla(1, 100000);
    enemigos.push_back(std::make_unique<Enemy>(mundo, x, y, tipo, semilla(azar)));
    enemigos.back()->setFactorCadencia(reglas::FACTOR_CADENCIA_ENEMIGA[sector - 1]);
    generadosEnSector++;   // cuenta para el cupo del sector (también las invocaciones del jefe)
}

int Modelo::getMaximoEnPantalla() const
{
    return std::min(reglas::MAXIMO_EN_PANTALLA[sector - 1], reglas::MAXIMO_ENEMIGOS);
}

int Modelo::enemigosPorOleada() const
{
    // Rampa suave: arranca con OLEADA_INICIAL y suma 1 cada OLEADAS_POR_AUMENTO oleadas, hasta OLEADA_MAXIMA.
    int indice = sector - 1;
    int cantidad = reglas::OLEADA_INICIAL[indice] + oleadasEnSector / reglas::OLEADAS_POR_AUMENTO;
    return std::min(cantidad, reglas::OLEADA_MAXIMA[indice]);
}

void Modelo::lanzarOleada()
{
    int lugar = getMaximoEnPantalla() - static_cast<int>(enemigos.size());
    int cupo = reglas::BAJAS_POR_SECTOR - generadosEnSector;   // naves del sector que faltan aparecer
    lugar = std::min(lugar, cupo);
    if (lugar <= 0)
    {
        return;   // ya hay bastantes (o ya salieron todas las del sector): no cuenta para la rampa
    }

    // Qué trae la oleada: jefe cada PUNTOS_ENTRE_JEFES puntos (si no hay otro vivo),
    // élites desde el sector 2 y el resto básicos.
    std::vector<TipoEnemigo> tipos;
    bool hayJefe = std::any_of(enemigos.begin(), enemigos.end(),
                               [](const auto & e) { return e->getTipo() == TipoEnemigo::Jefe; });
    if (!hayJefe && puntos >= proximoJefe)
    {
        tipos.push_back(TipoEnemigo::Jefe);
        proximoJefe += reglas::PUNTOS_ENTRE_JEFES;
    }
    int cantidad = enemigosPorOleada();
    if (sector >= reglas::SECTOR_ELITE)
    {
        std::uniform_int_distribution<int> dado(1, 100);
        int elites = (sector == reglas::SECTOR_MAXIMO && dado(azar) <= 50) ? 2 : 1;
        for (int i = 0; i < elites; i++) tipos.push_back(TipoEnemigo::Elite);
    }
    while (static_cast<int>(tipos.size()) < cantidad) tipos.push_back(TipoEnemigo::Basico);
    if (static_cast<int>(tipos.size()) > lugar) tipos.resize(lugar);

    // Repartidos parejo en el círculo (360° / cantidad) con un poco de azar.
    std::uniform_real_distribution<double> azarAngulo(-reglas::DESVIO_APARICION, reglas::DESVIO_APARICION);
    double paso = 2.0 * geo::PI / static_cast<double>(tipos.size());
    for (size_t i = 0; i < tipos.size(); i++)
    {
        b2Vec2 punto = puntoDeAparicion(anguloOleada + paso * static_cast<double>(i) + azarAngulo(azar));
        agregarEnemigo(punto.x, punto.y, tipos[i]);
    }
    anguloOleada = geo::envolverAngulo(anguloOleada + reglas::GIRO_ENTRE_OLEADAS);
    oleadasEnSector++;
}

void Modelo::actualizarEnemigos(double dt)
{
    b2Vec2 posicionJugador(static_cast<float>(jugador->getX()), static_cast<float>(jugador->getY()));
    b2Vec2 velocidadJugador(static_cast<float>(jugador->getVelocidadX()),
                            static_cast<float>(jugador->getVelocidadY()));

    std::vector<std::pair<b2Vec2, b2Vec2>> balasJugador;
    for (const auto & bala : balas)
    {
        if (bala->esDelJugador())
        {
            balasJugador.push_back({bala->getCuerpo()->GetPosition(), bala->getCuerpo()->GetLinearVelocity()});
        }
    }

    std::vector<std::pair<double, double>> invocaciones;
    std::vector<std::unique_ptr<Bullet>> balasNuevas;

    for (auto & enemigo : enemigos)
    {
        Percepcion percepcion;
        percepcion.posicion = enemigo->getCuerpo()->GetPosition();
        percepcion.velocidad = enemigo->getCuerpo()->GetLinearVelocity();
        percepcion.jugadorPosicion = posicionJugador;
        percepcion.jugadorVelocidad = velocidadJugador;
        percepcion.fraccionVida = enemigo->getFraccionVida();
        for (const auto & otro : enemigos)
        {
            if (otro.get() != enemigo.get())
            {
                b2Vec2 posicionOtro = otro->getCuerpo()->GetPosition();
                if ((posicionOtro - percepcion.posicion).Length() < reglas::SEPARACION * 1.5)
                {
                    percepcion.vecinos.push_back(posicionOtro);
                }
            }
        }
        for (const auto & bala : balasJugador)
        {
            if ((bala.first - percepcion.posicion).Length() < 8.0f)
            {
                percepcion.balasJugador.push_back(bala);
            }
        }

        ComandoIA comando = enemigo->actualizar(percepcion, dt);

        for (double angulo : comando.disparos)
        {
            if (static_cast<int>(balas.size() + balasNuevas.size()) >= reglas::MAXIMO_BALAS)
            {
                break;
            }
            b2Vec2 salida = percepcion.posicion
                          + static_cast<float>(enemigo->getRadio() + 0.3) * geo::direccion(angulo);
            balasNuevas.push_back(std::make_unique<Bullet>(mundo, salida.x, salida.y, angulo,
                                                           TipoBala::Laser, false,
                                                           static_cast<int>(enemigo->getTipo())));
            emitir(TipoEvento::DisparoEnemigo, salida.x, salida.y, static_cast<int>(enemigo->getTipo()));
        }
        for (int i = 0; i < comando.invocar; i++)
        {
            invocaciones.push_back({enemigo->getX() + (i == 0 ? -3.0 : 3.0), enemigo->getY() + 1.0});
        }

        // Muy lejos del jugador (lo dejaste atrás): no desaparece (hay que derribarlas a todas),
        // vuelve a entrar justo afuera de la pantalla, del mismo lado por donde se fue.
        if ((percepcion.posicion - posicionJugador).Length() > reglas::DISTANCIA_DESAPARECER)
        {
            traerDeVuelta(*enemigo);
        }
    }

    for (auto & bala : balasNuevas)
    {
        balas.push_back(std::move(bala));
    }
    for (const auto & lugar : invocaciones)
    {
        if (static_cast<int>(enemigos.size()) < reglas::MAXIMO_ENEMIGOS)
        {
            agregarEnemigo(std::clamp(lugar.first, 2.0, ancho - 2.0),
                           std::clamp(lugar.second, 2.0, largo - 2.0), TipoEnemigo::Basico);
        }
    }
}

// ---------------------------------------------------------------- choques y daño

void Modelo::resolverChoques()
{
    for (auto & choque : listener.choques)
    {
        Entidad * a = choque.first;
        Entidad * b = choque.second;
        if (a->estaDestruida() || b->estaDestruida())
        {
            continue;
        }
        if (a->getTipoEntidad() == TipoEntidad::Bala)
        {
            std::swap(a, b);   // ordenamos: la bala siempre queda en b
        }

        if (a->getTipoEntidad() == TipoEntidad::Enemigo && b->getTipoEntidad() == TipoEntidad::Bala)
        {
            Enemy * enemigo = static_cast<Enemy *>(a);
            Bullet * bala = static_cast<Bullet *>(b);
            if (bala->esPerforante())
            {
                bala->registrarGolpe();   // el orbe sigue de largo (hasta GOLPES_ORBE enemigos)
            }
            else
            {
                bala->marcarDestruida();
            }
            // Retroceso: el enemigo se va un poco hacia donde iba la bala.
            b2Vec2 empuje = geo::normalizar(bala->getCuerpo()->GetLinearVelocity());
            enemigo->empujar(static_cast<float>(reglas::EMPUJE_GOLPE_ENEMIGO) * empuje);
            if (enemigo->recibirDanio(bala->getDanio()))
            {
                derribar(*enemigo);
            }
        }
        else if (a->getTipoEntidad() == TipoEntidad::Jugador || b->getTipoEntidad() == TipoEntidad::Jugador)
        {
            Entidad * otro = (a->getTipoEntidad() == TipoEntidad::Jugador) ? b : a;
            if (otro->getTipoEntidad() == TipoEntidad::Bala)
            {
                otro->marcarDestruida();
                b2Vec2 v = otro->getCuerpo()->GetLinearVelocity();
                danarJugador(reglas::DANIO_BALA_ENEMIGA, jugador->getX() - v.x, jugador->getY() - v.y);
            }
            else
            {
                // Choque con un enemigo: los dos se lastiman.
                Enemy * enemigo = static_cast<Enemy *>(otro);
                danarJugador(reglas::DANIO_CHOQUE, enemigo->getX(), enemigo->getY());
                if (enemigo->recibirDanio(3))
                {
                    derribar(*enemigo);
                }
            }
        }
    }
    listener.choques.clear();
}

void Modelo::sumarPuntos(long long cantidad)
{
    // En long long y con tope: el contador nunca da la vuelta a negativo.
    long long total = static_cast<long long>(puntos) + std::max(0LL, cantidad);
    puntos = static_cast<int>(std::min<long long>(total, reglas::PUNTOS_MAXIMOS));
}

void Modelo::derribar(Enemy & enemigo)
{
    // Combo: si la baja llega antes de VENTANA_COMBO s de la anterior, el combo sigue.
    int multiplicadorAntes = getMultiplicador();
    combo = (tiempoCombo > 0.0) ? combo + 1 : 1;
    tiempoCombo = reglas::VENTANA_COMBO;
    if (getMultiplicador() > multiplicadorAntes)
    {
        emitir(TipoEvento::Combo, enemigo.getX(), enemigo.getY(), getMultiplicador());
    }
    sumarPuntos(static_cast<long long>(enemigo.getPuntos()) * getMultiplicador());
    soltarPickup(enemigo.getX(), enemigo.getY(), enemigo.getTipo());
    enemigosDestruidos++;
    bajasEnSector++;
    combustible = std::min(reglas::COMBUSTIBLE_MAXIMO,
                           combustible + reglas::COMBUSTIBLE_POR_BAJA * (enemigo.getTipo() == TipoEnemigo::Jefe ? 6 : 1));
    emitir(TipoEvento::EnemigoDestruido, enemigo.getX(), enemigo.getY(), static_cast<int>(enemigo.getTipo()));
}

void Modelo::danarJugador(double danio, double desdeX, double desdeY)
{
    if (invulnerable > 0.0 || gameOver || victoria)
    {
        return;
    }
    // Retroceso: la nave sale despedida un poco, lejos de lo que le pegó.
    b2Vec2 lejos = geo::normalizar(b2Vec2(static_cast<float>(jugador->getX() - desdeX),
                                          static_cast<float>(jugador->getY() - desdeY)));
    jugador->empujar(lejos.x * reglas::EMPUJE_GOLPE_JUGADOR, lejos.y * reglas::EMPUJE_GOLPE_JUGADOR);
    tiempoSinDanio = 0.0;
    invulnerable = reglas::INVULNERABLE_GOLPE;
    double absorbido = std::min(escudo, danio);   // el escudo absorbe primero
    escudo -= absorbido;
    casco -= (danio - absorbido);
    emitir(TipoEvento::JugadorHerido, jugador->getX(), jugador->getY(), static_cast<int>(danio));
    if (casco <= 0.0)
    {
        perderVida();
    }
}

void Modelo::perderVida()
{
    emitir(TipoEvento::JugadorDestruido, jugador->getX(), jugador->getY(), vidas - 1);
    vidas--;
    if (vidas <= 0)
    {
        casco = 0.0;
        gameOver = true;
        jugador->detener();
        emitir(TipoEvento::GameOver);
        return;
    }
    casco = jugador->getCascoMaximo();
    escudo = reglas::ESCUDO_MAXIMO;
    combo = 0;
    tiempoCombo = 0.0;
    invulnerable = reglas::INVULNERABLE_REAPARICION;   // 1.5 s titilando
    jugador->detener();   // reaparece donde murió (no lo mandamos al principio del mapa)
}

void Modelo::borrarDestruidos()
{
    auto borrar = [this](auto & lista)
    {
        for (auto & entidad : lista)
        {
            if (entidad->estaDestruida())
            {
                mundo.DestroyBody(entidad->getCuerpo());
            }
        }
        lista.erase(std::remove_if(lista.begin(), lista.end(),
                                   [](const auto & entidad) { return entidad->estaDestruida(); }),
                    lista.end());
    };
    borrar(enemigos);
    borrar(balas);
}

// ---------------------------------------------------------------- misiles y pickups

void Modelo::actualizarMisiles()
{
    for (auto & bala : balas)
    {
        if (!bala->esMisil())
        {
            continue;
        }
        // Persigue al enemigo vivo más cercano dentro del alcance; si no hay, sigue derecho.
        const Enemy * cercano = nullptr;
        double mejor = reglas::ALCANCE_MISIL * reglas::ALCANCE_MISIL;
        for (const auto & enemigo : enemigos)
        {
            if (enemigo->estaDestruida()) continue;
            double dx = enemigo->getX() - bala->getX();
            double dy = enemigo->getY() - bala->getY();
            double d2 = dx * dx + dy * dy;
            if (d2 < mejor)
            {
                mejor = d2;
                cercano = enemigo.get();
            }
        }
        if (cercano != nullptr) bala->setObjetivo(cercano->getX(), cercano->getY());
        else bala->sinObjetivo();
    }
}

void Modelo::soltarPickup(double x, double y, TipoEnemigo tipo)
{
    if (static_cast<int>(pickups.size()) >= reglas::MAXIMO_PICKUPS)
    {
        return;
    }
    std::uniform_real_distribution<double> moneda(0.0, 1.0);
    if (moneda(azar) >= reglas::PROBABILIDAD_PICKUP[static_cast<int>(tipo)])
    {
        return;
    }
    // Sorteo con pesos (PESO_PICKUP): más seguido casco y combustible, menos el arma.
    int total = 0;
    for (int peso : reglas::PESO_PICKUP) total += peso;
    std::uniform_int_distribution<int> dado(1, total);
    int tiro = dado(azar);
    int elegido = 0;
    while (elegido < 3 && tiro > reglas::PESO_PICKUP[elegido])
    {
        tiro -= reglas::PESO_PICKUP[elegido];
        elegido++;
    }
    Pickup pickup;
    pickup.tipo = static_cast<TipoPickup>(elegido);
    pickup.x = std::clamp(x, 1.0, ancho - 1.0);
    pickup.y = std::clamp(y, 1.0, largo - 1.0);
    pickup.vida = reglas::VIDA_PICKUP;
    pickups.push_back(pickup);
    emitir(TipoEvento::PickupSoltado, pickup.x, pickup.y, elegido);
}

void Modelo::actualizarPickups(double dt)
{
    double jx = jugador->getX();
    double jy = jugador->getY();
    for (Pickup & pickup : pickups)
    {
        pickup.vida -= dt;
        double dx = jx - pickup.x;
        double dy = jy - pickup.y;
        double distancia = std::sqrt(dx * dx + dy * dy);
        if (distancia < reglas::RADIO_RECOGER)
        {
            recoger(pickup);
            pickup.vida = 0.0;
        }
        else if (distancia < reglas::RADIO_IMAN)
        {
            // Imán: si pasás cerca, el pickup viene solo (más fácil de agarrar en medio del tiroteo).
            double paso = std::min(distancia, reglas::VELOCIDAD_IMAN * dt);
            pickup.x += dx / distancia * paso;
            pickup.y += dy / distancia * paso;
        }
    }
    pickups.erase(std::remove_if(pickups.begin(), pickups.end(),
                                 [](const Pickup & p) { return p.vida <= 0.0; }),
                  pickups.end());
}

void Modelo::recoger(const Pickup & pickup)
{
    switch (pickup.tipo)
    {
        case TipoPickup::Casco:
            casco = std::min(jugador->getCascoMaximo(), casco + reglas::PICKUP_CASCO);
            break;
        case TipoPickup::Combustible:
            combustible = std::min(reglas::COMBUSTIBLE_MAXIMO, combustible + reglas::PICKUP_COMBUSTIBLE);
            break;
        case TipoPickup::Escudo:
            escudo = reglas::ESCUDO_MAXIMO;
            break;
        case TipoPickup::Arma:
            armaExtra = reglas::DURACION_ARMA_EXTRA;
            actualizarArma();
            break;
    }
    emitir(TipoEvento::PickupRecogido, pickup.x, pickup.y, static_cast<int>(pickup.tipo));
}

void Modelo::actualizarArma()
{
    // El arma es la de la nave; con el pickup de arma, la del nivel siguiente (como mucho plasma).
    int base = static_cast<int>(jugador->getArmaBase());
    int nueva = armaExtra > 0.0 ? std::min(base + 1, static_cast<int>(TipoBala::Plasma)) : base;
    if (nueva > static_cast<int>(arma))
    {
        emitir(TipoEvento::ArmaMejorada, 0.0, 0.0, nueva);
    }
    arma = static_cast<TipoBala>(nueva);
}

void Modelo::limitarAlMapa()
{
    // Sin envoltura: el borde del mapa frena a la nave (se anula la velocidad hacia afuera).
    b2Body * cuerpo = jugador->getCuerpo();
    b2Vec2 posicion = cuerpo->GetPosition();
    b2Vec2 velocidad = cuerpo->GetLinearVelocity();
    float minimoX = static_cast<float>(reglas::MARGEN_BORDE);
    float maximoX = static_cast<float>(ancho - reglas::MARGEN_BORDE);
    float minimoY = static_cast<float>(reglas::MARGEN_BORDE);
    float maximoY = static_cast<float>(largo - reglas::MARGEN_BORDE);
    bool corregido = false;
    if (posicion.x < minimoX) { posicion.x = minimoX; velocidad.x = std::max(0.0f, velocidad.x); corregido = true; }
    if (posicion.x > maximoX) { posicion.x = maximoX; velocidad.x = std::min(0.0f, velocidad.x); corregido = true; }
    if (posicion.y < minimoY) { posicion.y = minimoY; velocidad.y = std::max(0.0f, velocidad.y); corregido = true; }
    if (posicion.y > maximoY) { posicion.y = maximoY; velocidad.y = std::min(0.0f, velocidad.y); corregido = true; }
    if (corregido)
    {
        cuerpo->SetTransform(posicion, cuerpo->GetAngle());
        cuerpo->SetLinearVelocity(velocidad);
    }
}

void Modelo::limitarEnemigosAlMapa()
{
    // Ningún enemigo puede quedar fuera del mapa (ahí las balas no llegan y el sector no se podría ganar).
    for (auto & enemigo : enemigos)
    {
        b2Body * cuerpo = enemigo->getCuerpo();
        b2Vec2 posicion = cuerpo->GetPosition();
        b2Vec2 velocidad = cuerpo->GetLinearVelocity();
        float minimoX = 1.0f;
        float maximoX = static_cast<float>(ancho - 1.0);
        float minimoY = 1.0f;
        float maximoY = static_cast<float>(largo - 1.0);
        bool corregido = false;
        if (posicion.x < minimoX) { posicion.x = minimoX; velocidad.x = std::max(0.0f, velocidad.x); corregido = true; }
        if (posicion.x > maximoX) { posicion.x = maximoX; velocidad.x = std::min(0.0f, velocidad.x); corregido = true; }
        if (posicion.y < minimoY) { posicion.y = minimoY; velocidad.y = std::max(0.0f, velocidad.y); corregido = true; }
        if (posicion.y > maximoY) { posicion.y = maximoY; velocidad.y = std::min(0.0f, velocidad.y); corregido = true; }
        if (corregido)
        {
            cuerpo->SetTransform(posicion, cuerpo->GetAngle());
            cuerpo->SetLinearVelocity(velocidad);
        }
    }
}

void Modelo::traerDeVuelta(Enemy & enemigo)
{
    b2Vec2 jugadorPosicion(static_cast<float>(jugador->getX()), static_cast<float>(jugador->getY()));
    double angulo = geo::anguloHacia(jugadorPosicion, enemigo.getCuerpo()->GetPosition());
    b2Vec2 punto = puntoDeAparicion(angulo);
    enemigo.getCuerpo()->SetTransform(punto, enemigo.getCuerpo()->GetAngle());
    enemigo.getCuerpo()->SetLinearVelocity(b2Vec2(0.0f, 0.0f));
}

// ---------------------------------------------------------------- progreso

double Modelo::getProgresoSector() const
{
    double recorrido = (yInicial() - jugador->getY()) / (yInicial() - reglas::DISTANCIA_LLEGADA);
    double porBajas = static_cast<double>(bajasEnSector) / reglas::BAJAS_POR_SECTOR;
    return std::clamp(std::max(recorrido, porBajas), 0.0, 1.0);
}

void Modelo::empezarSector(int nuevo)
{
    sector = std::min(nuevo, reglas::SECTOR_MAXIMO);
    for (auto & enemigo : enemigos) mundo.DestroyBody(enemigo->getCuerpo());
    for (auto & bala : balas) mundo.DestroyBody(bala->getCuerpo());
    enemigos.clear();
    balas.clear();
    pickups.clear();
    listener.choques.clear();
    bajasEnSector = 0;
    generadosEnSector = 0;
    saltoRestante = 0.0;
    avisoBloqueo = false;
    rayoVisible = 0.0;
    combustible = reglas::COMBUSTIBLE_MAXIMO;
    tiempoOleada = reglas::PRIMERA_OLEADA;
    oleadasEnSector = 0;
    jugador->reaparecer(xInicial(), yInicial());
    invulnerable = 1.0;
    emitir(TipoEvento::CambioSector, 0.0, 0.0, sector);
}

int Modelo::getNavesRestantes() const
{
    int vivas = static_cast<int>(std::count_if(enemigos.begin(), enemigos.end(),
                                               [](const auto & e) { return !e->estaDestruida(); }));
    int sinAparecer = aparicionesActivas ? std::max(0, reglas::BAJAS_POR_SECTOR - generadosEnSector) : 0;
    return vivas + sinAparecer;
}

int Modelo::getNavesDelSector() const { return reglas::BAJAS_POR_SECTOR; }

bool Modelo::llegoALaSalida() const
{
    return jugador->getY() <= reglas::DISTANCIA_LLEGADA;
}

bool Modelo::sectorCompleto() const
{
    // Regla anti "pasar de largo": con naves vivas (o por aparecer) nunca se completa.
    // Despejado, se completa al derribar el cupo entero o al llegar arriba (si no hay oleadas, p. ej. en tests).
    if (getNavesRestantes() > 0)
    {
        return false;
    }
    return llegoALaSalida() || (aparicionesActivas && generadosEnSector >= reglas::BAJAS_POR_SECTOR);
}

bool Modelo::estaEnSalto() const { return saltoRestante > 0.0; }

double Modelo::getSalto01() const
{
    return saltoRestante > 0.0 ? std::clamp(1.0 - saltoRestante / reglas::DURACION_SALTO, 0.0, 1.0) : 0.0;
}

void Modelo::empezarSalto()
{
    saltoRestante = reglas::DURACION_SALTO;
    jugador->detener();
    for (auto & bala : balas) bala->marcarDestruida();   // nada de balas en el viaje
    borrarDestruidos();
    pickups.clear();
    rayoVisible = 0.0;
    emitir(TipoEvento::SaltoHiperespacio, jugador->getX(), jugador->getY(), sector + 1);
}

void Modelo::revisarArmas()
{
    for (TipoArma nueva : arsenal.actualizarDesbloqueos(puntos))
    {
        emitir(TipoEvento::ArmaDesbloqueada, 0.0, 0.0, static_cast<int>(nueva));
    }
}

void Modelo::revisarProgreso()
{
    revisarArmas();
    if (saltoRestante > 0.0)
    {
        return;   // ya está saltando al sector siguiente
    }

    // Llegaste arriba pero quedan naves: se avisa una vez (vuelve a avisar si bajás y volvés a subir).
    if (llegoALaSalida() && getNavesRestantes() > 0)
    {
        if (!avisoBloqueo)
        {
            avisoBloqueo = true;
            emitir(TipoEvento::SectorBloqueado, jugador->getX(), jugador->getY(), getNavesRestantes());
        }
    }
    else if (jugador->getY() > reglas::DISTANCIA_LLEGADA + 6.0)
    {
        avisoBloqueo = false;
    }

    if (sectorCompleto())
    {
        if (sector >= reglas::SECTOR_MAXIMO)
        {
            // Completaste el último sector: victoria. Bono por cada vida que te quedó.
            sumarPuntos(static_cast<long long>(vidas) * reglas::BONO_POR_VIDA);
            victoria = true;
            jugador->detener();
            for (auto & bala : balas) bala->marcarDestruida();
            borrarDestruidos();
            emitir(TipoEvento::Victoria, 0.0, 0.0, puntos);
            return;
        }
        empezarSalto();   // el sector nuevo arranca cuando termina el salto (ver actualizar)
    }

    TipoNave nave = jugador->getNave();
    TipoNave nueva = nave;
    if (nave == TipoNave::Nivel1 && puntos >= reglas::UMBRAL_NAVE2)
    {
        nueva = TipoNave::Nivel2;
    }
    else if (nave == TipoNave::Nivel2 && puntos >= reglas::UMBRAL_NAVE3_PUNTOS
             && enemigosDestruidos >= reglas::UMBRAL_NAVE3_ENEMIGOS)
    {
        nueva = TipoNave::Nivel3;
    }
    if (nueva != nave)
    {
        // La nave nueva trae más casco: se suma la diferencia (es un premio, no una cura completa).
        double cascoAntes = jugador->getCascoMaximo();
        jugador->evolucionar(nueva);
        casco += jugador->getCascoMaximo() - cascoAntes;
        emitir(TipoEvento::NaveEvoluciono, 0.0, 0.0, static_cast<int>(nueva));
        actualizarArma();
    }
}

void Modelo::emitir(TipoEvento tipo, double x, double y, int valor)
{
    EventoModelo evento;
    evento.tipo = tipo;
    evento.x = x;
    evento.y = y;
    evento.valor = valor;
    eventos.push_back(evento);
}

bool Modelo::fueraDelMapa(const Entidad & entidad, double margen) const
{
    return entidad.getX() < -margen || entidad.getX() > ancho + margen
        || entidad.getY() < -margen || entidad.getY() > largo + margen;
}

// ---------------------------------------------------------------- consultas

const Player & Modelo::getJugador() const { return *jugador; }
const std::vector<std::unique_ptr<Enemy>> & Modelo::getEnemigos() const { return enemigos; }
const std::vector<std::unique_ptr<Bullet>> & Modelo::getBalas() const { return balas; }
const std::vector<Pickup> & Modelo::getPickups() const { return pickups; }
const std::vector<EventoModelo> & Modelo::getEventos() const { return eventos; }
void Modelo::limpiarEventos() { eventos.clear(); }

int Modelo::getSector() const { return sector; }
int Modelo::getPuntos() const { return puntos; }
int Modelo::getVidas() const { return vidas; }
int Modelo::getEnemigosDestruidos() const { return enemigosDestruidos; }
int Modelo::getBajasEnSector() const { return bajasEnSector; }
double Modelo::getCombustible() const { return combustible; }
double Modelo::getCasco() const { return casco; }
double Modelo::getEscudo() const { return escudo; }
bool Modelo::estaInvulnerable() const { return invulnerable > 0.0; }
bool Modelo::estaPausado() const { return pausado; }
bool Modelo::esGameOver() const { return gameOver; }
bool Modelo::esVictoria() const { return victoria; }
double Modelo::getArmaExtra01() const { return armaExtra / reglas::DURACION_ARMA_EXTRA; }
bool Modelo::tieneMisil() const { return jugador->getNave() == TipoNave::Nivel3; }
double Modelo::getMisilListo() const { return 1.0 - enfriamientoMisil / reglas::ENFRIAMIENTO_MISIL; }
double Modelo::getCascoMaximo() const { return jugador->getCascoMaximo(); }
int Modelo::getCombo() const { return combo; }
int Modelo::getOleadasEnSector() const { return oleadasEnSector; }
double Modelo::getTiempoCombo01() const { return tiempoCombo / reglas::VENTANA_COMBO; }

int Modelo::getMultiplicador() const
{
    return std::clamp(1 + combo / reglas::BAJAS_POR_MULTIPLICADOR, 1, reglas::MULTIPLICADOR_MAXIMO);
}
TipoBala Modelo::getArma() const { return arma; }
TipoArma Modelo::getArmaSeleccionada() const { return arsenal.getSeleccionada(); }
const Arsenal & Modelo::getArsenal() const { return arsenal; }

double Modelo::getArmaLista01() const
{
    return enfriamientoTotal > 0.0 ? std::clamp(1.0 - enfriamientoDisparo / enfriamientoTotal, 0.0, 1.0) : 1.0;
}

RayoLaser Modelo::getRayo() const
{
    RayoLaser rayo;
    rayo.activo = rayoVisible > 0.0 && puedeActuar() && arsenal.getSeleccionada() == TipoArma::Rayo;
    rayo.x0 = jugador->getPuntaX();
    rayo.y0 = jugador->getPuntaY();
    rayo.x1 = rayo.x0 + std::sin(rayoAngulo) * reglas::ALCANCE_RAYO;
    rayo.y1 = rayo.y0 - std::cos(rayoAngulo) * reglas::ALCANCE_RAYO;
    return rayo;
}
double Modelo::getAncho() const { return ancho; }
double Modelo::getLargo() const { return largo; }

DatosPartida Modelo::getDatosPartida() const
{
    DatosPartida datos;
    datos.sector = sector;
    datos.puntos = puntos;
    datos.vidas = vidas;
    datos.enemigosDestruidos = enemigosDestruidos;
    datos.nave = static_cast<int>(jugador->getNave());
    datos.arma = static_cast<int>(arma);
    datos.combustible = combustible;
    return datos;
}
