#ifndef MODELO_H
#define MODELO_H

#include <box2d/box2d.h>
#include <memory>
#include <random>
#include <utility>
#include <vector>
#include "Tipos.h"
#include "Player.h"
#include "Enemy.h"
#include "Bullet.h"
#include "Constantes.h"

// Box2D avisa los choques en medio de Step(); acá solo los anotamos
// y el Modelo los resuelve después (no se puede destruir cuerpos dentro de Step).
class ListenerContactos : public b2ContactListener
{
    public:
        std::vector<std::pair<Entidad *, Entidad *>> choques;

        void BeginContact(b2Contact * contacto) override;
};

// MODELO: dueño del b2World y de todas las reglas. Solo std + Box2D:
// ni SFML ni iostream, así se puede probar con Tau sin abrir ventana.
// No sabe de sonidos, dibujos ni cámara: deja eventos (getEventos) para que el
// Controlador se los traduzca a la Vista.
//
// Mundo: cada sector es un mapa de ancho x largo metros (más grande que la pantalla).
// El jugador arranca abajo y avanza hacia arriba; no hay "envoltura": los bordes frenan.
// El sector se completa al llegar arriba o al derribar BAJAS_POR_SECTOR enemigos.
class Modelo
{
    private:
        double ancho;   // metros
        double largo;   // metros

        // El orden importa: el mundo se declara antes que las entidades,
        // así se destruye después que ellas.
        b2World mundo;
        ListenerContactos listener;

        std::unique_ptr<Player> jugador;
        std::vector<std::unique_ptr<Enemy>> enemigos;
        std::vector<std::unique_ptr<Bullet>> balas;
        std::vector<Pickup> pickups;
        std::vector<EventoModelo> eventos;

        int sector = 1;
        int puntos = 0;
        int vidas;
        int enemigosDestruidos = 0;
        int bajasEnSector = 0;
        int proximoJefe;
        double combustible;
        double casco;
        double escudo;
        double tiempoSinDanio = 0.0;
        double invulnerable = 0.0;
        bool pausado = false;
        bool gameOver = false;
        bool victoria = false;
        bool aparicionesActivas = true;
        TipoBala arma = TipoBala::Laser;

        double enfriamientoDisparo = 0.0;
        double enfriamientoMisil = 0.0;
        double armaExtra = 0.0;          // s que le quedan al pickup de arma
        double tiempoOleada = reglas::PRIMERA_OLEADA;
        int oleadasEnSector = 0;
        double anguloOleada = 0.0;       // gira en cada oleada para repartir por dónde entran
        int combo = 0;                   // bajas seguidas
        double tiempoCombo = 0.0;        // s que quedan para seguir el combo
        std::mt19937 azar;

        void lanzarOleada();
        b2Vec2 puntoDeAparicion(double angulo) const;
        void agregarEnemigo(double x, double y, TipoEnemigo tipo);
        void actualizarEnemigos(double dt);
        void actualizarMisiles();
        void actualizarPickups(double dt);
        void soltarPickup(double x, double y, TipoEnemigo tipo);
        void recoger(const Pickup & pickup);
        void actualizarArma();
        void sumarPuntos(long long cantidad);
        void resolverChoques();
        void danarJugador(double danio, double desdeX, double desdeY);
        void perderVida();
        void derribar(Enemy & enemigo);
        void borrarDestruidos();
        void limitarAlMapa();
        void revisarProgreso();
        void empezarSector(int nuevo);
        void emitir(TipoEvento tipo, double x = 0.0, double y = 0.0, int valor = 0);
        bool fueraDelMapa(const Entidad & entidad, double margen) const;
        double xInicial() const;
        double yInicial() const;

    public:
        // semilla fija = partida reproducible (tests). 0 = al azar.
        Modelo(double anchoMetros = 72.0, double largoMetros = 480.0, unsigned int semilla = 0);

        // --- Órdenes (las da el Controlador según la Entrada) ---
        void mover(double dx, double dy);            // -1..1 en cada eje, direcciones de pantalla
        void apuntarA(double x, double y);           // punto del mundo (mouse), en metros
        void apuntarSegunMovimiento();               // sin mouse: la nariz mira hacia donde vas
        void dash();
        void disparar();
        void dispararMisil();                        // clic derecho (solo la Nave 3)
        void alternarPausa();
        void actualizar(double dt);
        void reiniciar();
        void cargarPartida(const DatosPartida & datos);
        void setAparicionesActivas(bool activas);    // para tests y la demo: sin oleadas

        // Para tests: agrega un enemigo / un pickup donde se pide (sin topes de dificultad).
        void agregarEnemigoParaPrueba(double x, double y, TipoEnemigo tipo);
        void agregarPickupParaPrueba(double x, double y, TipoPickup tipo);
        void sumarPuntosParaPrueba(long long cantidad);
        void herirJugadorParaPrueba(double danio);   // como una bala enemiga que viene de arriba

        // --- Consultas (el Controlador las convierte en números para la Vista) ---
        const Player & getJugador() const;
        const std::vector<std::unique_ptr<Enemy>> & getEnemigos() const;
        const std::vector<std::unique_ptr<Bullet>> & getBalas() const;
        const std::vector<Pickup> & getPickups() const;
        const std::vector<EventoModelo> & getEventos() const;
        void limpiarEventos();

        int getSector() const;
        int getPuntos() const;
        int getVidas() const;
        int getEnemigosDestruidos() const;
        int getBajasEnSector() const;
        double getCombustible() const;   // 0 a 100
        double getCasco() const;         // 0 a 100
        double getEscudo() const;        // 0 a 50
        double getProgresoSector() const;   // 0 a 1 (lo que más avanzó: distancia o bajas)
        bool estaInvulnerable() const;
        bool estaPausado() const;
        bool esGameOver() const;
        bool esVictoria() const;
        TipoBala getArma() const;         // la que dispara ahora (la de la nave, o una mejor con el pickup)
        double getArmaExtra01() const;    // 0 a 1: cuánto le queda al pickup de arma
        bool tieneMisil() const;          // Nave 3
        double getMisilListo() const;     // 0 a 1
        double getCascoMaximo() const;    // depende de la nave
        int getCombo() const;
        int getMultiplicador() const;     // 1 a MULTIPLICADOR_MAXIMO
        double getTiempoCombo01() const;  // 0 a 1: cuánto falta para que se corte el combo
        int getMaximoEnPantalla() const;  // tope de enemigos vivos del sector actual
        int enemigosPorOleada() const;    // cuántos trae la próxima oleada (rampa de dificultad)
        int getOleadasEnSector() const;
        double getAncho() const;
        double getLargo() const;
        DatosPartida getDatosPartida() const;
};

#endif
