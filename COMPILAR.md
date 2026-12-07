# Orbit Fall: cómo compilar el esqueleto

Proyecto de Code::Blocks: `orbit_fall.cbp` (MinGW GCC 14.2 UCRT, C++17, SFML en `C:\SFML-3.0.2`).
Los tests del Modelo están en `tests.cbp` (Tau, sin ventana).

## Targets de `orbit_fall.cbp`

| Target | Box2D | Qué hace |
|---|---|---|
| `Demo-Debug` / `Demo-Release` | No | Abre la ventana, carga `fondo_01_nebulosa_spitzer.jpg`, dibuja `nave_nivel1.png` (con la llama y la flotación del idle), suena `disparo.ogg` al arrancar y se cierra con Escape. |
| `Juego-Debug` / `Juego-Release` | Sí | MVC completo: `Modelo` (Box2D) + `Vista` + `Game` (define `ORBIT_CON_BOX2D`). |

Los archivos de `src/model/` y `src/controller/Game.*` solo se compilan en los targets `Juego-*`,
así la demo compila aunque Box2D todavía no esté instalado.

## Rutas relativas

Todas las rutas son `assets/...`. Cada target tiene el *Execution working dir* en `.`,
o sea la carpeta `orbit_fall`. Si ejecutás el `.exe` con doble clic desde `bin\`, no va a encontrar los assets.

## DLLs de SFML

Como en el Rebote, las DLL de SFML van al lado del `.exe`:
- `bin\Debug\`: `sfml-graphics-d-3.dll`, `sfml-window-d-3.dll`, `sfml-system-d-3.dll`, `sfml-audio-d-3.dll`
- `bin\Release\`: las mismas sin `-d`.

## Box2D 2.4.2 (instalado)

Está en `C:\box2d-2.4.2` (código fuente del tag v2.4.2 de GitHub). Se compiló con el mismo MinGW de
Code::Blocks (GCC 14.2 UCRT, `C:\Program Files\CodeBlocks\MinGW\bin`), sin CMake: cada `src\**\*.cpp` con
`g++ -std=c++17 -I include -I src -c` y después `ar rcs`. Quedaron dos librerías en `C:\box2d-2.4.2\build\bin`:

| Archivo | Flags | La usan |
|---|---|---|
| `libbox2d.a` | `-O2 -DNDEBUG` | `Juego-Release` |
| `libbox2d-d.a` | `-g -O0` | `Juego-Debug` y `tests.cbp` |

El proyecto usa la variable `BOX2D` (definida dentro del `.cbp`, en `<Environment>`, con valor `C:\box2d-2.4.2`):
- headers: `$(BOX2D)\include` (`#include <box2d/box2d.h>`)
- librerías: `$(BOX2D)\build\bin`

Si movés la carpeta de Box2D, cambiá el valor en Project > Build options > Custom variables
(o en Settings > Global variables, si la preferís global).

Ojo: Box2D 2.4.x no es la versión 3 de la documentación de box2d.org (API distinta, en C). El proyecto usa la 2.4.x.

## Ejecutar el .exe fuera de Code::Blocks

Los `.exe` usan `libstdc++-6.dll` y `libgcc_s_seh-1.dll` del MinGW de Code::Blocks. Desde Code::Blocks (Build and run)
andan solos; con doble clic fuera del IDE hay que tener `C:\Program Files\CodeBlocks\MinGW\bin` en el PATH,
y ejecutar con la carpeta `orbit_fall` como directorio de trabajo (por los `assets/...`).

## Teclas

- WASD o flechas: mover. Mouse: apuntar. Clic izquierdo o Espacio: disparar. Shift: nitro. 1-4, Q o rueda del mouse: elegir arma.
- Clic derecho o E: misil teledirigido (solo la Nave 3).
- P: pausa (también se pausa sola si la ventana pierde el foco). Escape: confirmar salida (Enter o S guarda en `partida_guardada.txt` y sale; N cancela).
- Al abrir: bienvenida (Enter = controles, Esc = menú). Controles: Enter/Esc/T vuelven al menú.
- Menú: Enter juega, T muestra los controles, C continúa la partida guardada, Escape cierra. Game over y victoria: R o Enter juega de nuevo, Escape vuelve al menú.

## Sin consola (targets de ventana)

Juego-Debug, Juego-Release, Demo-Debug y Demo-Release son **GUI application** (en Code::Blocks: Project → Properties → Build targets → Type: "GUI application"; en el `.cbp` es `<Option type="0" />`, que agrega `-mwindows`). Así no se abre la consola negra al jugar. `tests.cbp` sigue siendo de consola (ahí se leen los resultados).

- Con MinGW, `int main()` funciona igual en una aplicación de ventana: no hace falta `sfml-main`. Si algún día aparece `undefined reference to WinMain`, agregar en Linker settings `sfml-main-d` (Debug) o `sfml-main` (Release) **antes** de las otras librerías de SFML.
- Como no hay consola, los avisos de `std::cerr` y de SFML se escriben en `orbit_fall_registro.txt` (en la carpeta del proyecto). Si el menú dice "faltan archivos", mirar ese archivo.
- Para ver la consola mientras se depura, cambiar el Type del target a "Console application" (no hay que tocar código).

## Archivos que escribe el juego

- `partida_guardada.txt`: al salir con Escape → Enter. Si el archivo está vacío o roto, el menú no ofrece "continuar".
- `record.txt`: el mejor puntaje.
- `orbit_fall_registro.txt`: avisos (solo en Windows).

## Archivos nuevos de la ronda 2

`src/model/Partida.h/.cpp` (guardar/cargar y récord como texto, probado con Tau) va en los targets Juego y en `tests.cbp`; `test/test_limites.cpp` va en `tests.cbp`. Ya están agregados en los `.cbp`.

## Fuentes

El HUD usa `assets/fonts/Orbitron.ttf` (títulos) y `assets/fonts/ShareTechMono-Regular.ttf` (textos). Las dos son OFL (licencias al lado, `OFL_*.txt`). Si faltan, el juego avisa por consola y dibuja el HUD sin textos.

## Archivos nuevos en el proyecto

`src/model/Geometria.h`, `src/model/IAEnemigo.h/.cpp` (solo targets Juego y tests.cbp) y `src/view/Estrellas.h/.cpp` (todos los targets) ya están agregados en los `.cbp`.

Ronda 3: `src/model/Arsenal.h/.cpp` (armas por puntos; targets Juego y `tests.cbp`), `src/view/PantallaBienvenida.h/.cpp` (todos los targets) y `test/test_ronda3.cpp` (solo `tests.cbp`). También ya están en los `.cbp`.

## Qué target elegir

Para jugar: **Juego-Debug** (o Juego-Release) en el desplegable de targets de la barra de Code::Blocks.
Los targets **Demo-*** son solo una prueba de ventana/audio (nave con flechas/WASD, Espacio suena el disparo, HUD con datos de ejemplo, sin enemigos).
Los fondos de más de 4096 px se achicaron a 3840 px; los originales están en `assets\backgrounds\originales\`.

