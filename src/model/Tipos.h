#ifndef TIPOS_H
#define TIPOS_H

// MODELO: tipos chiquitos que usa todo el Modelo. Sin SFML ni iostream.
// El Controlador los pasa a la Vista como int (static_cast<int>), así la Vista
// no necesita incluir nada del Modelo.

// Las tres naves del jugador (assets/naves/nave_nivel1..3.png).
enum class TipoNave
{
    Nivel1 = 0,   // inicial
    Nivel2 = 1,   // primera evolución (por puntos)
    Nivel3 = 2    // segunda evolución (por puntos + enemigos derribados)
};

// Los tres niveles de enemigo. El orden sigue el README:
// básico (común), jefe (equivale a la Nave 2) y élite, el "tercer enemigo" (equivale a la Nave 3).
enum class TipoEnemigo
{
    Basico = 0,   // assets/enemigos/enemigo_basico.png
    Jefe = 1,     // assets/enemigos/jefe1.png
    Elite = 2     // assets/enemigos/enemigo_elite.png
};

// Mejoras de las balas del jugador (assets/balas/bala_jugador_1..4_*.png).
enum class TipoBala
{
    Laser = 0,
    Doble = 1,
    Plasma = 2,
    Misil = 3
};

// Qué es cada cuerpo de Box2D (se guarda en el userData del cuerpo).
enum class TipoEntidad
{
    Jugador,
    Enemigo,
    Bala
};

// Cosas que pasaron en el último actualizar(). El Modelo solo avisa;
// el Controlador las lee y le pide a la Vista el sonido o la animación que toque.
enum class TipoEvento
{
    Disparo,            // x, y = punta del cañón; valor = TipoBala
    EnemigoDestruido,   // x, y = dónde explotó; valor = TipoEnemigo
    JugadorDestruido,   // x, y = dónde explotó; valor = vidas que quedan
    JugadorHerido,      // x, y = dónde le pegaron; valor = daño
    CambioSector,       // valor = sector nuevo (1..3)
    NaveEvoluciono,     // valor = TipoNave nueva
    ArmaMejorada,       // valor = TipoBala nueva
    Pausa,              // valor = 1 si quedó pausado, 0 si se reanudó
    Dash,               // x, y = dónde arrancó el impulso
    DisparoEnemigo,     // x, y = de dónde salió
    GameOver,
    Victoria,           // valor = puntos finales (ya con el bono por vidas)
    PickupRecogido,     // x, y = dónde; valor = TipoPickup
    PickupSoltado,      // x, y = dónde apareció; valor = TipoPickup
    Combo               // valor = multiplicador nuevo (2, 3 o 4) cuando sube
};

// Lo que suelta un enemigo al morir. Dura poco (reglas::VIDA_PICKUP) y se junta pasando por encima.
enum class TipoPickup
{
    Casco = 0,         // repara el casco
    Combustible = 1,   // carga combustible
    Escudo = 2,        // llena el escudo
    Arma = 3           // un rato con el arma del nivel siguiente
};

// Los pickups no necesitan física: son datos simples que el Modelo mueve y revisa por distancia.
struct Pickup
{
    TipoPickup tipo = TipoPickup::Casco;
    double x = 0.0;          // metros
    double y = 0.0;
    double vida = 0.0;       // segundos que le quedan
};

struct EventoModelo
{
    TipoEvento tipo;
    double x = 0.0;   // metros
    double y = 0.0;   // metros
    int valor = 0;
};

// Lo mínimo para guardar la partida en un archivo de texto (lo escribe el Controlador).
struct DatosPartida
{
    int sector = 1;
    int puntos = 0;
    int vidas = 3;
    int enemigosDestruidos = 0;
    int nave = 0;   // TipoNave como int
    int arma = 0;   // TipoBala como int
    double combustible = 100.0;
};

#endif
