# Orbit Fall

**Shooter espacial arcade en C++17 con SFML 3, Box2D y arquitectura MVC.**
Proyecto final de Programación 2, hecho por **Camilo Ortiz Bagalá**.

El documento de diseño del juego (concepto, audio, volúmenes, IA, tablas de dificultad) está en [docs/DISENO.md](docs/DISENO.md).

![Menú de Orbit Fall](docs/capturas/menu.png)

## De qué se trata

Pilotás una nave por tres sectores del espacio, sobre fondos reales de la NASA. Los enemigos entran en oleadas desde todos los lados: los básicos zigzaguean y ametrallan, los élite orbitan y esquivan tus balas, y los jefes embisten e invocan refuerzos. Tu nave evoluciona sola con el puntaje (láser → doble → plasma + misil teledirigido), juntás pickups, encadenás combos y, si llegás al final del sector 3, ganás.

![Jugando en el sector 1](docs/capturas/juego.png)

![Nave 3 con plasma, sector 3](docs/capturas/nave3_plasma_misil.png)

## Características

- 3 sectores con dificultad progresiva (cantidad de enemigos, cadencia de tiro y tope en pantalla por sector). Para pasar de sector hay que **derribar todas las naves** (25 por sector); después viene un **salto al hiperespacio** (estrellas que se estiran en líneas de luz y flash blanco).
- Pantalla de **bienvenida** animada y pantalla de **controles** (se puede saltear).
- Mapa más grande que la pantalla, **sin envoltura**: la cámara sigue a la nave, no sale del mapa y el fondo se mueve con parallax.
- Controles arcade: la nave va directo hacia donde apretás; el tiro sale **exacto hacia la mira** del mouse (cursor oculto, mira neón).
- 3 tipos de enemigo con IA de máquinas de estados: **básico** (zigzag y ametralla), **élite** (orbita, esquiva balas, ráfagas) y **jefe** (3 fases, embestida, invoca básicos). Todos apuntan con anticipación.
- 3 naves que evolucionan por puntaje, cada una con más velocidad, cadencia y casco, y 3 armas (láser, doble, plasma) más un **misil teledirigido**.
- **4 armas elegibles** con 1-4, Q o la rueda: cañón, **rayo láser** (250 pts), **orbe** perforante (600 pts) y **multibala** en abanico (1200 pts).
- Pickups (casco, combustible, escudo, arma), **combo x2/x3/x4**, **nitro**, combustible, escudo que se recarga.
- Sensación de juego: sacudón de cámara, destello al golpear, retroceso, invulnerabilidad corta al perder una vida.
- Pantallas de menú, pausa (también automática si la ventana pierde el foco), confirmación de salida, game over y **victoria**.
- Partida guardada (`partida_guardada.txt`) y récord (`record.txt`) en archivos de texto.
- HUD neón con minimapa/radar, marcos 9-slice del Kenney UI Pack, fuentes Orbitron y Share Tech Mono.
- Música por sector y efectos de sonido (todo CC0).
- 99 tests automáticos con Tau, incluyendo pruebas de estrés y sesiones largas simuladas.

![Victoria](docs/capturas/victoria.png)

## Controles

| Acción | Teclado / mouse |
|---|---|
| Mover | `W` `A` `S` `D` o flechas |
| Apuntar | Mouse (sin mouse, la nariz mira hacia donde te movés) |
| Disparar | Clic izquierdo o `Espacio` (mantener = ráfaga) |
| Nitro (1,8 s de velocidad x2,2; gasta combustible; recarga 3,5 s) | `Shift` |
| Elegir arma (cañón / rayo / orbe / multibala) | `1` `2` `3` `4` · `Q` o rueda del mouse: la siguiente desbloqueada |
| Misil teledirigido (solo Nave 3) | Clic derecho o `E` |
| Pausa | `P` (también se pausa sola si la ventana pierde el foco; no se despausa sola) |
| Salir | `Esc` → confirmar con `Enter` o `S` (guarda la partida) / cancelar con `N` o `Esc` |
| Bienvenida | `Enter` ver los controles · `Esc` ir directo al menú |
| Controles | `Enter` / `Esc` / `T` volver al menú |
| Menú | `Enter` jugar · `C` continuar la partida guardada · `T` controles · `Esc` cerrar |
| Game over / victoria | `R` o `Enter` jugar de nuevo · `Esc` volver al menú |

## Cómo compilar en Windows

Herramientas usadas:

- **Code::Blocks 25.03** con **MinGW GCC 14.2 (UCRT)**, C++17
- **SFML 3.0.2** (en `C:\SFML-3.0.2`)
- **Box2D 2.4.2** (en `C:\box2d-2.4.2`, compilada con el mismo MinGW; ojo: no es la versión 3)

Pasos cortos:

1. Abrí `orbit_fall.cbp` en Code::Blocks.
2. Elegí el target **`Juego-Debug`** (o `Juego-Release`) y apretá *Build and run*.
3. Copiá las DLL de SFML (`C:\SFML-3.0.2\bin`) junto al `.exe` (`bin\Debug` o `bin\Release`).

Los targets `Juego-*` y `Demo-*` son aplicaciones de ventana (sin consola negra). Los avisos van a `orbit_fall_registro.txt`.

Los detalles (variable `BOX2D`, cómo se compiló Box2D, DLLs, rutas relativas, `sfml-main`) están en **[COMPILAR.md](COMPILAR.md)**.

## Estructura del proyecto

```
orbit_fall/
├── src/
│   ├── main.cpp            solo cablea Vista + Modelo + Game
│   ├── model/              MODELO (solo std + Box2D)
│   │   ├── Modelo.*        dueño del b2World y de las reglas
│   │   ├── Player.*  Enemy.*  Bullet.*  Entidad.*
│   │   ├── IAEnemigo.*     cerebro de los enemigos
│   │   ├── Partida.*       guardar/cargar y récord como texto
│   │   └── Constantes.h  Tipos.h  Geometria.h
│   ├── view/               VISTA (única que usa SFML)
│   │   ├── Vista.*  Background.*  Estrellas.*  Animaciones.*  PantallaBienvenida.*
│   │   └── AudioManager.*  Rutas.h
│   └── controller/         CONTROLADOR
│       └── Game.*  Entrada.h
├── test/                   tests de Tau (test_modelo.cpp, test_limites.cpp, test_ronda3.cpp)
├── tau/                    framework Tau (solo headers)
├── assets/                 naves, enemigos, balas, ui, fonts, audio, backgrounds
├── docs/                   DISENO.md, GUIA_CODIGO.md, documento descriptivo, diagramas/, capturas/
├── orbit_fall.cbp          proyecto del juego (targets Juego-* y Demo-*)
├── tests.cbp               proyecto de los tests (consola)
├── README.md               este archivo
└── COMPILAR.md             cómo compilar
```

![Estructura de carpetas](docs/diagramas/06_estructura_carpetas.png)

## MVC en pocas palabras

![Arquitectura MVC](docs/diagramas/01_arquitectura_mvc.png)

- **Modelo**: las reglas y el estado (Box2D, IA, puntos, sectores). Usa solo la biblioteca estándar y Box2D: **no incluye SFML ni `iostream`**, por eso se puede probar sin abrir ventana.
- **Vista**: la única que usa SFML. Dibuja y suena a partir de **números** (píxeles, grados, enteros) que le pasa el Controlador; nunca ve objetos del Modelo. Devuelve lo que el jugador aprieta en un struct `Entrada` sin tipos de SFML.
- **Controlador** (`Game`): tiene el bucle principal, mide `dt` con `std::chrono` (con tope de 0,05 s), traduce `Entrada` en órdenes al Modelo y los eventos del Modelo en sonidos y animaciones de la Vista.
- **`main.cpp`**: solo crea las piezas y las conecta.

Más diagramas (clases, bucle por cuadro, estados del juego, IA de enemigos) y una guía completa del código en [`docs/GUIA_CODIGO.md`](docs/GUIA_CODIGO.md). Los diagramas están en [`docs/diagramas/`](docs/diagramas/) como PNG y código Mermaid (`.mmd`).

## Tests

Los tests usan [Tau](https://github.com/jasmcaus/tau) y prueban solo el Modelo, sin ventana. Son **99 tests** (51 en `test/test_modelo.cpp`, 24 en `test/test_limites.cpp` y 24 en `test/test_ronda3.cpp`: avance de sector, salto, armas, puntería y nitro) y corren en unos 2 segundos.

**Cómo correrlos**

- En Code::Blocks: abrí `tests.cbp`, target `Tests`, *Build and run* (es una aplicación de consola).
- Desde una terminal con g++ y Box2D instalados (por ejemplo en Linux):

```bash
g++ -std=c++17 -isystem . -Isrc/model test/*.cpp src/model/*.cpp -lbox2d -o tests && ./tests
```

**Qué cubren**

- Reglas: movimiento arcade, disparo y enfriamientos, pausa, sectores, escudo y casco, puntos.
- Dificultad por sector, evolución de naves, misil, pickups, combo y victoria con bono por vidas.
- IA: puntería con anticipación, estados del básico, esquive del élite, fases del jefe, separación.
- **Estrés**: 200 enemigos y lluvia de balas sin NaN ni cuelgues; topes de entidades.
- **Entradas extremas**: `dt` en 0, negativo, NaN, infinito o gigante; todas las teclas a la vez; spam de nitro.
- **Bordes**: puntaje que no desborda, esquinas del mapa, vidas en 0, game over y reinicio.
- **Sesiones largas**: un bot juega 12 minutos simulados y, con la misma semilla, la partida es idéntica.
- **Archivos**: partida guardada vacía, rota o con valores absurdos; récord roto.

## Créditos y licencias

**Autor del código y del diseño del juego:** Camilo Ortiz Bagalá (Programación 2).

**Imágenes del espacio (fondos).** Fotografías de la **NASA** y sus misiones asociadas (por ejemplo NASA/JPL, NASA/JPL-Caltech, NASA/JPL/Space Science Institute, NASA/ESA/STScI, NASA/JPL-Caltech/University of Arizona, NASA/Johns Hopkins APL/SwRI). El contenido de NASA en general no tiene copyright en Estados Unidos; se reconoce a NASA/JPL y a los equipos de cada misión como fuente. **NASA no patrocina ni respalda este proyecto**; no se usa el logo ni la insignia de NASA. Las páginas y créditos exactos de cada imagen están en el archivo `CREDITOS.txt` de la carpeta de fondos (`assets/backgrounds/`).

**Marcos de interfaz.** *UI Pack: Sci-fi* de [Kenney](https://www.kenney.nl/), licencia **CC0**.

**Arte de naves, enemigos, balas e iconos del HUD.** Generado con IA (**Gemini**, de Google) a partir de prompts del autor, y luego recortado y procesado por el autor. Es arte generado por IA, no hecho a mano.

**Fuentes** (licencia SIL Open Font License 1.1; los textos de licencia están en `assets/fonts/`):

- [Orbitron](https://fonts.google.com/specimen/Orbitron) (`OFL_Orbitron.txt`)
- [Share Tech Mono](https://fonts.google.com/specimen/Share+Tech+Mono) (`OFL_ShareTechMono.txt`)

**Audio** (todo **CC0**; detalle en `assets/audio/CREDITOS_AUDIO.txt`):

| Archivo | Obra | Autor | Fuente |
|---|---|---|---|
| `sfx/disparo.ogg`, `sfx/explosion_enemigo.ogg`, `sfx/disparo_enemigo.ogg` | Space Sound Effects | messersm | [OpenGameArt](https://opengameart.org/content/space-sound-effects) |
| `sfx/explosion_jugador.ogg`, `sfx/click.ogg`, `sfx/pausa.ogg` | 50 CC0 Sci-Fi SFX | rubberduck | [OpenGameArt](https://opengameart.org/content/50-cc0-sci-fi-sfx) |
| `sfx/motor.wav` | Stylized Sci-Fi Rotor Engine 01 | MalikArsYasakani | [Freesound](https://freesound.org/s/877122/) |
| `music/sector1.mp3` | 8-bit Epic Space Shooter Music | HydroGene | [OpenGameArt](https://opengameart.org/content/8-bit-epic-space-shooter-music) |
| `music/sector2.ogg` | Space Battle | MintoDog | [OpenGameArt](https://opengameart.org/content/space-battle) |
| `music/sector3.ogg` | Cyber Runner Music | ansimuz | [OpenGameArt](https://opengameart.org/content/cyber-runner-music) |
| `music/menu.ogg` | Another space background track | yd | [OpenGameArt](https://opengameart.org/content/another-space-background-track) |
| `music/game_over.mp3` | Game Over Theme | CleytonKauffman | [OpenGameArt](https://opengameart.org/content/game-over-theme) |

**Bibliotecas:** [SFML 3](https://www.sfml-dev.org/) (zlib/png), [Box2D 2.4.2](https://box2d.org/) (MIT) y [Tau](https://github.com/jasmcaus/tau) (licencia MIT, Jason Dsouza; está incluido en `tau/`).

