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
// Orbe y Multibala son de las armas nuevas (se dibujan con figuras de SFML, sin imagen).
// Rayo no es una bala: solo se usa como "valor" del evento Disparo (el rayo láser es instantáneo).
enum class TipoBala
{
    Laser = 0,
    Doble = 1,
    Plasma = 2,
    Misil = 3,
    Orbe = 4,
    Multibala = 5,
    Rayo = 6
};

// Las cuatro armas que el jugador elige con 1-4 (o Q / rueda del mouse).
// Cañón = el arma de la nave (láser, doble o plasma, según la nave). Las otras se desbloquean
// por puntos acumulados (reglas::PUNTOS_ARMA) y quedan desbloqueadas toda la partida.
enum class TipoArma
{
    Canon = 0,       // tecla 1: siempre disponible
    Rayo = 1,        // tecla 2: rayo láser continuo, pega a todo lo que está en la línea
    Orbe = 2,        // tecla 3: bola lenta y grande que atraviesa varios enemigos
    Multibala = 3    // tecla 4: abanico de balas, ideal cuando se juntan muchas naves
};
constexpr int CANTIDAD_ARMAS = 4;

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
    Nitro,              // x, y = dónde arrancó el nitro
    DisparoEnemigo,     // x, y = de dónde salió
    GameOver,
    Victoria,           // valor = puntos finales (ya con el bono por vidas)
    PickupRecogido,     // x, y = dónde; valor = TipoPickup
    PickupSoltado,      // x, y = dónde apareció; valor = TipoPickup
    Combo,              // valor = multiplicador nuevo (2, 3 o 4) cuando sube
    SaltoHiperespacio,  // empieza el salto al sector siguiente; valor = sector al que se va
    ArmaDesbloqueada,   // valor = TipoArma que se desbloqueó por puntos
    CambioArma,         // valor = TipoArma elegida
    SectorBloqueado     // llegaste arriba pero quedan naves; valor = cuántas faltan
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

// El rayo láser en este cuadro: un segmento desde la punta del cañón (metros).
struct RayoLaser
{
    bool activo = false;
    double x0 = 0.0;
    double y0 = 0.0;
    double x1 = 0.0;
    double y1 = 0.0;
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
