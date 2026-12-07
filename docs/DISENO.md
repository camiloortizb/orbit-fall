# Orbit Fall

Juego final de Programación 2: C++ con SFML 3, Box2D y el patrón MVC.

## Concepto

- Un viaje espacial: manejás una nave que avanza por el espacio.
- Una guerra espacial: te cruzás con enemigos y los derribás a los tiros.
- Sectores: a medida que sumás puntos pasás de sector y el juego se pone más difícil.

## Esqueleto MVC (se reutiliza del Rebote)

### Modelo
- Sin SFML ni iostream.
- Guarda los datos y las reglas del juego.
- Se prueba con tests de Tau, sin abrir ventana.

### Vista
- Es la única clase que usa SFML.
- Dibuja a partir de números que le pasa el Controlador, sin conocer los objetos del Modelo.
- Lee el teclado y lo devuelve en un struct `Entrada`.

### Controlador
- Tiene el bucle principal.
- Mide `dt` con `std::chrono`, con un tope de 0.05 s.
- Traduce la `Entrada` en órdenes al Modelo y le pasa los números a la Vista.

### Entrada (struct sin SFML)
- `izquierda`: girar o mover a la izquierda (flecha izquierda o A).
- `derecha`: girar o mover a la derecha (flecha derecha o D).
- `acelerar`: impulsar la nave hacia adelante.
- `disparar`: disparar el arma actual.
- `pausa`: con la tecla P pausás el juego y se abre el menú.
- `salir`: con Escape aparece una pantalla de confirmación, y si confirmás se guarda la partida antes de cerrar.

### main
- Solo crea las piezas y las conecta.

## Entidades de la primera versión

- **Nave 1 (inicial)**: la nave simple con la que arrancás, que se mueve y dispara.
- **Nave 2 (primera evolución)**: se desbloquea al juntar cierta cantidad de puntos (umbral: X = 400 puntos).
- **Nave 3 (segunda evolución)**: se desbloquea al juntar una cantidad de puntos determinada y haber matado a cierta cantidad de enemigos (umbrales: Y = 1500 puntos y Z = 60 enemigos).
- **Balas**: las que dispara la nave. También mejoran:
  - Al juntar cierta cantidad de puntos, las balas pasan a ser mejores (cada nave trae su arma: láser → doble → plasma; el pickup de arma da 10 s del arma siguiente).
  - Cuando cambiás o evolucionás a una nave nueva, las balas mejoran junto con esa evolución.
- **Enemigos**: aparecen y se cruzan con la nave. Hay tres niveles:
  - **Enemigo básico**: el común, que aparece todo el tiempo.
  - **Nave jefe**: una versión mejorada del enemigo básico que aparece cada cierta cantidad de puntos (cada 500 puntos). Tiene un poder parecido a la Nave 2 del jugador.
  - **Tercer enemigo**: equivale a la Nave 3 del jugador (aparece desde el sector 2).
- **Puntos**: el contador del jugador. Cada enemigo da una cantidad distinta:
  - Enemigo básico: pocos puntos.
  - Nave jefe: más puntos que un enemigo básico.
  - Tercer enemigo: la mayor cantidad de puntos (básico 10, jefe 80, élite 100; el combo multiplica hasta x4).

## Mecánica central

1. Disparás con la nave.
2. Te cruzás con enemigos: si una bala les pega, se destruyen.
3. Cada enemigo destruido suma puntos, y los jefes dan más que las naves enemigas comunes.
4. Al llegar a cierta cantidad de puntos cambiás de arma (por ejemplo, de cañón simple a cañón doble).

## Animaciones

1. **Transición de sector**: al pasar de sector o nivel, el fondo cambia con una transición (fundido o desplazamiento) en vez de un corte seco.
2. **Giro**: al doblar a la izquierda o a la derecha, la nave se inclina o rota suavemente hacia ese lado.
3. **Disparo**: cada disparo muestra un fogonazo en la punta del cañón y un leve retroceso de la nave.
4. **Explosión**: cuando se destruye un enemigo, o la nave del jugador, aparece una explosión que se expande y se desvanece.
5. **Aceleración**: la llama del motor crece y brilla más cuanto mayor es la velocidad de la nave.
6. **Reposo (idle)**: con la nave quieta, la llama del motor late suave y la nave flota apenas, para que no quede congelada.

### Transiciones de fondo

- **Fondos**: son imágenes reales de la NASA de distinto tamaño, así que cada una se escala para cubrir toda la ventana sin deformarse (escala = el mayor entre ancho de ventana / ancho de imagen y alto de ventana / alto de imagen, centrada).
- **Crossfade al cambiar de sector**: se dibuja el fondo nuevo abajo y el viejo encima como un `sf::Sprite` semitransparente; con un `sf::Clock` se interpola el alpha del fondo viejo de 255 a 0 en 0.5 segundos (`setColor(sf::Color(255, 255, 255, alpha))`). Al llegar a 0, el nuevo pasa a ser el fondo actual.
- **Opcional, más cinematográfico**: un fundido a negro de 0.25 segundos en el medio de la transición (un rectángulo negro encima cuyo alpha sube y baja), y el cambio de fondo se hace cuando la pantalla está a oscuras.

## Audio

Los archivos van en `assets/audio/`, con dos subcarpetas: `sfx/` para los efectos cortos y `music/` para la música. Formato recomendado: OGG o WAV. Evitar Mixkit para música (su licencia no permite usarla en videojuegos).

### SFX cortos (`assets/audio/sfx/`)

1. **Disparo de bala**: `disparo.ogg`. Bajar de Freesound (filtro CC0) u OpenGameArt.
2. **Explosión de enemigo**: `explosion_enemigo.ogg`. Freesound (CC0) u OpenGameArt.
3. **Explosión de la nave del jugador**: `explosion_jugador.ogg`, más grave y larga que la del enemigo. Freesound (CC0) u OpenGameArt.
4. **Aceleración del motor**: `motor.ogg`, loop corto (o one-shot). Freesound (CC0) u OpenGameArt.
5. **Botón de menú (click)**: `click.ogg`. Freesound (CC0) u OpenGameArt.
6. **Pausa / despausa**: `pausa.ogg`. Freesound (CC0) u OpenGameArt.
7. **Disparo enemigo**: `disparo_enemigo.ogg`, más grave y corto que el tuyo (laser6.ogg del pack "Space Sound Effects", CC0). Suena como mucho cada 0,12 s para que muchos enemigos no lo saturen.

### Música (`assets/audio/music/`)

1. **Loop por sector**: uno distinto para cada uno de los tres niveles: `sector1.ogg`, `sector2.ogg`, `sector3.ogg`. Bajar de OpenGameArt o Pixabay Music.
2. **Menú principal**: `menu.ogg`. OpenGameArt o Pixabay Music.
3. **Game over**: `game_over.ogg`. OpenGameArt o Pixabay Music.

### Cómo se carga en SFML

- Los SFX se cargan una vez en un `sf::SoundBuffer` cada uno y se reproducen con `sf::Sound`. Se usa un `sf::Sound` por canal (disparo, explosiones, motor, interfaz) para que no se pisen: si todos compartieran uno solo, cada `play()` cortaría al anterior.
- El motor usa su `sf::Sound` en loop, con el volumen atado a la aceleración.
- La música se reproduce con `sf::Music`, que la lee de a partes desde el archivo (streaming) y se pone en loop; al cambiar de sector se cambia el archivo.
- Como en el resto del MVC, el audio vive en la Vista: el Modelo no sabe de sonidos, solo avisa eventos (disparo, explosión, cambio de sector).

### Volúmenes

Niveles relativos de 0.0 a 1.0 para cada sonido del set mínimo:

| Sonido | Archivo | Volumen |
|---|---|---|
| Disparo | `sfx/disparo.ogg` | 0.6 |
| Explosión de enemigo | `sfx/explosion_enemigo.ogg` | 0.7 |
| Explosión de la nave | `sfx/explosion_jugador.ogg` | 0.8 |
| Motor | `sfx/motor.wav` | 0.5 |
| Click de menú | `sfx/click.ogg` | 0.4 |
| Pausa / despausa | `sfx/pausa.ogg` | 0.4 |
| Disparo enemigo | `sfx/disparo_enemigo.ogg` | 0.45 |
| Loop sector 1 | `music/sector1.mp3` | 0.3 |
| Loop sector 2 | `music/sector2.ogg` | 0.3 |
| Loop sector 3 | `music/sector3.ogg` | 0.35 |
| Menú principal | `music/menu.ogg` | 0.25 |
| Game over | `music/game_over.mp3` | 0.3 |

- En SFML se aplican con `sf::Sound::setVolume` y `sf::Music::setVolume`. Ojo: esas funciones esperan un valor de 0 a 100, así que se multiplica por 100 (por ejemplo, 0.6 pasa a `setVolume(60.f)`).
- Se recomienda un volumen maestro global (también de 0.0 a 1.0) que multiplique a todos: `sonido.setVolume(100.f * volumenMaestro * 0.6f)`. Así se sube o baja todo el juego desde un solo lugar (por ejemplo, desde un menú de opciones).

## Notas y vueltas de tuerca

- 

## Controles

- **WASD o flechas**: mover la nave en esa dirección (acelera y frena suave, se inclina al ir de costado).
- **Mouse**: apuntar. Jugando, el cursor del sistema se oculta y se dibuja una **retícula** (anillo, marcas cortas en cruz con hueco al centro, y un punto). No hay línea desde la nave hasta la mira. La Vista convierte el píxel del mouse a coordenadas del mundo con `mapPixelToCoords` y la misma cámara con la que dibuja, y el Modelo calcula el ángulo exacto **desde la punta del cañón hasta la mira** (`anguloDeDisparo`). Si no se usa el mouse por unos segundos, la nave mira hacia donde se mueve, así se puede jugar solo con teclado.
- **Clic izquierdo o Espacio**: disparar (mantener apretado = ráfaga; cada arma tiene su cadencia y el anillo de la mira se completa cuando puede volver a disparar).
- **Shift**: nitro (`DURACION_NITRO` 1,8 s a `FACTOR_NITRO` x2,2 de la velocidad máxima, gasta `COSTO_NITRO` 15 de combustible, `RECARGA_NITRO` 3,5 s desde que termina). Las estrellas se estiran (el mismo efecto del hiperespacio, más suave) y la barra NITRO del HUD muestra lo que le queda o la recarga.
- **1-4**: elegir arma. **Q** o **rueda del mouse**: la siguiente/anterior desbloqueada (ver "Armas").
- **P**: pausa. **Escape**: pregunta si salir (Enter/S guarda y sale, N/Escape sigue).
- Al abrir el juego: **bienvenida** (`PantallaBienvenida`, primer borrador: los textos, colores y tiempos están arriba de su `.cpp`). Enter muestra los **controles**, Escape va directo al menú. El instructivo dibuja las teclas (WASD en disposición de teclado, 1-4, Q, E, Shift, P, Esc) y un mouse, para que se entienda sin conocer la PC de antemano.
- Menú: **Enter** juega, **T** muestra los controles, **C** continúa la partida guardada (si hay), **Escape** cierra. Game over: **R/Enter** de nuevo.

## Cámara y mapa

- Cada sector es un mapa más grande que la pantalla (72 m de ancho x 480 m de largo, 30 px por metro). La nave ya no "da la vuelta" por los bordes: el Modelo la frena contra los límites del mapa.
- El Modelo trabaja en coordenadas del mundo y no sabe nada de cámaras. La Vista tiene una `sf::View` (cámara) que sigue a la nave con suavizado, mira un poco hacia adelante y no se sale del mapa; el HUD se dibuja con otra `sf::View` fija.
- El fondo se desliza con parallax (más lento que la nave) y encima hay 3 capas de estrellas a distintas velocidades.
- Cada sector tiene un cupo de 25 naves (`BAJAS_POR_SECTOR`) y **solo se avanza cuando no queda ninguna** (vivas + las que faltan aparecer; el minimapa dice "QUEDAN N NAVES"). Si llegás arriba con naves vivas, el HUD avisa "Eliminá a todas las naves para avanzar (quedan N)". Para que ningún sector quede imposible, los enemigos no pueden salir del mapa (el Modelo los mantiene adentro) y si uno queda muy lejos vuelve a entrar en vez de desaparecer.
- Con el sector despejado empieza el **salto al hiperespacio** (`DURACION_SALTO` 2 s): el Modelo frena la nave, limpia balas y pickups y expone `estaEnSalto()` / `getSalto01()`; la Vista estira las estrellas en líneas de luz desde la nave, tiñe de azul y al final hace un flash blanco que tapa el cambio de fondo del sector nuevo.

## Armas (ronda 3)

Se desbloquean por puntos (`PUNTOS_ARMA`) y se eligen con 1-4, Q o la rueda. La lógica (`Arsenal`, en el Modelo) está probada con Tau.

| Tecla | Arma | Puntos | Cadencia | Cómo funciona |
|---|---|---|---|---|
| 1 | Cañón | 0 | la de la nave | láser / doble / plasma según la nave o el pickup |
| 2 | Rayo láser | 250 | pulso cada 0,12 s | hitscan de 22 m: daña a todas las naves que toca el rayo |
| 3 | Orbe | 600 | 0,6 s | lento y grande, atraviesa hasta 6 naves (3 de daño) |
| 4 | Multibala | 1200 | 0,55 s | abanico de 9 balas (60°), alcance corto |

Al desbloquear una aparece el cartel "NUEVA ARMA: ..." y el HUD muestra los 4 casilleros (los bloqueados, con los puntos que faltan).

## IA de los enemigos

- La IA vive en el Modelo (`IAEnemigo`), sin SFML: recibe una "percepción" (posición propia y del jugador, vecinos, balas cercanas) y devuelve una orden (velocidad deseada, hacia dónde mirar, disparos). Por eso se puede probar con tests.
- Cada enemigo es una máquina de estados con steering:
  - **Básico**: se acerca en zigzag, a ~10 m se pone a ametrallar de costado manteniendo distancia y dispara apuntando a donde va a estar la nave (tiro con anticipación).
  - **Élite**: orbita alrededor de la nave, esquiva las balas que le van a pegar y dispara ráfagas de 3.
  - **Jefe**: cambia de fase según la vida: abanico de disparos, después embestidas (avisa poniéndose en alerta) e invoca básicos.
- Todos se separan entre sí para no encimarse. Las oleadas aparecen fuera de la pantalla, alrededor del jugador.
- HUD y menús usan los marcos neón de Kenney (9-slice) y las fuentes Orbitron y Share Tech Mono (licencia OFL, en `assets/fonts/`).

## Ronda 2: dificultad, victoria, naves y sensación de juego

Todos los números están en `src/model/Constantes.h`, con comentarios, para explicarlos y ajustarlos.

### Dificultad (por sector: 1 / 2 / 3)

| Qué | Sector 1 | Sector 2 | Sector 3 |
|---|---|---|---|
| Respiro al empezar el sector | 3 s | 3 s | 3 s |
| Tiempo entre oleadas | 6 s | 5 s | 4,2 s |
| Enemigos en la primera oleada | 2 | 3 | 4 |
| Enemigos por oleada (máximo) | 4 | 5 | 7 |
| Enemigos vivos a la vez (tope) | 6 | 8 | 11 |
| Cadencia de disparo enemiga (x tiempo entre tiros) | x1,5 | x1,2 | x1 |

- Cada 2 oleadas, la oleada trae 1 enemigo más (hasta el máximo del sector).
- Las oleadas se reparten parejo en un círculo alrededor de la cámara (360° / cantidad) con un poco de azar, y el círculo gira ~137,5° en cada oleada: no entran todos por el mismo lado.
- Al perder una vida, la nave queda invulnerable 1,5 s (titila).
- Las balas enemigas van a 11 m/s (las tuyas a 30) y duran 3,5 s: se ven venir y se pueden esquivar.
- Élites desde el sector 2; jefe cada 500 puntos.

### Naves (se evoluciona sola por puntos)

| | Nave 1 | Nave 2 | Nave 3 |
|---|---|---|---|
| Se consigue con | al empezar | 400 puntos | 1500 puntos y 60 enemigos |
| Velocidad máxima | 15 m/s | 16,5 m/s | 18 m/s |
| Tiempo entre disparos | 0,16 s | 0,14 s | 0,12 s (plasma: x1,25) |
| Casco | 100 | 125 | 150 |
| Arma | láser (daño 1) | doble (2 balas de daño 1) | plasma (daño 2) + misil |

- Al evolucionar, el casco nuevo suma la diferencia (es un premio, no una cura completa).
- **Misil teledirigido** (solo Nave 3): clic derecho o E. Persigue al enemigo más cercano (hasta 30 m), dobla como mucho 5 rad/s, daño 4, uno cada 1,2 s.

### Pickups (los sueltan los enemigos al morir)

- Probabilidad: básico 12 %, élite 35 %, jefe siempre.
- Tipos (sorteo con pesos 30/30/25/15): **casco** (+30), **combustible** (+35), **escudo** (lleno) y **arma** (10 s con el arma del nivel siguiente).
- Duran 8 s (titilan los últimos 2). Si pasás a menos de 4,5 m, vienen solos hacia vos (imán).

### Combo y puntos

- Bajas seguidas, con menos de 2 s entre una y otra, arman un combo: x2 a las 4 bajas, x3 a las 8, x4 a las 12 (tope). Se ve en el HUD debajo de los puntos.
- El puntaje tiene tope (9.999.999) y nunca da la vuelta.

### Victoria y récord

- Al completar el sector 3 aparece la pantalla de **victoria** (marco neón) con los puntos finales. Cada vida que te quedó suma 500 puntos de bono. R o Enter: jugar de nuevo. Escape: volver al menú.
- **Récord**: el mejor puntaje se guarda en `record.txt` (un número, en la carpeta del proyecto) y se muestra en el menú, en el HUD, en game over y en victoria. Si el archivo está roto, el récord arranca en 0.
- En game over, Escape ahora vuelve al menú (antes cerraba el juego); desde el menú, Escape cierra.

### Pausa automática

- Si la ventana pierde el foco (alt+tab, clic en otra ventana), el juego se pausa solo. Al volver **no** se despausa: seguís con P.

### Sensación de juego

- Sacudón de cámara: chico en cada baja, más grande con el jefe, al subir el combo y al recibir un golpe.
- "Hit flash": el enemigo se ve blanco un instante (0,08 s) cuando le pegás, y retrocede un poco (4 m/s).
- La nave sale despedida (9 m/s) lejos de lo que le pegó.
- Puntería suave: la nariz recorre cada cuadro una fracción de lo que le falta (suavizado exponencial), así los giros grandes son rápidos y los ajustes chicos no tiemblan.

### Sin consola en Windows

- Los targets Juego-* y Demo-* son "GUI application": no se abre la ventana negra de consola.
- Los avisos (por ejemplo, un archivo que no carga) van a `orbit_fall_registro.txt`, y el menú avisa si faltó algo.

### Tests (Tau)

`tests.cbp` compila `test/test_modelo.cpp`, `test/test_limites.cpp` y `test/test_ronda3.cpp`: 99 tests que corren en unos segundos, sin ventana. Cubren dificultad, victoria, naves, pickups, combo y sensación de juego, y además:
- **Estrés**: 200 enemigos y lluvia de balas durante 6 s sin NaN; las balas y los enemigos lejanos se limpian solos; topes de balas, pickups y enemigos.
- **Entradas extremas**: dt 0, negativo, NaN, infinito y enorme; todas las teclas a la vez; valores absurdos en mover/apuntar; spam de nitro sin combustible.
- **Ronda 3**: no se avanza con naves vivas, el salto dura lo que debe y no deja actuar, desbloqueo y cambio de armas, rayo/orbe/multibala, puntería exacta desde el cañón y nitro (duración, velocidad, recarga y combustible).
- **Bordes**: puntaje que no desborda, esquinas del mapa, vidas en 0, game over y reinicio, combustible en 0.
- **Sesiones largas**: un bot juega 12 minutos simulados (reinicia al perder o ganar) sin romper nada; con la misma semilla, la partida es idéntica.
- **IA**: jugador justo encima del enemigo, bala exactamente en el radio de esquive, puntería sin solución, ángulos enormes.
- **Archivos**: partida guardada vacía, con basura, con valores locos o incompleta; récord roto.
