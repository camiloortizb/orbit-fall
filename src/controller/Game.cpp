#include "Game.h"
#include "Constantes.h"
#include "Partida.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iterator>

namespace
{
    // Lee un archivo de texto entero. "" si no existe o no se puede abrir.
    std::string leerArchivo(const char * ruta)
    {
        std::ifstream archivo(ruta, std::ios::binary);
        if (!archivo)
        {
            return "";
        }
        return std::string(std::istreambuf_iterator<char>(archivo), std::istreambuf_iterator<char>());
    }
}

namespace
{
    constexpr double RAD_A_GRADOS = 180.0 / 3.14159265358979;
}

Game::Game(Modelo & modelo, Vista & vista)
    : modelo(modelo), vista(vista)
{
    cargarRecord();
}

void Game::cargarRecord()
{
    record = partida::recordDesdeTexto(leerArchivo(ARCHIVO_RECORD));   // archivo roto o ausente: 0
}

void Game::guardarRecord() const
{
    std::ofstream archivo(ARCHIVO_RECORD);
    if (archivo)
    {
        archivo << partida::recordATexto(record);
    }
}

float Game::aPixeles(double metros) const
{
    return static_cast<float>(metros * PIXELES_POR_METRO);
}

bool Game::recienApretada(bool ahora, bool antes) const
{
    return ahora && !antes;
}

void Game::ejecutar()
{
    vista.setTamanoMundo(aPixeles(modelo.getAncho()), aPixeles(modelo.getLargo()));
    vista.centrarCamara(aPixeles(modelo.getJugador().getX()), aPixeles(modelo.getJugador().getY()));
    vista.iniciarMusicaMenu();
    auto anteriorTiempo = std::chrono::steady_clock::now();

    while (vista.estaAbierta())
    {
        vista.procesarEventos();

        auto ahora = std::chrono::steady_clock::now();
        double dt = std::chrono::duration<double>(ahora - anteriorTiempo).count();
        anteriorTiempo = ahora;
        if (dt > DT_MAXIMO)
        {
            dt = DT_MAXIMO;   // si la ventana se congela (moverla, breakpoint), que nada "salte"
        }

        Entrada entrada = vista.leerEntrada();
        switch (estado)
        {
            case Estado::Menu:     procesarMenu(entrada);     break;
            case Estado::Jugando:  procesarJuego(entrada);    break;
            case Estado::GameOver:
            case Estado::Victoria: procesarFinDePartida(entrada); break;
        }
        anterior = entrada;
        if (!vista.estaAbierta())
        {
            break;
        }

        if (estado == Estado::Jugando)
        {
            modelo.actualizar(dt);
            reenviarEventos();
            if (modelo.esGameOver())
            {
                terminarPartida(Estado::GameOver);
            }
            else if (modelo.esVictoria())
            {
                terminarPartida(Estado::Victoria);
            }
        }

        vista.actualizarAnimaciones(static_cast<float>(dt));
        actualizarCamara(dt);
        dibujar();
    }
}

// ---------------------------------------------------------------- estados

void Game::procesarMenu(const Entrada & entrada)
{
    vista.mostrarCursor(true);
    if (recienApretada(entrada.confirmar, anterior.confirmar))
    {
        empezarPartida(false);
    }
    else if (recienApretada(entrada.continuar, anterior.continuar) && hayPartidaGuardada())
    {
        empezarPartida(true);
    }
    else if (recienApretada(entrada.salir, anterior.salir))
    {
        vista.cerrar();
    }
}

void Game::empezarPartida(bool continuar)
{
    vista.alClickMenu();
    if (!continuar || !cargarPartida())
    {
        modelo.reiniciar();
        modelo.limpiarEventos();
        vista.mostrarBanner("SECTOR 1");
        vista.iniciarMusicaSector(1);
    }
    else
    {
        reenviarEventos();   // cargarPartida emite CambioSector: fondo, música y cartel
    }
    vista.centrarCamara(aPixeles(modelo.getJugador().getX()), aPixeles(modelo.getJugador().getY()));
    estado = Estado::Jugando;
}

void Game::terminarPartida(Estado fin)
{
    estado = fin;
    confirmandoSalida = false;
    nuevoRecord = modelo.getPuntos() > record;
    if (nuevoRecord)
    {
        record = modelo.getPuntos();
        guardarRecord();
    }
}

void Game::volverAlMenu()
{
    vista.alClickMenu();
    estado = Estado::Menu;
    vista.iniciarMusicaMenu();
}

void Game::procesarFinDePartida(const Entrada & entrada)
{
    vista.mostrarCursor(true);
    vista.setMotor(0.0f);
    if (recienApretada(entrada.reintentar, anterior.reintentar) || recienApretada(entrada.confirmar, anterior.confirmar))
    {
        empezarPartida(false);
    }
    else if (recienApretada(entrada.salir, anterior.salir))
    {
        volverAlMenu();
    }
}

void Game::procesarJuego(const Entrada & entrada)
{
    // --- Pantalla de confirmación de salida (Escape) ---
    if (confirmandoSalida)
    {
        vista.mostrarCursor(true);
        if (recienApretada(entrada.confirmar, anterior.confirmar))
        {
            vista.alClickMenu();
            guardarPartida();
            vista.cerrar();
        }
        else if (recienApretada(entrada.cancelar, anterior.cancelar) || recienApretada(entrada.salir, anterior.salir))
        {
            vista.alClickMenu();
            confirmandoSalida = false;
            if (!estabaPausadoAntesDeSalir && modelo.estaPausado())
            {
                modelo.alternarPausa();   // volvemos a como estaba
            }
        }
        return;
    }

    // Si la ventana pierde el foco (alt+tab, clic afuera) se pausa sola. Al volver NO se despausa:
    // el jugador decide cuándo seguir con P.
    if (entrada.perdioFoco && !modelo.estaPausado())
    {
        modelo.alternarPausa();
    }

    if (recienApretada(entrada.salir, anterior.salir))
    {
        confirmandoSalida = true;
        estabaPausadoAntesDeSalir = modelo.estaPausado();
        if (!modelo.estaPausado())
        {
            modelo.alternarPausa();   // el juego se congela mientras se decide
        }
        return;
    }

    if (recienApretada(entrada.pausa, anterior.pausa))
    {
        modelo.alternarPausa();
    }
    vista.mostrarCursor(modelo.estaPausado());   // jugando, el cursor es la mira neón

    // --- Movimiento directo (pantalla) ---
    double dx = (entrada.derecha ? 1.0 : 0.0) - (entrada.izquierda ? 1.0 : 0.0);
    double dy = (entrada.abajo ? 1.0 : 0.0) - (entrada.arriba ? 1.0 : 0.0);
    modelo.mover(dx, dy);

    // --- Puntería: mouse si se está usando; si no, hacia donde se mueve ---
    if (entrada.mouseActivo)
    {
        modelo.apuntarA(entrada.mouseX / PIXELES_POR_METRO, entrada.mouseY / PIXELES_POR_METRO);
    }
    else
    {
        modelo.apuntarSegunMovimiento();
    }

    if (recienApretada(entrada.dash, anterior.dash))
    {
        modelo.dash();
    }
    if (entrada.disparar)
    {
        modelo.disparar();   // el Modelo respeta su propio enfriamiento
    }
    if (entrada.misil)
    {
        modelo.dispararMisil();   // solo hace algo con la Nave 3
    }
}

// ---------------------------------------------------------------- Modelo -> Vista

void Game::reenviarEventos()
{
    for (const EventoModelo & evento : modelo.getEventos())
    {
        float x = aPixeles(evento.x);
        float y = aPixeles(evento.y);
        switch (evento.tipo)
        {
            case TipoEvento::Disparo:
                vista.alDisparar(x, y);
                break;
            case TipoEvento::EnemigoDestruido:
                vista.alExplotarEnemigo(x, y, evento.valor == static_cast<int>(TipoEnemigo::Jefe));
                break;
            case TipoEvento::JugadorDestruido:
                vista.alExplotarJugador(x, y);
                break;
            case TipoEvento::JugadorHerido:
                vista.alRecibirGolpe();
                break;
            case TipoEvento::Dash:
                vista.alDash(x, y);
                break;
            case TipoEvento::CambioSector:
                vista.alCambiarSector(evento.valor);
                vista.centrarCamara(aPixeles(modelo.getJugador().getX()), aPixeles(modelo.getJugador().getY()));
                break;
            case TipoEvento::Pausa:
                vista.alPausar(evento.valor == 1);
                break;
            case TipoEvento::GameOver:
                vista.alGameOver();
                break;
            case TipoEvento::NaveEvoluciono:
                vista.mostrarBanner("NAVE NIVEL " + std::to_string(evento.valor + 1));
                vista.alClickMenu();
                break;
            case TipoEvento::ArmaMejorada:
                vista.mostrarBanner("NUEVA ARMA");
                vista.alClickMenu();
                break;
            case TipoEvento::DisparoEnemigo:
                vista.alDisparoEnemigo(x, y);   // sonido propio, con límite de frecuencia
                break;
            case TipoEvento::Victoria:
                vista.alVictoria();
                break;
            case TipoEvento::PickupRecogido:
                vista.alRecogerPickup(x, y, evento.valor);
                break;
            case TipoEvento::PickupSoltado:
                break;
            case TipoEvento::Combo:
                vista.alCombo(evento.valor);
                break;
        }
    }
    modelo.limpiarEventos();
}

void Game::actualizarCamara(double dt)
{
    const Player & jugador = modelo.getJugador();
    vista.actualizarCamara(aPixeles(jugador.getX()), aPixeles(jugador.getY()),
                           aPixeles(jugador.getVelocidadX()), aPixeles(jugador.getVelocidadY()),
                           static_cast<float>(dt));
}

DatosHUD Game::armarHUD() const
{
    DatosHUD d;
    d.puntos = modelo.getPuntos();
    d.sector = modelo.getSector();
    d.sectorMaximo = reglas::SECTOR_MAXIMO;
    d.vidas = modelo.getVidas();
    d.nave = static_cast<int>(modelo.getJugador().getNave());
    d.arma = static_cast<int>(modelo.getArma());
    d.bajasSector = modelo.getBajasEnSector();
    d.bajasNecesarias = reglas::BAJAS_POR_SECTOR;
    d.casco01 = static_cast<float>(modelo.getCasco() / modelo.getCascoMaximo());
    d.escudo01 = static_cast<float>(modelo.getEscudo() / reglas::ESCUDO_MAXIMO);
    d.combustible01 = static_cast<float>(modelo.getCombustible() / reglas::COMBUSTIBLE_MAXIMO);
    d.progreso01 = static_cast<float>(modelo.getProgresoSector());
    d.dash01 = static_cast<float>(modelo.getJugador().getDashListo());
    d.record = record;
    d.combo = modelo.getCombo();
    d.multiplicador = modelo.getMultiplicador();
    d.combo01 = static_cast<float>(modelo.getTiempoCombo01());
    d.armaExtra01 = static_cast<float>(modelo.getArmaExtra01());
    d.tieneMisil = modelo.tieneMisil();
    d.misil01 = static_cast<float>(modelo.getMisilListo());

    double ancho = modelo.getAncho();
    double largo = modelo.getLargo();
    d.jugadorX01 = static_cast<float>(modelo.getJugador().getX() / ancho);
    d.jugadorY01 = static_cast<float>(modelo.getJugador().getY() / largo);
    d.vistaAncho01 = static_cast<float>(1280.0 / PIXELES_POR_METRO / ancho);
    d.vistaAlto01 = static_cast<float>(720.0 / PIXELES_POR_METRO / largo);
    for (const auto & enemigo : modelo.getEnemigos())
    {
        d.radar.push_back({static_cast<float>(enemigo->getX() / ancho), static_cast<float>(enemigo->getY() / largo),
                           static_cast<int>(enemigo->getTipo())});
    }
    return d;
}

void Game::dibujar()
{
    const Player & jugador = modelo.getJugador();
    double vx = jugador.getVelocidadX();
    double vy = jugador.getVelocidadY();
    double rapidez = std::sqrt(vx * vx + vy * vy);

    // Motor: suena más fuerte cuanto más rápido va.
    bool jugando = estado == Estado::Jugando && !modelo.estaPausado();
    vista.setMotor(jugando ? static_cast<float>(std::min(1.0, rapidez / reglas::VELOCIDAD_MAXIMA)) : 0.0f);

    vista.limpiar();
    vista.dibujarFondo();
    vista.empezarMundo();

    if (estado != Estado::Menu)
    {
        for (const Pickup & pickup : modelo.getPickups())
        {
            vista.dibujarPickup(aPixeles(pickup.x), aPixeles(pickup.y), static_cast<int>(pickup.tipo),
                                static_cast<float>(pickup.vida / reglas::VIDA_PICKUP));
        }
        for (const auto & enemigo : modelo.getEnemigos())
        {
            bool alerta = enemigo->getEstado() == EstadoIA::Preparar;
            vista.dibujarEnemigo(aPixeles(enemigo->getX()), aPixeles(enemigo->getY()),
                                 static_cast<float>(enemigo->getAngulo() * RAD_A_GRADOS),
                                 static_cast<int>(enemigo->getTipo()),
                                 static_cast<float>(enemigo->getFraccionVida()), alerta,
                                 static_cast<float>(enemigo->getDestello()));
        }
        for (const auto & bala : modelo.getBalas())
        {
            vista.dibujarBala(aPixeles(bala->getX()), aPixeles(bala->getY()),
                              static_cast<float>(bala->getAngulo() * RAD_A_GRADOS),
                              static_cast<int>(bala->getTipo()), bala->esDelJugador(),
                              bala->getTipoEnemigo());
        }
    }
    if (estado == Estado::Jugando)
    {
        // Banking: cuánto se mueve de costado respecto de hacia donde mira (-1 a 1).
        double angulo = jugador.getAngulo();
        double lateral = (vx * std::cos(angulo) + vy * std::sin(angulo)) / reglas::VELOCIDAD_MAXIMA;
        vista.dibujarNave(aPixeles(jugador.getX()), aPixeles(jugador.getY()),
                          static_cast<float>(angulo * RAD_A_GRADOS),
                          static_cast<int>(jugador.getNave()), aPixeles(rapidez),
                          static_cast<float>(lateral), modelo.estaInvulnerable());
    }
    vista.dibujarEfectos();
    if (jugando && anterior.mouseActivo)
    {
        vista.dibujarMira(anterior.mouseX, anterior.mouseY);
    }

    if (estado == Estado::Menu)
    {
        vista.dibujarMenu(hayPartidaGuardada(), record);
    }
    else
    {
        vista.dibujarHUD(armarHUD());
        if (confirmandoSalida)
        {
            vista.dibujarConfirmarSalida();
        }
        else if (estado == Estado::GameOver)
        {
            vista.dibujarGameOver(modelo.getPuntos(), record, nuevoRecord);
        }
        else if (estado == Estado::Victoria)
        {
            vista.dibujarVictoria(modelo.getPuntos(), record, nuevoRecord);
        }
        else if (modelo.estaPausado())
        {
            vista.dibujarPausa();
        }
    }
    vista.mostrar();
}

// ---------------------------------------------------------------- guardar / cargar

bool Game::guardarPartida() const
{
    // Formato simple "clave valor", una por línea (lo arma partida::aTexto, en el Modelo).
    std::ofstream archivo(ARCHIVO_PARTIDA);
    if (!archivo)
    {
        return false;
    }
    archivo << partida::aTexto(modelo.getDatosPartida());
    return static_cast<bool>(archivo);
}

bool Game::hayPartidaGuardada() const
{
    // Solo cuenta si el archivo tiene algo que se entienda (uno vacío o roto no ofrece "continuar").
    DatosPartida datos;
    return partida::desdeTexto(leerArchivo(ARCHIVO_PARTIDA), datos);
}

bool Game::cargarPartida()
{
    DatosPartida datos;
    if (!partida::desdeTexto(leerArchivo(ARCHIVO_PARTIDA), datos))
    {
        return false;   // no existe, vacío o basura: se arranca una partida nueva
    }
    modelo.cargarPartida(datos);   // el Modelo además corrige valores fuera de rango
    return true;
}
