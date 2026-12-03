# Guía del código de Orbit Fall (para entenderlo y defenderlo en el oral)

Autor: Camilo Ortiz Bagalá · Programación 2 · C++17 + SFML 3 + Box2D 2.4.2.
Todo lo que está acá se verificó contra el código real (nombres de archivos, clases y funciones). Cuando digo "mirá `Game::ejecutar`" es porque ahí está de verdad.

**Cómo usar esta guía:** leé primero el *Panorama* y *MVC*. Después, el recorrido por archivo. Al final están las preguntas típicas del profe con respuestas cortas para repasar la noche anterior.

Diagramas (PNG en `docs/diagramas/`, código Mermaid al lado de cada uno y también en esta guía):

| Diagrama | PNG | Fuente |
|---|---|---|
| Arquitectura MVC | [01_arquitectura_mvc.png](diagramas/01_arquitectura_mvc.png) | [01_arquitectura_mvc.mmd](diagramas/01_arquitectura_mvc.mmd) |
| Clases | [02_clases.png](diagramas/02_clases.png) | [02_clases.mmd](diagramas/02_clases.mmd) |
| Bucle por cuadro | [03_bucle_por_cuadro.png](diagramas/03_bucle_por_cuadro.png) | [03_bucle_por_cuadro.mmd](diagramas/03_bucle_por_cuadro.mmd) |
| Estados del juego | [04_estados_del_juego.png](diagramas/04_estados_del_juego.png) | [04_estados_del_juego.mmd](diagramas/04_estados_del_juego.mmd) |
| IA de los enemigos | [05_ia_enemigos.png](diagramas/05_ia_enemigos.png) | [05_ia_enemigos.mmd](diagramas/05_ia_enemigos.mmd) |
| Estructura de carpetas | [06_estructura_carpetas.png](diagramas/06_estructura_carpetas.png) | [06_estructura_carpetas.mmd](diagramas/06_estructura_carpetas.mmd) |

---

## 1. El panorama general

Orbit Fall es un shooter espacial arcade. Manejás una nave por **3 sectores**; cada sector es una franja vertical de **72 × 480 metros** (`reglas::ANCHO_MUNDO`, `reglas::LARGO_SECTOR`) que recorrés hacia arriba. Los enemigos aparecen en oleadas alrededor de la cámara. Se pasa de sector al llegar arriba o al derribar 25 enemigos (`BAJAS_POR_SECTOR`). Si completás el sector 3, ganás.

El programa tiene **tres piezas** más un `main`:

- **Modelo** (`src/model/`): las reglas y el estado. Usa Box2D para las posiciones, las velocidades y detectar choques. No sabe que existe una ventana.
- **Vista** (`src/view/`): dibuja y hace sonar. Usa SFML. No sabe que existe el Modelo.
- **Controlador** (`src/controller/Game.*`): tiene el bucle, y es el único que conoce a los dos.
- **`src/main.cpp`**: crea las tres piezas y las conecta.

![Estructura de carpetas](diagramas/06_estructura_carpetas.png)

```mermaid
flowchart LR
  R["<b>orbit_fall/</b>"]

  R --> SRC["<b>src/</b><br/>código C++17"]
  R --> TEST["<b>test/</b><br/>test_modelo.cpp (51 tests)<br/>test_limites.cpp (24 tests)"]
  R --> TAU["<b>tau/</b><br/>framework de tests (solo headers)"]
  R --> ASSETS["<b>assets/</b><br/>rutas relativas: assets/..."]
  R --> DOCS["<b>docs/</b><br/>GUIA_CODIGO.md<br/>diagramas/ · capturas/"]
  R --> RAIZ["<b>en la raíz</b><br/>orbit_fall.cbp · tests.cbp<br/>README_GITHUB.md · README.md (diseño)<br/>COMPILAR.md · .gitignore"]

  SRC --> MAIN["<b>main.cpp</b><br/>solo cablea Vista + Modelo + Game"]
  SRC --> CTRL["<b>controller/</b> · CONTROLADOR<br/>Game.h/.cpp · Entrada.h"]
  SRC --> MOD["<b>model/</b> · MODELO (std + Box2D)<br/>Modelo · Player · Enemy · Bullet · Entidad<br/>IAEnemigo · Partida<br/>Constantes.h · Tipos.h · Geometria.h"]
  SRC --> VIEW["<b>view/</b> · VISTA (SFML)<br/>Vista · Background · Estrellas<br/>Animaciones · AudioManager · Rutas.h"]

  ASSETS --> A1["naves/ · enemigos/ · balas/ · ui/"]
  ASSETS --> A2["backgrounds/ (fotos NASA)"]
  ASSETS --> A3["fonts/ (OFL)"]
  ASSETS --> A4["audio/sfx · audio/music<br/>CREDITOS_AUDIO.txt"]

  GEN["<b>NO se suben (.gitignore)</b><br/>bin/ · obj/ · *.layout · *.depend<br/>partida_guardada.txt · record.txt<br/>orbit_fall_registro.txt"]
  R -.-> GEN

  style R fill:#1d2b3a,stroke:#ffd23f,stroke-width:3px,color:#fff
  style CTRL fill:#2b2410,stroke:#ffd23f,stroke-width:2px,color:#fff
  style MOD fill:#0d2a44,stroke:#00f0ff,stroke-width:2px,color:#fff
  style VIEW fill:#2a1038,stroke:#ff00e5,stroke-width:2px,color:#fff
  style MAIN fill:#1d2b3a,stroke:#ffd23f,stroke-width:2px,color:#fff
  style GEN fill:#2b1010,stroke:#ff4040,stroke-width:2px,stroke-dasharray:6 4,color:#fff
```

---

## 2. MVC según Santiago, y por qué cada regla

![Arquitectura MVC](diagramas/01_arquitectura_mvc.png)

```mermaid
flowchart TB
  MAIN["<b>main.cpp</b><br/>Solo cablea: crea Vista, Modelo y Game<br/>y llama a juego.ejecutar().<br/>Cero reglas de juego."]

  subgraph C["CONTROLADOR · Game"]
    CT["Dueño del bucle principal.<br/>dt con std::chrono, <b>tope 0.05 s</b>.<br/>Traduce Entrada en órdenes al Modelo.<br/>Traduce eventos del Modelo en llamadas a la Vista.<br/>Le pasa a la Vista solo números."]
  end

  subgraph M["MODELO · reglas y estado"]
    MD["<b>Solo std + Box2D</b><br/>Sin SFML. Sin iostream.<br/>b2World, cuerpos, IA, puntos, sectores.<br/>Metros y segundos. Coordenadas del mundo.<br/>Se prueba con Tau, sin ventana."]
  end

  subgraph V["VISTA · la única que usa SFML"]
    VD["Ventana, sf::View (cámara), parallax,<br/>sprites, HUD, sonido, música.<br/>Recibe <b>números</b> (píxeles, grados, ints):<br/>nunca ve objetos del Modelo.<br/>Devuelve la Entrada (struct sin SFML)."]
  end

  TESTS["<b>tests.cbp</b> · Tau<br/>75 tests solo del Modelo"]

  MAIN -->|"crea y conecta"| C
  C -->|"mover, apuntarA, disparar, dash,<br/>actualizar(dt)"| M
  M -->|"getters + getEventos()"| C
  C -->|"dibujarEnemigo(x, y, ...), dibujarHUD(DatosHUD),<br/>alDisparar(), alExplotarEnemigo()"| V
  V -->|"leerEntrada() → Entrada"| C
  TESTS -.->|"prueba"| M
  M ~~~ V
  NOTA["Modelo y Vista no se conocen entre sí:<br/>todo pasa por el Controlador"]
  M ~~~ NOTA ~~~ V

  classDef main fill:#1d2b3a,stroke:#ffd23f,stroke-width:2px,color:#fff
  classDef test fill:#2a1038,stroke:#ff00e5,stroke-width:2px,color:#fff
  class MAIN main
  class TESTS test
  style C fill:#2b2410,stroke:#ffd23f,stroke-width:2px,color:#ffe9a8
  style M fill:#0d2a44,stroke:#00f0ff,stroke-width:2px,color:#bfefff
  style V fill:#2a1038,stroke:#ff00e5,stroke-width:2px,color:#ffd0f7
```

| Regla | Por qué existe (lo que tenés que poder decir) | Dónde se ve en el código |
|---|---|---|
| **El Modelo no incluye SFML ni `iostream`.** | Así el Modelo se prueba sin abrir ventana ni imprimir nada (tests rápidos y repetibles). Si mañana cambiás SFML por otra biblioteca, el Modelo no se toca. | Los `#include` de `src/model/*.h` son solo `<box2d/box2d.h>`, `<vector>`, `<random>`, etc. |
| **La Vista es la única que usa SFML.** | Concentra todo lo que depende de la biblioteca gráfica en un lugar. | `Vista.h` incluye `<SFML/Graphics.hpp>`; `Game.h` no. |
| **La Vista recibe números, no objetos del Modelo.** | Si la Vista conociera `Enemy`, quedarían acopladas: cambiar una rompería la otra. Con números, la Vista solo sabe dibujar "una nave en x, y con ángulo a". | `Vista::dibujarEnemigo(float x, float y, float anguloGrados, int tipoEnemigo, float vida01, bool alerta, float destello01)` |
| **La Vista devuelve la entrada en un struct propio sin SFML.** | El Controlador no necesita saber qué tecla es qué en SFML. | `struct Entrada` en `controller/Entrada.h`, la llena `Vista::leerEntrada()`. |
| **El Controlador tiene el bucle y mide `dt` con `std::chrono`, con tope 0,05 s.** | Un único dueño del tiempo. El tope evita que, si la ventana se congela, el juego "salte" (balas atravesando enemigos, etc.). | `Game::ejecutar()`. |
| **Modelo y Vista no se conocen entre sí.** | Todo pasa por el Controlador: es el único punto donde se traduce de un mundo al otro. | `Game::armarHUD`, `Game::reenviarEventos`, `Game::dibujar`. |
| **`main` solo cablea.** | Si `main` tuviera lógica, no se podría probar ni reutilizar. | `src/main.cpp`. |

**Cómo se comunica el Modelo hacia afuera si no conoce la Vista:** con **eventos**. El Modelo anota en un vector `eventos` lo que pasó (`TipoEvento::Disparo`, `EnemigoDestruido`, `JugadorHerido`, `CambioSector`, `Victoria`...) con `Modelo::emitir(...)`. Después el Controlador los lee con `getEventos()`, le pide a la Vista el sonido o la animación que toque (`Game::reenviarEventos`) y los borra con `limpiarEventos()`. Es una variante simple del patrón Observer sin callbacks.

---

## 3. Recorrido por `main.cpp`

Archivo corto, a propósito:

1. `RegistroEnArchivo` (solo `#ifdef _WIN32`): como los targets de Windows son aplicaciones de ventana (sin consola), redirige `std::cerr` y `sf::err()` a `orbit_fall_registro.txt` con `rdbuf`. Se restaura en el destructor (RAII).
2. `Vista vista(1280, 720, "Orbit Fall");` crea la ventana.
3. `vista.cargarRecursos();` carga texturas, fuentes, audio. Si falta algo, lo anota en el registro, el menú avisa y el juego sigue.
4. Con `ORBIT_CON_BOX2D` definido (targets `Juego-*`): `Modelo modelo(reglas::ANCHO_MUNDO, reglas::LARGO_SECTOR); Game juego(modelo, vista); juego.ejecutar();`
5. Sin `ORBIT_CON_BOX2D` (targets `Demo-*`): una demo mínima sin Modelo (nave con WASD, sonido de disparo), para probar SFML, rutas y audio sin tener Box2D.

Pregunta clásica: *¿por qué `Game` recibe referencias y no crea el Modelo y la Vista?* Porque así `main` decide qué piezas usar (inyección de dependencias): por ejemplo, un `Modelo` con otro tamaño de mapa o una semilla fija.

---

## 4. El Controlador: `Game` y el bucle

![Bucle por cuadro](diagramas/03_bucle_por_cuadro.png)

```mermaid
sequenceDiagram
  autonumber
  participant G as Game (Controlador)
  participant V as Vista (SFML)
  participant M as Modelo (Box2D)

  Note over G: while (vista.estaAbierta())
  G->>V: procesarEventos()
  Note right of V: pollEvent: cerrar, FocusLost
  G->>G: dt = std::chrono::steady_clock<br/>if (dt > 0.05) dt = 0.05
  G->>V: leerEntrada()
  V-->>G: Entrada (teclas, mouse ya en coords del mundo)
  Note over G: según el estado:<br/>procesarMenu / procesarJuego / procesarFinDePartida
  opt estado = Jugando
    G->>M: mover(dx, dy), apuntarA(x, y), dash(), disparar(), dispararMisil()
    G->>M: actualizar(dt)
    Note right of M: oleadas, IA de enemigos, balas,<br/>b2World.Step, resolverChoques,<br/>pickups, revisarProgreso
    G->>M: getEventos()
    M-->>G: disparo, explosión, golpe, sector, combo...
    G->>V: alDisparar(), alExplotarEnemigo(), alCambiarSector()...
    G->>M: limpiarEventos()
    G->>M: esGameOver() / esVictoria()
    M-->>G: estado → terminarPartida(GameOver o Victoria)
  end
  G->>V: actualizarAnimaciones(dt)
  G->>V: actualizarCamara(x, y, vx, vy, dt)
  G->>V: limpiar(), dibujarFondo(), empezarMundo()
  G->>M: getPickups(), getEnemigos(), getBalas(), getJugador()
  M-->>G: posiciones en metros
  G->>V: dibujarPickup / dibujarEnemigo / dibujarBala / dibujarNave<br/>(x 30 → píxeles, rad → grados, enum → int)
  G->>V: dibujarEfectos(), dibujarMira()
  G->>V: dibujarHUD(DatosHUD) + menú / pausa / game over / victoria
  G->>V: mostrar()
```

`Game::ejecutar()` (en `Game.cpp`), en orden:

```cpp
while (vista.estaAbierta())
{
    vista.procesarEventos();                       // cerrar ventana, FocusLost
    auto ahora = std::chrono::steady_clock::now();
    double dt = std::chrono::duration<double>(ahora - anteriorTiempo).count();
    anteriorTiempo = ahora;
    if (dt > DT_MAXIMO) dt = DT_MAXIMO;            // 0.05 s
    Entrada entrada = vista.leerEntrada();
    switch (estado) { /* procesarMenu / procesarJuego / procesarFinDePartida */ }
    anterior = entrada;
    if (estado == Estado::Jugando) {
        modelo.actualizar(dt);
        reenviarEventos();
        if (modelo.esGameOver())  terminarPartida(Estado::GameOver);
        else if (modelo.esVictoria()) terminarPartida(Estado::Victoria);
    }
    vista.actualizarAnimaciones(dt);
    actualizarCamara(dt);
    dibujar();
}
```

**`dt` con `std::chrono`:** `steady_clock` es un reloj monótono (no salta si cambian la hora del sistema). `dt` es el tiempo real que tardó el cuadro anterior en segundos. Todo el movimiento se escala con `dt` (velocidad × dt), así el juego va igual a 30 que a 144 FPS. El tope de 0,05 s es `Game::DT_MAXIMO` (y el Modelo se protege solo con `reglas::DT_MAXIMO`, por si lo llaman mal).

**"Recién apretada":** como `leerEntrada` devuelve el estado de la tecla *ahora* (60 veces por segundo), para acciones de un solo disparo (pausa, dash, confirmar) el Controlador guarda la `Entrada anterior` y usa `recienApretada(ahora, antes)` = `ahora && !antes`. Si no, P pausaría y despausaría en cada cuadro.

**Estados** (`enum class Estado { Menu, Jugando, GameOver, Victoria }`). La pausa y la confirmación de salida **no** son estados del enum: son `modelo.estaPausado()` y el booleano `confirmandoSalida`.

![Estados del juego](diagramas/04_estados_del_juego.png)

```mermaid
flowchart LR
  INI(("inicio")) --> MENU
  MENU["<b>MENÚ</b><br/>procesarMenu"]
  MENU -->|"ENTER: partida nueva<br/>C: continuar (si hay archivo)"| SECTOR
  MENU -->|"ESC: cierra el juego"| FIN(("cierra"))

  subgraph JUGANDO["JUGANDO · procesarJuego + modelo.actualizar(dt)"]
    direction LR
    SECTOR["<b>Sector n</b><br/>oleadas, combate,<br/>progreso 0 → 100 %"]
    PAUSA["<b>PAUSA</b><br/>modelo.estaPausado()"]
    CONF["<b>CONFIRMAR SALIDA</b><br/>confirmandoSalida = true"]
    SECTOR -->|"progreso 100 % y n &lt; 3:<br/>empezarSector(n + 1)<br/>fundido, fondo y música nuevos"| SECTOR
    SECTOR -->|"P o ventana sin foco"| PAUSA
    PAUSA -->|"P (nunca solo)"| SECTOR
    SECTOR -->|"ESC"| CONF
    PAUSA -->|"ESC"| CONF
    CONF -->|"N o ESC:<br/>vuelve a como estaba"| SECTOR
  end

  CONF -->|"ENTER o S:<br/>guarda partida_guardada.txt"| FIN
  SECTOR -->|"vidas = 0"| GO["<b>GAME OVER</b><br/>récord, R / ENTER"]
  SECTOR -->|"sector 3 completo<br/>(bono 500 x vida)"| VIC["<b>VICTORIA</b><br/>récord, R / ENTER"]
  GO -->|"R o ENTER"| SECTOR
  VIC -->|"R o ENTER"| SECTOR
  GO -->|"ESC: vuelve al menú"| MENU
  VIC -->|"ESC: vuelve al menú"| MENU

  style MENU fill:#10243a,stroke:#00f0ff,stroke-width:2px,color:#fff
  style GO fill:#2b1010,stroke:#ff4040,stroke-width:2px,color:#fff
  style VIC fill:#10301a,stroke:#39ff88,stroke-width:2px,color:#fff
  style CONF fill:#2b2410,stroke:#ffd23f,stroke-width:2px,color:#fff
  style PAUSA fill:#2a1038,stroke:#ff00e5,stroke-width:2px,color:#fff
  style JUGANDO fill:#0f1a2b,stroke:#3b6a8f,stroke-width:2px,color:#e8f6ff
```

- `procesarMenu`: Enter → `empezarPartida(false)`; C → `empezarPartida(true)` si `hayPartidaGuardada()`; Escape → `vista.cerrar()`.
- `procesarJuego`: maneja `confirmandoSalida`, el auto-pausa por `entrada.perdioFoco`, Escape, P, y traduce la `Entrada` a órdenes: `modelo.mover(dx, dy)`, `apuntarA(...)` o `apuntarSegunMovimiento()`, `dash()`, `disparar()`, `dispararMisil()`.
- `procesarFinDePartida`: R o Enter → `empezarPartida(false)`; Escape → `volverAlMenu()`.
- `terminarPartida(fin)`: pone el estado, compara con el récord y, si lo superó, `guardarRecord()`.

**Conversión de unidades:** el Modelo trabaja en **metros**; la Vista en **píxeles**. `Game::PIXELES_POR_METRO = 30.0` y `Game::aPixeles(double metros)`. Ángulos: el Modelo usa radianes, la Vista grados (`RAD_A_GRADOS`).

**`armarHUD()`** arma un `DatosHUD` (struct de la Vista con solo números): puntos, sector, vidas, barras de casco/escudo/combustible en 0..1, combo, radar de enemigos...

---

## 5. `Entrada` y `Vista::leerEntrada`

`controller/Entrada.h` define un `struct Entrada` de booleanos (`izquierda`, `derecha`, `arriba`, `abajo`, `disparar`, `dash`, `misil`, `pausa`, `salir`, `confirmar`, `cancelar`, `reintentar`, `continuar`, `perdioFoco`) y el mouse (`mouseActivo`, `mouseX`, `mouseY`). **No incluye SFML**, por eso vive en `controller/` y lo comparten Vista y Controlador.

`Vista::leerEntrada() const`:

- Usa `sf::Keyboard::isKeyPressed` y `sf::Mouse::isButtonPressed` (estado "en este momento", no eventos).
- **`ventana.hasFocus()`:** `isKeyPressed` lee el teclado de todo el sistema, así que si la ventana no tiene el foco se devuelve una `Entrada` vacía (si no, el juego reaccionaría a teclas apretadas en otra aplicación).
- `perdioFoco` sale de `Vista::procesarEventos()` cuando llega un `sf::Event::FocusLost`; el Controlador lo usa para pausar solo (y **no** despausa al volver).
- **Mouse en coordenadas del mundo:** `ventana.mapPixelToCoords(sf::Mouse::getPosition(ventana), camara)` convierte el píxel de pantalla a la posición real en el mapa, teniendo en cuenta la cámara. `mouseActivo` es true si hiciste clic o moviste el mouse en los últimos 6 s; si no, la nave apunta hacia donde se mueve.

---

## 6. El Modelo

![Diagrama de clases](diagramas/02_clases.png)

```mermaid
classDiagram
  direction TB

    class Game {
      -Modelo& modelo
      -Vista& vista
      -Estado estado
      -Entrada anterior
      -bool confirmandoSalida
      -int record
      -bool nuevoRecord
      +PIXELES_POR_METRO = 30
      +DT_MAXIMO = 0.05
      +ejecutar()
      -procesarMenu(Entrada)
      -procesarJuego(Entrada)
      -procesarFinDePartida(Entrada)
      -reenviarEventos()
      -actualizarCamara(dt)
      -armarHUD() DatosHUD
      -dibujar()
      -guardarPartida() bool
    }
    class Entrada {
      +bool izquierda, derecha, arriba, abajo
      +bool disparar, dash, misil
      +bool pausa, salir, confirmar, cancelar
      +bool reintentar, continuar, perdioFoco
      +bool mouseActivo
      +float mouseX, mouseY
    }

    class Modelo {
      -b2World mundo
      -vector~unique_ptr~Enemy~~ enemigos
      -vector~unique_ptr~Bullet~~ balas
      -unique_ptr~Player~ jugador
      -vector~Pickup~ pickups
      +actualizar(dt)
      +mover(dx, dy)
      +apuntarA(x, y)
      +disparar()
      +dispararMisil()
      +dash()
      +alternarPausa()
      +getEventos() vector~EventoModelo~
      +limpiarEventos()
      +reiniciar()
      +cargarPartida(DatosPartida)
    }
    class Entidad {
      #b2Body* cuerpo
      #bool destruida
      +getX() getY() getAngulo()
      +marcarDestruida()
    }
    class Player {
      -TipoNave nave
      +setDireccion(dx, dy)
      +intentarDash() bool
      +siguienteVelocidad()$ b2Vec2
      +actualizar(dt, conCombustible)
      +evolucionar(TipoNave)
      +empujar(vx, vy)
    }
    class Enemy {
      -TipoEnemigo tipo
      -int vida
      -IAEnemigo ia
      +actualizar(Percepcion, dt) ComandoIA
      +recibirDanio(int) bool
    }
    class Bullet {
      -TipoBala tipo
      -bool delJugador
      +actualizar(dt)
      +setObjetivo(x, y)
      +getDanio() int
    }
    class IAEnemigo {
      -EstadoIA estado
      +pensar(Percepcion, dt) ComandoIA
      +faseJefe(fraccionVida)$ int
    }
    class Partida {
      <<namespace>>
      +aTexto(DatosPartida)
      +desdeTexto(texto, datos) bool
      +recordDesdeTexto(texto) int
    }
    class ListenerContactos {
      +choques
      +BeginContact(b2Contact*)
    }

    class Vista {
      -sf::RenderWindow ventana
      -sf::View camara
      -sf::View vistaHUD
      +leerEntrada() Entrada
      +actualizarCamara(x, y, vx, vy, dt)
      +dibujarEnemigo(...)
      +dibujarHUD(DatosHUD)
      +alExplotarEnemigo(x, y, grande)
    }
    class Background {
      +cambiarA(ruta, fundidoNegro)
      +setParallax(u, v)
    }
    class Estrellas {
      +dibujar(destino, centro, velocidad)
    }
    class AudioManager {
      +reproducir(Sfx)
      +reproducirMusica(Pista)
      +setMotor(intensidad)
      +setVolumenMaestro(v)
    }
    class Animaciones {
      +agregarExplosion()
      +dibujarLlama()
    }

  Game --> Modelo : ordena y consulta
  Game --> Vista : le pasa números
  Vista ..> Entrada : devuelve
  Game ..> Entrada : lee
  Modelo *-- Player
  Modelo *-- Enemy
  Modelo *-- Bullet
  Modelo *-- ListenerContactos
  Entidad <|-- Player
  Entidad <|-- Enemy
  Entidad <|-- Bullet
  Enemy *-- IAEnemigo
  Game ..> Partida : guardar y récord
  Vista *-- Background
  Vista *-- Estrellas
  Vista *-- AudioManager
  Vista *-- Animaciones

  class Game:::ctrl
  class Entrada:::ctrl
  class Modelo:::mod
  class Entidad:::mod
  class Player:::mod
  class Enemy:::mod
  class Bullet:::mod
  class IAEnemigo:::mod
  class Partida:::mod
  class ListenerContactos:::mod
  class Vista:::vis
  class Background:::vis
  class Estrellas:::vis
  class AudioManager:::vis
  class Animaciones:::vis
  classDef ctrl fill:#2b2410,stroke:#ffd23f,stroke-width:2px,color:#fff
  classDef mod fill:#0d2a44,stroke:#00f0ff,stroke-width:2px,color:#fff
  classDef vis fill:#2a1038,stroke:#ff00e5,stroke-width:2px,color:#fff
```

### 6.1 Box2D: mundo, cuerpos, listener y unidades

- **`b2World mundo`** vive dentro de `Modelo`, sin gravedad (`b2Vec2(0, 0)`: es el espacio). Se declara **antes** que las entidades para que se destruya **después** que ellas (el orden de los miembros importa).
- **Unidades:** Box2D trabaja en **metros, kilogramos y segundos**, y funciona bien con objetos de 0,1 a 10 m. Por eso el Modelo usa metros (la nave mide 1,2 × 1,4 m: `MEDIO_ANCHO_NAVE`, `MEDIO_ALTO_NAVE`) y el Controlador convierte con **30 píxeles = 1 metro**. Una pantalla de 1280 × 720 px muestra ~42,7 × 24 m.
- **Coordenadas:** `x` a la derecha, `y` hacia **abajo** (como la pantalla). Ángulo 0 = apunta arriba; positivo = sentido horario. La dirección de un ángulo `a` es `(sen a, -cos a)`.
- **Cuerpos:** todos son `b2_dynamicBody` con `fixedRotation = true` (el ángulo lo maneja el Modelo, no la física). Jugador: caja (`b2PolygonShape::SetAsBox`). Enemigos y balas: círculos (`b2CircleShape`). Las balas tienen `bullet = true` (detección continua para que no atraviesen a alta velocidad).
- **Todas las fixtures son sensores** (`isSensor = true`): Box2D avisa que se tocaron pero no los hace rebotar. Lo usamos como **detector de colisiones y integrador de movimiento**, no para física de rebotes.
- **Filtros de colisión** (`categoria::JUGADOR`, `ENEMIGO`, `BALA_JUGADOR`, `BALA_ENEMIGA`, en `Entidad.h`, con `categoryBits`/`maskBits`): la bala del jugador solo choca con enemigos, la bala enemiga solo con el jugador; el jugador con enemigos y balas enemigas. Las balas no chocan entre sí ni con quien las tiró.
- **`userData`:** `Entidad` guarda `this` en `cuerpo->GetUserData().pointer` (constructor de `Entidad`). Así, desde un `b2Contact` se recupera la entidad con `Entidad::desdeCuerpo(b2Body*)`.
- **`ListenerContactos : public b2ContactListener`** (en `Modelo.h`): en `BeginContact` solo **anota** el par en `choques`. **No se pueden destruir cuerpos dentro de `Step()`**, así que el Modelo los resuelve después en `Modelo::resolverChoques()` (daño, `marcarDestruida`, puntos) y recién en `borrarDestruidos()` se destruyen los `b2Body`.
- **`mundo.Step(dt, 8, 3)`** (8 iteraciones de velocidad, 3 de posición) con el `dt` ya recortado.

### 6.2 `Modelo` (`Modelo.h/.cpp`)

Es el dueño de todo: `jugador` (`unique_ptr<Player>`), `enemigos` y `balas` (`vector<unique_ptr<...>>`), `pickups`, `eventos`, puntos, vidas, sector, casco, escudo, combustible, combo, el `std::mt19937 azar` (semilla fija en los tests → partidas reproducibles).

Tres grupos de funciones públicas:

- **Órdenes:** `mover`, `apuntarA`, `apuntarSegunMovimiento`, `dash`, `disparar`, `dispararMisil`, `alternarPausa`, `actualizar(dt)`, `reiniciar`, `cargarPartida`.
- **Consultas:** `getJugador`, `getEnemigos`, `getBalas`, `getPickups`, `getPuntos`, `getVidas`, `getSector`, `esGameOver`, `esVictoria`...
- **Para pruebas:** `agregarEnemigoParaPrueba`, `agregarPickupParaPrueba`, `sumarPuntosParaPrueba`, `herirJugadorParaPrueba`, `setAparicionesActivas`.

**`Modelo::actualizar(dt)`** (el corazón; orden real):
1. Si está en pausa, game over, victoria o `dt` no es válido (0, negativo, NaN) → no hace nada. Si `dt` es enorme, se recorta a `reglas::DT_MAXIMO`.
2. Baja los enfriamientos, el combo y el arma extra; `actualizarArma()`.
3. Combustible (moverse gasta) y `jugador->actualizar(dt, hayCombustible)`.
4. Recarga de escudo si hace 3 s que no te pegan.
5. Oleadas: `tiempoOleada -= dt` y, al llegar a 0, `lanzarOleada()`.
6. `actualizarEnemigos(dt)` (la IA piensa y dispara), `actualizarMisiles()`, y cada bala `actualizar(dt)`.
7. `mundo.Step(...)` y `limitarAlMapa()` (el borde frena la nave; **no hay envoltura**).
8. `resolverChoques()`, `borrarDestruidos()`, `actualizarPickups(dt)`, `revisarProgreso()` (cambio de sector, evolución de nave, victoria).

**Daño:** `danarJugador` → primero absorbe el escudo y después el casco; la nave sale despedida (`EMPUJE_GOLPE_JUGADOR`); si el casco llega a 0 → `perderVida()` (casco y escudo llenos, **1,5 s de invulnerabilidad**, el combo se corta); sin vidas → `gameOver`.

**Puntos:** `sumarPuntos(long long)` trabaja en 64 bits con tope en `PUNTOS_MAXIMOS` (9.999.999): el contador **nunca desborda ni da la vuelta**. Al derribar un enemigo (`derribar`), el combo suma puntos × multiplicador.

**Progreso de sector:** `getProgresoSector()` = el mayor entre lo recorrido hacia arriba y `bajasEnSector / 25`. Al llegar a 1,0: si no es el sector 3, `empezarSector(sector + 1)` (limpia enemigos, balas y pickups, llena el combustible, emite `CambioSector`); si es el 3, `victoria = true` con bono de 500 puntos por vida (`BONO_POR_VIDA`).

**Oleadas (`lanzarOleada`)**: cantidad = `enemigosPorOleada()` (arranca en `OLEADA_INICIAL[sector-1]` y suma 1 cada 2 oleadas hasta `OLEADA_MAXIMA`), respetando el tope `MAXIMO_EN_PANTALLA`. Jefe cada 500 puntos (si no hay otro vivo), élites desde el sector 2. Se reparten **parejo en un círculo** alrededor del jugador (360° / cantidad), y el círculo gira 137,5° (`GIRO_ENTRE_OLEADAS`, el "ángulo de oro") en cada oleada, así nunca entran todos por el mismo lado (`puntoDeAparicion`).

### 6.3 `Entidad`, `Player`, `Enemy`, `Bullet`

- **`Entidad`** (base): guarda el `b2Body*` y el flag `destruida`. Da `getX/getY/getAngulo/getVelocidad`. `getTipoEntidad()` es virtual puro (`Jugador`, `Enemigo`, `Bala`). Es lo que se guarda en el `userData`.
- **`Player`**: movimiento **arcade**. `Player::siguienteVelocidad(velocidad, direccion, dt, vmax)` es una función **estática pura** (sin Box2D) que acelera hacia `dirección × vmax` con `ACELERACION` y, sin input, frena con `exp(-AMORTIGUACION·dt)`. Por ser pura se prueba con Tau sin mundo. `setDireccion` **sanea** la entrada (NaN o infinito → 0, y se acota a -1..1). El dash (`intentarDash`, `VELOCIDAD_DASH`, `ENFRIAMIENTO_DASH`, `COSTO_DASH`) es un impulso corto. La **puntería suave** hace girar la nariz con suavizado exponencial (`SUAVIZADO_PUNTERIA`) sin pasar de `VELOCIDAD_GIRO`. `evolucionar(TipoNave)` cambia de nave; `getVelocidadMaxima()`, `getEnfriamientoDisparo()`, `getCascoMaximo()`, `getArmaBase()` leen las tablas por nave de `Constantes.h`.
- **`Enemy`**: tiene `tipo`, `vida`, `destello` (para el *hit flash*) y una `IAEnemigo ia`. `Enemy::actualizar(percepcion, dt)` le pregunta a la IA qué quiere hacer y aplica el movimiento con **steering** (se acerca a la velocidad deseada con aceleración limitada, por eso las curvas son suaves; con `comando.directo` aplica la velocidad sin suavizar: embestida y esquive).
- **`Bullet`**: una bala del jugador o enemiga, con `tiempoRestante` (vida) y tipo (`Laser`, `Doble`, `Plasma`, `Misil`). El misil tiene un objetivo (`setObjetivo`) y dobla hacia él como mucho `GIRO_MISIL` rad/s. `getDanio()` lee `reglas::DANIO_BALA[tipo]`.

### 6.4 `IAEnemigo` (`IAEnemigo.h/.cpp`)

Es el cerebro y es **matemática pura**: `ComandoIA pensar(const Percepcion & p, double dt)`. Recibe lo que el enemigo percibe (`Percepcion`: su posición y velocidad, las del jugador, fracción de vida, vecinos, balas del jugador cercanas) y devuelve lo que quiere hacer (`ComandoIA`: velocidad deseada, ángulo de mirada, ángulos de disparo, cuántos básicos invocar). **No toca Box2D**, por eso se prueba pasándole datos inventados.

Cada tipo tiene su **máquina de estados** (`enum class EstadoIA`; `cambiarEstado` reinicia `tiempoEnEstado`):

![IA de enemigos](diagramas/05_ia_enemigos.png)

```mermaid
flowchart LR
  subgraph B["BÁSICO · zigzag y ametralla"]
    direction LR
    B1(["Acercarse<br/>avanza en zigzag (seno)"])
    B2(["Ametrallar<br/>se mueve de costado a ~10 m<br/>dispara con anticipación cada 1.8 s"])
    B1 -->|"distancia &lt; 12 m"| B2
    B2 -->|"distancia &gt; 16 m"| B1
  end

  subgraph E["ÉLITE · orbita y esquiva"]
    direction LR
    E1(["Orbitar<br/>círculo de radio 9 m<br/>ráfagas de 3 tiros"])
    E2(["Esquivar<br/>paso lateral rápido 0.3 s"])
    E1 -->|"una bala tuya pasa a &lt; 1.6 m<br/>en los próximos 0.6 s"| E2
    E2 -->|"pasaron 0.3 s<br/>(invierte el giro)"| E1
  end

  subgraph J["JEFE · fases por vida"]
    direction LR
    J1(["Flotar<br/>delante tuyo, abanico<br/>de 5 balas (7 en fase 3)"])
    J2(["Preparar 0.6 s<br/>se frena y titila rojo"])
    J3(["Embestir 0.8 s<br/>17 m/s hacia donde estabas"])
    J4(["Recuperar 0.7 s"])
    J1 -->|"fase 2 o 3 y<br/>enfriamiento listo"| J2
    J2 --> J3 --> J4 --> J1
    J1 -.->|"fase 2 o 3: invoca<br/>2 básicos cada 6-7 s"| J1
  end

  F["Fase del jefe por vida:<br/>1 si &gt; 66 %  ·  2 si 33-66 %  ·  3 si &lt; 33 %"]
  S["Todos suman <b>separación</b> con sus vecinos<br/>y la cadencia depende del sector<br/>(x1.5, x1.2, x1)"]
  J ~~~ F
  E ~~~ S

  style B fill:#2b1710,stroke:#ff8a50,stroke-width:2px,color:#ffd9c4
  style E fill:#2a1038,stroke:#ff00e5,stroke-width:2px,color:#ffd0f7
  style J fill:#2b1010,stroke:#ff4040,stroke-width:2px,color:#ffd0d0
```

- **Básico** (`pensarBasico`): *Acercarse* (zigzag con `sin`) → *Ametrallar* a ~10 m (`DISTANCIA_PREFERIDA_BASICO`), moviéndose de costado → si te alejás más de 16 m (`DISTANCIA_ACERCARSE`) vuelve a acercarse.
- **Élite** (`pensarElite`): *Orbitar* a 9 m → si `balaPorPegar()` detecta una bala tuya que va a pasar a menos de `RADIO_ESQUIVE` (1,6 m) en los próximos `ANTICIPACION_ESQUIVE` (0,6 s) → *Esquivar* 0,3 s perpendicular a la bala → vuelve a orbitar para el otro lado. Dispara **ráfagas de 3**.
- **Jefe** (`pensarJefe`): `faseJefe(fraccionVida)` = 1 (>66 %), 2 (33–66 %) o 3 (<33 %). *Flotar* delante tuyo con abanico de 5 balas (7 en fase 3). Desde la fase 2: *Preparar* (se frena y titila) → *Embestir* (17 m/s hacia donde estabas) → *Recuperar*, e **invoca** 2 básicos cada 6–7 s.
- **Puntería con anticipación** (`geo::apuntarConAnticipacion`, en `Geometria.h`): resuelve la intersección entre la bala (velocidad conocida) y el blanco moviéndose (ecuación cuadrática) para apuntar adelante. Si no hay solución, apunta directo.
- **Separación** (`separacion`): los enemigos se empujan entre sí (`SEPARACION` = 2,8 m) para no amontonarse.
- La **semilla** solo decide el lado y el desfasaje iniciales: misma semilla, mismo comportamiento (determinismo para los tests). `setFactorCadencia` hace que el sector 1 dispare más lento que el 3.

### 6.5 `Partida` (`Partida.h/.cpp`): guardar, cargar y récord

Convierte la partida y el récord a **texto y desde texto**, sin tocar archivos (abrir y escribir el archivo lo hace el Controlador: así el Modelo sigue sin `iostream` y se puede probar con textos rotos).

- `partida::aTexto(DatosPartida)`: líneas "clave valor" (`sector 2`, `puntos 840`, `vidas`, `enemigosDestruidos`, `nave`, `arma`, `combustible`).
- `partida::desdeTexto(texto, datos)`: lee lo que entiende, ignora el resto, **corrige** valores fuera de rango (`corregir`: sector 1..3, vidas 1..9, puntos 0..máximo, combustible 0..100) y devuelve `false` si no hay ni un dato válido.
- `recordATexto` / `recordDesdeTexto`: un solo número; roto o vacío → 0.
- En `Game`: `guardarPartida()` / `cargarPartida()` / `hayPartidaGuardada()` hacen el I/O con `std::ifstream` / `std::ofstream` sobre `partida_guardada.txt` y `record.txt`.

### 6.6 `Constantes.h`: todos los números en un solo lugar

Namespace `reglas`, con **unidades y comentarios**. Si el profe pregunta "¿por qué esa velocidad?", se cambia ahí y se ve el efecto. Algunos para recordar:

| Qué | Valor |
|---|---|
| Mapa | 72 × 480 m; sector se pasa con 25 bajas o llegando arriba |
| Nave 1 / 2 / 3 | vel. 15 / 16,5 / 18 m/s · disparo cada 0,16 / 0,14 / 0,12 s · casco 100 / 125 / 150 |
| Evolución | Nave 2 con 400 pts; Nave 3 con 1500 pts **y** 60 enemigos |
| Armas | láser (daño 1) → doble (2 balas) → plasma (daño 2) + misil (daño 4) |
| Enemigos (básico / jefe / élite) | vida 2 / 30 / 8 · puntos 10 / 80 / 100 |
| Balas | tuyas 30 m/s, enemigas 11 m/s (se pueden esquivar) |
| Invulnerable | 1,5 s al perder una vida; 0,4 s entre golpes |
| Combo | ventana 2 s; x2 a 4 bajas, x3 a 8, x4 a 12 |
| Pickups | 12 % básico, 35 % élite, 100 % jefe; duran 8 s; imán a 4,5 m |
| `DT_MAXIMO` | 0,05 s |

---

## 7. La Vista

### 7.1 `Vista` (`Vista.h/.cpp`)

Es la única que usa SFML. Tiene:

- `sf::RenderWindow ventana`, **dos `sf::View`**: `camara` (sigue a la nave por el mapa) y `vistaHUD` (fija, para HUD y menús).
- Texturas (naves, enemigos, balas, HUD, marcos), fuentes (Orbitron para títulos, Share Tech Mono para datos), `Background fondo`, `Estrellas`, `AudioManager audio`, `Animaciones animaciones`.
- **Orden de dibujo por cuadro** (lo respeta `Game::dibujar`): `limpiar()` → `dibujarFondo()` (en pantalla) → `empezarMundo()` (a partir de acá se dibuja con la cámara) → pickups, enemigos, balas, nave → `dibujarEfectos()` → `dibujarMira()` → `dibujarHUD(DatosHUD)` (vista fija) → carteles → `mostrar()`.
- **Reacciones a eventos** (las llama el Controlador): `alDisparar`, `alExplotarEnemigo(x, y, grande)`, `alRecibirGolpe`, `alCambiarSector`, `alVictoria`, `alRecogerPickup`, `alCombo`... Ahí se mezclan sonido + animación + sacudón (`temblor`).
- **Si falta un archivo:** `cargarRecursos()` marca `faltanRecursos`, el menú lo avisa y el juego sigue (no se cae).

### 7.2 Cámara con `sf::View` y parallax

`Vista::actualizarCamara(objetivoX, objetivoY, vx, vy, dt)`:

1. El objetivo es la nave **más un poco hacia adelante** (`+ velocidad × 0,25`).
2. Suavizado exponencial independiente del FPS: `suavizado = 1 - exp(-6·dt)`; `centro += (objetivo - centro) * suavizado`.
3. **Clamp** para no mostrar fuera del mapa (`std::clamp` entre `medio` y `tamMundo - medio`).
4. Calcula `u` y `v` (-1..1: dónde está la cámara dentro del mapa) y llama `fondo.setParallax(u, v)`.

**Parallax:** el fondo se corre **al revés y mucho menos** que la cámara (por eso parece lejano). `Estrellas` agrega 3 capas con `FACTOR_CAPA = {0.12, 0.3, 0.65}`: cuanto más lejos, más lento. Con la nave rápida, las estrellas se estiran.

### 7.3 `Background`: escalado y crossfade

- Cada foto de la NASA tiene un tamaño distinto, así que se escala **"cubriendo"** la ventana sin deformar: `escala = max(anchoVentana / anchoImagen, altoVentana / altoImagen)`, centrada (`dibujarCubriendo`).
- `cambiarA(ruta, fundidoNegro)`: el fondo nuevo abajo y el viejo encima con alpha 255 → 0 en 0,5 s (`DURACION_CROSSFADE`), medido con un `sf::Clock`. Al cambiar de sector se usa con fundido a negro (0,25 s) para tapar el salto de la cámara (`Vista::alCambiarSector`).

### 7.4 `AudioManager`

- Cada efecto se carga una vez en un `sf::SoundBuffer`; hay **un `sf::Sound` por canal** (así un disparo no corta una explosión). En SFML 3 `sf::Sound` no tiene constructor vacío: por eso van en `std::optional<sf::Sound>` y se crean después de cargar. **Los buffers se declaran antes que los sonidos** porque tienen que vivir más.
- La música usa `sf::Music` (streaming desde el archivo).
- **Volumen final** = 100 × `volumenMaestro` × volumen de la tabla (`VOLUMEN_SFX`, `VOLUMEN_MUSICA`; la tabla "Volúmenes" del README de diseño).
- **Límite de frecuencia:** `INTERVALO_MINIMO` + un `sf::Clock ultimaVez` por sonido: el disparo enemigo suena como mucho ~8 veces por segundo (0,12 s) para que 10 enemigos no suenen como una ametralladora.
- El sonido del motor (`setMotor(intensidad)`) hace loop y su volumen depende de la velocidad de la nave.
- No se puede copiar (`= delete`) porque los `sf::Sound` apuntan a los buffers de este objeto.

### 7.5 `Animaciones` y `Estrellas`

`Animaciones` son efectos **de mentira**: el Modelo no se entera. Llama del motor que crece con la velocidad, idle (la nave flota y la llama late), *banking* (la nave se inclina al moverse de costado), fogonazo + retroceso al disparar, explosión (anillo que se expande), estela del dash. Todo depende de números que le llegan por `setEstadoNave(velocidad, inclinacion)`, `agregarExplosion`, `agregarFogonazo`.

### 7.6 Marcos 9-slice (`Vista::dibujarPanel`)

Los marcos neón del Kenney UI Pack tienen un tamaño fijo, pero los paneles del HUD tienen distinto tamaño. **9-slice** corta la imagen en una grilla de 3×3: las **esquinas** (margen `m`) no se estiran, los **bordes** se estiran en un solo eje y el **centro** en los dos. Se arma un `sf::VertexArray` de 9 pedazos (18 triángulos) con coordenadas de textura y de pantalla, y se dibuja con `RenderStates::texture`. Así el borde no se deforma aunque el panel sea enorme.

---

## 8. Dificultad y progresión (los números del README)

| Qué | Sector 1 | Sector 2 | Sector 3 |
|---|---|---|---|
| Respiro inicial | 3 s | 3 s | 3 s |
| Entre oleadas (`INTERVALO_OLEADA`) | 6 s | 5 s | 4,2 s |
| Primera oleada (`OLEADA_INICIAL`) | 2 | 3 | 4 |
| Máx. por oleada (`OLEADA_MAXIMA`) | 4 | 5 | 7 |
| Vivos a la vez (`MAXIMO_EN_PANTALLA`) | 6 | 8 | 11 |
| Cadencia enemiga (`FACTOR_CADENCIA_ENEMIGA`) | ×1,5 | ×1,2 | ×1 |

Más: élites desde el sector 2 (`SECTOR_ELITE`), jefe cada 500 puntos, nave 2 a los 400 puntos y nave 3 a los 1500 puntos + 60 bajas. La idea: el sector 1 es tranquilo y se pone picante de a poco.

---

## 9. Archivos que escribe el juego

| Archivo | Cuándo | Contenido |
|---|---|---|
| `partida_guardada.txt` | Esc → Enter/S al salir | "clave valor" por línea (`Partida::aTexto`). Si está vacío o roto, el menú no ofrece "continuar". |
| `record.txt` | Al terminar una partida con récord nuevo | Un número. Roto → 0. |
| `orbit_fall_registro.txt` | Solo Windows, siempre | Avisos de `std::cerr` y de SFML (archivo que no carga, etc.). |

Los tres están en `.gitignore`.

---

## 10. Tests con Tau

[Tau](https://github.com/jasmcaus/tau) es un framework de tests de **solo headers** (carpeta `tau/`, licencia MIT). Se usan `TEST(Grupo, nombre) { ... }`, `CHECK_EQ`, `CHECK_TRUE`, `CHECK_FALSE`, `CHECK_LE`, `REQUIRE_EQ`... y `TAU_MAIN()` (en `test_modelo.cpp`) genera el `main`. Como Tau no trae "casi igual" para decimales, se definió `CHECK_NEAR(a, b, tolerancia)`.

**Cómo correrlos**

- Code::Blocks: `tests.cbp` → target `Tests` (consola) → Build and run.
- Terminal: `g++ -std=c++17 -isystem . -Isrc/model test/*.cpp src/model/*.cpp -lbox2d -o tests && ./tests` → `SUCCESS: 75 test suites passed`.

**Qué hay (75 tests; corren en ~2 s)**

| Archivo / grupo | Tests | Qué verifica |
|---|---|---|
| `test_modelo.cpp` · Modelo | 11 | Estado inicial, disparo y enfriamiento, pausa, oleadas con el tiempo, nave directa hacia arriba, borde sin envoltura, dash, escudo antes que casco, guardar/cargar |
| Movimiento | 4 | Aceleración sin pasarse del máximo, llega a vmax en < 0,25 s, frena rápido, la diagonal no es más rápida |
| Sector | 2 | El progreso sube al avanzar; llegar arriba pasa de sector |
| Enemigos | 2 | Puntos por tipo; una bala derriba y suma |
| IA | 8 | Puntería con anticipación, básico se acerca y ametralla, misma semilla → mismo comportamiento, élite esquiva (y no esquiva balas lejanas), fases del jefe, abanico/embestida/invocación, separación |
| Dificultad | 7 | Respiro inicial, rampa de oleadas, tope en pantalla, spawn repartido, invulnerabilidad, balas enemigas más lentas, cadencia por sector |
| Victoria | 3 | Sector 3 completo = victoria con bono; sectores 1 y 2 no; reiniciar vuelve a cero |
| Naves | 4 | Evolución por puntos, Nave 3 pide puntos **y** bajas, stats por nave, misil solo de la Nave 3 y persigue |
| Pickups | 5 | Casco, escudo, combustible, arma temporal, desaparecen e imán, el jefe siempre suelta |
| Combo | 2 | Multiplica y se corta con el tiempo; tope |
| Sensación | 3 | Empuje y destello del enemigo, nave despedida, puntería suave |
| `test_limites.cpp` · Estrés | 3 | 200 enemigos + lluvia de balas sin NaN; balas se limpian solas; enemigos lejanos desaparecen |
| Extremos | 5 | `dt` 0/negativo/NaN/inf/enorme; todas las teclas a la vez; spam de dash; sin combustible → media máquina |
| Bordes | 4 | Puntaje sin desborde; esquinas del mapa; sin vidas = game over y reiniciar deja todo nuevo; vidas nunca < 0 |
| Sesión | 2 | Un bot juega 12 minutos simulados sin romper topes; misma semilla = partida idéntica |
| IABorde | 5 | Jugador encima del enemigo (sin NaN), bala justo en el radio de esquive, bala que ya pasó, puntería sin solución, ángulos enormes |
| Archivo | 5 | Ida y vuelta, vacío/basura, valores locos, `cargarPartida` corrige imposibles, récord roto |

**Por qué se puede testear tanto:** el Modelo no depende de SFML, es determinista con semilla fija, y funciones como `Player::siguienteVelocidad` o `IAEnemigo::pensar` son puras.

---

## 11. Cómo agregar…

### Un enemigo nuevo
1. `Tipos.h`: agregar el valor a `enum class TipoEnemigo` (y mirar que los arrays `[3]` de `Constantes.h` pasen a `[4]`).
2. `Constantes.h`: sumar vida, puntos, velocidad, aceleración y radio en `VIDA_ENEMIGO`, `PUNTOS_ENEMIGO`, `VELOCIDAD_ENEMIGO`, `ACELERACION_ENEMIGO`, `RADIO_ENEMIGO`, y `PROBABILIDAD_PICKUP`.
3. `IAEnemigo`: agregar los estados que necesite a `EstadoIA`, un `pensarNuevo(...)` y un `case` en `IAEnemigo::pensar`.
4. `Modelo::lanzarOleada`: decidir cuándo aparece.
5. Vista: sprite en `assets/enemigos/`, ruta en `Rutas.h` (`ENEMIGOS`), textura en `Vista` (`texEnemigos`, `ALTO_ENEMIGO`) y bala enemiga si corresponde (`BALAS_ENEMIGAS`).
6. Test en `test/test_modelo.cpp` (grupo `IA` o `Enemigos`).

### Un arma nueva
1. `Tipos.h`: valor nuevo en `TipoBala`.
2. `Constantes.h`: `DANIO_BALA`, y cómo se consigue (`ARMA_NAVE` o un pickup).
3. `Modelo::disparar` (ahí `Doble` crea 2 balas; copiá ese patrón) y `Modelo::actualizarArma`.
4. `Bullet`: velocidad y vida según el tipo (`crearCuerpoBala` y el constructor).
5. Vista: imagen en `assets/balas/`, ruta en `Rutas.h` (`BALAS_JUGADOR`), textura en `Vista::texBalasJugador`.
6. Test en el grupo `Naves` o `Sensacion`.

### Un sonido nuevo
1. Poner el `.ogg` en `assets/audio/sfx/` y anotarlo en `CREDITOS_AUDIO.txt` con su licencia.
2. `AudioManager.h`: valor nuevo en `enum class Sfx` (antes de `Cantidad`), y un valor en `VOLUMEN_SFX` y en `INTERVALO_MINIMO` (en el mismo orden).
3. `Rutas.h`: agregar la ruta al array `SFX` en el mismo orden del enum.
4. Un evento nuevo si lo dispara el Modelo: `TipoEvento` en `Tipos.h`, `emitir(...)` en el Modelo, y un `case` en `Game::reenviarEventos` que llame a un `Vista::alAlgo()`.
5. Actualizar el cuadro de volúmenes del `README.md`.

---

## 12. Preguntas probables del profe (con respuesta corta)

1. **¿Por qué MVC?** Para separar reglas (Modelo), presentación (Vista) y coordinación (Controlador). Permite probar el Modelo sin ventana y cambiar la parte gráfica sin tocar las reglas.
2. **¿Qué pasa si agrego `#include <SFML/...>` en el Modelo?** Rompe la regla: el Modelo deja de ser testeable sin SFML y se acopla a la biblioteca gráfica. Por eso `tests.cbp` ni siquiera linkea SFML.
3. **¿Cómo se entera la Vista de que explotó un enemigo si no conoce el Modelo?** El Modelo emite un `EventoModelo` (`EnemigoDestruido`); `Game::reenviarEventos` lo traduce a `vista.alExplotarEnemigo(x, y, grande)`.
4. **¿Por qué `dt` y por qué el tope de 0,05 s?** `dt` hace que el movimiento no dependa de los FPS. El tope evita saltos si la ventana se congela (arrastrarla, un breakpoint): si no, las balas atravesarían enemigos y los enemigos se teletransportarían.
5. **¿Por qué `std::chrono::steady_clock`?** Es monótono: no retrocede ni salta si cambian la hora del sistema.
6. **¿Por qué 30 píxeles por metro?** Box2D está pensado para objetos de 0,1 a 10 m; en píxeles andaría mal. Con 30 px/m una pantalla de 1280×720 muestra ~42,7×24 m. Está en `Game::PIXELES_POR_METRO`.
7. **¿Para qué usan Box2D si no hay rebotes?** Para el movimiento (velocidades), la detección de colisiones (broadphase y filtros por categoría) y las balas de alta velocidad (`bullet = true`). Las fixtures son sensores: avisan el contacto pero no lo resuelven físicamente; las reglas (daño, puntos) las resuelve el Modelo.
8. **¿Por qué no se destruyen los cuerpos dentro del `b2ContactListener`?** Box2D no permite modificar el mundo durante `Step()`. El listener solo anota los choques (`choques`) y `resolverChoques()` + `borrarDestruidos()` los procesan después.
9. **¿Cómo se relaciona un `b2Body` con tu `Enemy`?** Con el `userData` del cuerpo: `Entidad` guarda `this` al construirse, y `Entidad::desdeCuerpo` lo recupera.
10. **¿Cómo funciona la IA del élite?** Máquina de estados Orbitar ↔ Esquivar. En cada cuadro calcula, para cada bala tuya, el instante de máxima cercanía (`t = dot(pos - posBala, vel) / |vel|²`); si en 0,6 s pasa a menos de 1,6 m, esquiva perpendicular durante 0,3 s.
11. **¿Cómo apuntan los enemigos?** Con anticipación: resuelven una ecuación cuadrática para encontrar dónde se cruzan la bala (velocidad constante) y el jugador (velocidad conocida). Si no hay solución, apuntan directo.
12. **¿Cómo evitás que todos los enemigos entren por el mismo lado?** Reparto parejo en un círculo (360° / cantidad), con un giro de 137,5° en cada oleada (`GIRO_ENTRE_OLEADAS`), más un poco de azar.
13. **¿Cómo hacés la cámara?** Dos `sf::View`: una sigue a la nave (suavizado exponencial, anticipación de 0,25 s, clamp a los bordes del mapa) y otra fija para el HUD. El mouse se convierte con `mapPixelToCoords` usando la vista de la cámara.
14. **¿Cómo es el parallax?** El fondo se desplaza al revés y mucho menos que la cámara (`Background::setParallax`), y las estrellas tienen 3 capas con distinto factor (`Estrellas::FACTOR_CAPA`).
15. **¿Cómo se hace el 9-slice?** Se corta la textura en 3×3 pedazos; las esquinas no se estiran, los bordes se estiran en un eje y el centro en los dos, con un `sf::VertexArray` (`Vista::dibujarPanel`).
16. **¿Cómo se guarda la partida?** `Partida::aTexto` genera "clave valor" por línea y `Game::guardarPartida` lo escribe con `std::ofstream`. Al leer, `Partida::desdeTexto` corrige lo que esté fuera de rango y devuelve `false` si no entiende nada. El Modelo no hace I/O.
17. **¿Qué pasa si el archivo está corrupto?** No se rompe: se ignoran las líneas que no se entienden, los valores locos se corrigen, y si no hay ningún dato válido el menú no ofrece "continuar". Hay tests (grupo `Archivo`).
18. **¿Cómo evitás que el puntaje desborde?** `sumarPuntos(long long)` suma en 64 bits y recorta a `PUNTOS_MAXIMOS` (9.999.999) antes de guardar en `int`.
19. **¿Qué testean y por qué confían en eso?** 75 tests de Tau sobre el Modelo: reglas, IA, dificultad, naves, pickups, combo, victoria, y de límites (200 enemigos, `dt` absurdos, todas las teclas, sesiones de 12 minutos simuladas y deterministas, archivos rotos). Corren en ~2 s sin ventana.
20. **¿Por qué los números están en `Constantes.h`?** Para ajustar la dificultad en un solo lugar y poder explicar cada valor (todos tienen unidad y comentario); evita "números mágicos" repartidos por el código.
21. **¿Cómo se pausa si la ventana pierde el foco?** `Vista::procesarEventos` detecta `sf::Event::FocusLost` y marca `focoPerdido`; `leerEntrada` lo devuelve en `perdioFoco`; `procesarJuego` llama a `modelo.alternarPausa()`. Al volver no se despausa solo.
22. **¿Cómo hiciste para que no abra la consola en Windows?** Los targets `Juego-*` y `Demo-*` son "GUI application" (`<Option type="0" />` en el `.cbp`, que agrega `-mwindows`). Como así no hay consola, `main.cpp` redirige `std::cerr` y `sf::err()` a `orbit_fall_registro.txt`.
23. **¿Qué es el *banking* y el *hit flash*?** Son efectos visuales: la nave se inclina al moverse de costado (`Animaciones::getInclinacionGrados`) y el enemigo se ve blanco 0,08 s cuando le pegan (`Enemy::getDestello`). El Modelo solo guarda el número; la Vista decide cómo dibujarlo.

---

*Generado el 3 de diciembre de 2026 (hora de Argentina, UTC-3) a partir del código de la ronda 2.*
