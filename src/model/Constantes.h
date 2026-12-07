#ifndef CONSTANTES_H
#define CONSTANTES_H

// MODELO: números de las reglas del juego, todos juntos para poder ajustarlos.
// Unidades: metros y segundos (Box2D trabaja en metros). El Controlador convierte a píxeles.
// Coordenadas tipo pantalla: x crece a la derecha, y crece hacia ABAJO.
// Ángulo 0 = apunta hacia arriba; positivo = sentido horario.
// Dirección de un ángulo a: (sen a, -cos a).
namespace reglas
{
    // --- Mapa de cada sector: una franja vertical que se recorre hacia arriba ---
    constexpr double ANCHO_MUNDO = 72.0;     // m (con 30 px/m: 2160 px, una pantalla y media)
    constexpr double LARGO_SECTOR = 480.0;   // m (14400 px)
    constexpr double MARGEN_BORDE = 1.2;     // la nave no puede salir del mapa
    constexpr double DISTANCIA_LLEGADA = 14.0;   // a esta distancia del borde de arriba está la "salida" del sector
    // Cada sector trae exactamente esta cantidad de naves (las oleadas paran al llegar al cupo).
    // Para pasar al sector siguiente hay que derribarlas TODAS: llegar arriba no alcanza.
    // (Las que invoca el jefe se suman a las que faltan.)
    constexpr int BAJAS_POR_SECTOR = 25;
    constexpr int SECTOR_MAXIMO = 3;
    constexpr double DURACION_SALTO = 2.0;       // s del salto al hiperespacio entre un sector y otro

    // --- Movimiento del jugador (arcade: va directo hacia donde apretás) ---
    constexpr double VELOCIDAD_MAXIMA = 15.0;     // m/s
    constexpr double ACELERACION = 90.0;          // m/s² (alta = responde al toque)
    constexpr double AMORTIGUACION = 7.0;         // 1/s al soltar (alta = casi no derrapa)
    constexpr double VELOCIDAD_GIRO = 16.0;       // rad/s: la nariz sigue al mouse casi al instante
    constexpr double FACTOR_SIN_COMBUSTIBLE = 0.5;
    constexpr double MEDIO_ANCHO_NAVE = 0.6;      // m
    constexpr double MEDIO_ALTO_NAVE = 0.7;       // m

    // --- Nitro (Shift): un empujón largo de velocidad ---
    constexpr double DURACION_NITRO = 1.8;        // s que dura (antes el dash duraba 0.18 s)
    constexpr double FACTOR_NITRO = 2.2;          // la velocidad máxima se multiplica por esto (15 -> 33 m/s)
    constexpr double ACELERACION_NITRO = 160.0;   // m/s²: con nitro dobla y acelera más fuerte
    constexpr double RECARGA_NITRO = 3.5;         // s de recarga, contados desde que se termina
    constexpr double COSTO_NITRO = 15.0;          // combustible por cada uso
    constexpr double INVULNERABLE_NITRO = 0.25;   // s: al arrancar atraviesa balas (como el viejo dash)

    // --- Vida del jugador ---
    constexpr int VIDAS_INICIALES = 3;
    constexpr double CASCO_MAXIMO = 100.0;
    constexpr double ESCUDO_MAXIMO = 50.0;
    constexpr double RECARGA_ESCUDO = 6.0;          // por segundo
    constexpr double ESPERA_RECARGA_ESCUDO = 3.0;   // s sin recibir daño antes de recargar
    constexpr double DANIO_BALA_ENEMIGA = 10.0;
    constexpr double DANIO_CHOQUE = 25.0;
    constexpr double INVULNERABLE_GOLPE = 0.4;      // s, para no recibir dos golpes en el mismo choque
    constexpr double INVULNERABLE_REAPARICION = 1.5;   // s al perder una vida (la nave titila)
    constexpr double EMPUJE_GOLPE_JUGADOR = 9.0;    // m/s: al recibir un golpe la nave sale despedida un poco

    // --- Combustible (0 a 100) ---
    constexpr double COMBUSTIBLE_MAXIMO = 100.0;
    constexpr double CONSUMO_POR_SEGUNDO = 1.5;   // mientras te movés
    constexpr double COMBUSTIBLE_POR_BAJA = 4.0;  // cada enemigo derribado recarga un poco
    // Al cambiar de sector el tanque se llena.

    // --- Disparo del jugador ---
    constexpr double ENFRIAMIENTO_DISPARO = 0.16;  // s entre disparos (Nave 1; ver NAVES más abajo)
    constexpr double VELOCIDAD_BALA = 30.0;        // m/s
    constexpr double VIDA_BALA = 1.2;              // s antes de desaparecer
    constexpr double RADIO_BALA = 0.18;            // m

    // --- Enemigos (índice: 0 básico, 1 jefe, 2 élite) ---
    constexpr int PUNTOS_ENEMIGO[3] = {10, 80, 100};   // básico 10, jefe 80, élite 100 (README)
    constexpr int VIDA_ENEMIGO[3] = {2, 30, 8};
    constexpr double VELOCIDAD_ENEMIGO[3] = {7.0, 5.0, 10.0};
    constexpr double ACELERACION_ENEMIGO[3] = {20.0, 25.0, 35.0};
    constexpr double RADIO_ENEMIGO[3] = {0.7, 1.6, 1.1};
    constexpr double VELOCIDAD_BALA_ENEMIGA = 11.0;  // m/s: más lenta que la tuya (30) para poder esquivarla
    constexpr double VIDA_BALA_ENEMIGA = 3.5;        // s (≈ 38 m de alcance)
    constexpr double DISTANCIA_DESAPARECER = 48.0;   // si un enemigo queda tan lejos del jugador, se va
    constexpr double DISTANCIA_APARICION = 26.0;     // fuera de la pantalla (media diagonal ≈ 24.5 m)
    constexpr int MAXIMO_ENEMIGOS = 14;              // tope absoluto (también para las invocaciones del jefe)
    constexpr int MAXIMO_BALAS = 400;                // tope de seguridad: si hay más, no se crean nuevas

    // --- Dificultad: índice = sector - 1 (sector 1 tranquilo, se pone picante de a poco) ---
    // Cada oleada trae OLEADA_INICIAL enemigos y suma 1 cada OLEADAS_POR_AUMENTO oleadas,
    // sin pasar de OLEADA_MAXIMA ni de MAXIMO_EN_PANTALLA vivos a la vez.
    constexpr double PRIMERA_OLEADA = 3.0;                     // s de respiro al empezar cada sector
    constexpr double INTERVALO_OLEADA[3] = {6.0, 5.0, 4.2};    // s entre oleadas
    constexpr int OLEADA_INICIAL[3] = {2, 3, 4};               // enemigos de la primera oleada
    constexpr int OLEADA_MAXIMA[3] = {4, 5, 7};                // enemigos por oleada, como mucho
    constexpr int OLEADAS_POR_AUMENTO = 2;                     // cada 2 oleadas, +1 enemigo
    constexpr int MAXIMO_EN_PANTALLA[3] = {6, 8, 11};          // vivos a la vez
    constexpr double FACTOR_CADENCIA_ENEMIGA[3] = {1.5, 1.2, 1.0};   // multiplica el tiempo entre disparos enemigos
    constexpr double DESVIO_APARICION = 0.35;                  // rad de azar en el ángulo de cada enemigo de la oleada
    // Las oleadas se reparten parejo en un círculo alrededor de la cámara (360° / cantidad),
    // y el círculo gira ~137.5° (ángulo de oro) en cada oleada: nunca entran todos por el mismo lado.
    constexpr double GIRO_ENTRE_OLEADAS = 2.39996;

    // --- IA ---
    constexpr double DISTANCIA_PREFERIDA_BASICO = 10.0;   // se queda a esta distancia y ametralla de costado
    constexpr double DISTANCIA_ACERCARSE = 16.0;          // si se aleja más, vuelve a acercarse
    constexpr double ALCANCE_DISPARO = 20.0;
    constexpr double ENFRIAMIENTO_BASICO = 1.8;
    constexpr double RADIO_ORBITA_ELITE = 9.0;
    constexpr double VELOCIDAD_ESQUIVE = 16.0;
    constexpr double RADIO_ESQUIVE = 1.6;                 // m: el élite esquiva balas que van a pasar más cerca que esto
    constexpr double ANTICIPACION_ESQUIVE = 0.6;          // s: ...dentro de este tiempo
    constexpr double DURACION_ESQUIVE = 0.3;
    constexpr double ENFRIAMIENTO_RAFAGA = 2.2;
    constexpr double SEPARACION = 2.8;                    // m: más cerca que esto, los enemigos se separan

    // --- Umbrales de evolución (README: X, Y y Z) ---
    constexpr int UMBRAL_NAVE2 = 400;              // X: puntos para la Nave 2 (≈ al terminar el sector 1)
    constexpr int UMBRAL_NAVE3_PUNTOS = 1500;      // Y: puntos para la Nave 3...
    constexpr int UMBRAL_NAVE3_ENEMIGOS = 60;      // Z: ...y además enemigos derribados
    constexpr int PUNTOS_ENTRE_JEFES = 500;        // cada cuántos puntos aparece un jefe
    constexpr int SECTOR_ELITE = 2;                // los élite aparecen desde este sector

    // --- Cada nave (índice = TipoNave): velocidad, cadencia, casco y arma ---
    // Nave 1: láser simple. Nave 2: cañón doble. Nave 3: plasma (daño 2) + misil con clic derecho.
    constexpr double VELOCIDAD_NAVE[3] = {15.0, 16.5, 18.0};       // m/s máxima
    constexpr double ENFRIAMIENTO_NAVE[3] = {0.16, 0.14, 0.12};    // s entre disparos
    constexpr double CASCO_NAVE[3] = {100.0, 125.0, 150.0};        // casco máximo
    constexpr int ARMA_NAVE[3] = {0, 1, 2};                        // TipoBala: láser, doble, plasma
    constexpr int DANIO_BALA[6] = {1, 1, 2, 4, 3, 2};              // láser, doble (x2 balas), plasma, misil, orbe, multibala

    // --- Misil teledirigido (Nave 3, clic derecho) ---
    constexpr double ENFRIAMIENTO_MISIL = 1.2;     // s
    constexpr double VELOCIDAD_MISIL = 20.0;       // m/s
    constexpr double GIRO_MISIL = 5.0;             // rad/s: cuánto puede doblar persiguiendo
    constexpr double VIDA_MISIL = 2.5;             // s
    constexpr double ALCANCE_MISIL = 30.0;         // m: busca el enemigo más cercano dentro de este radio

    // --- Armas que se eligen con 1-4 (TipoArma). Se desbloquean por puntos acumulados. ---
    // Umbrales distintos de los de las naves (400 y 1500) para que cada premio llegue por separado:
    // Rayo ≈ mitad del sector 1, Orbe ≈ principio del sector 2, Multibala ≈ final del sector 2.
    constexpr int PUNTOS_ARMA[4] = {0, 250, 600, 1200};   // cañón, rayo láser, orbe, multibala

    // Rayo láser (tecla 2): instantáneo, pega a TODOS los enemigos que toca la línea.
    constexpr double ENFRIAMIENTO_RAYO = 0.12;     // s entre "pulsos" de daño (≈ 8 de daño por segundo)
    constexpr int DANIO_RAYO = 1;                  // por pulso, a cada enemigo de la línea
    constexpr double ALCANCE_RAYO = 22.0;          // m (casi media pantalla)
    constexpr double ANCHO_RAYO = 0.3;             // m: se suma al radio del enemigo
    constexpr double RAYO_VISIBLE = 0.15;          // s que queda dibujado después de cada disparo

    // Orbe (tecla 3): lento y grande, atraviesa enemigos.
    constexpr double ENFRIAMIENTO_ORBE = 0.6;      // s
    constexpr double VELOCIDAD_ORBE = 14.0;        // m/s (la bala común va a 30)
    constexpr double RADIO_ORBE = 0.7;             // m (la bala común: 0.18)
    constexpr double VIDA_ORBE = 2.4;              // s (≈ 34 m)
    constexpr int GOLPES_ORBE = 6;                 // a cuántos enemigos atraviesa antes de apagarse

    // Multibala (tecla 4): abanico de balas que limpia grupos (2 de daño = un básico por bala).
    constexpr double ENFRIAMIENTO_MULTIBALA = 0.55;   // s
    constexpr int BALAS_MULTIBALA = 9;
    constexpr double ABANICO_MULTIBALA = 1.05;        // rad (60°) entre la primera y la última
    constexpr double VELOCIDAD_MULTIBALA = 26.0;      // m/s
    constexpr double VIDA_MULTIBALA = 0.9;            // s (≈ 23 m: es de corta distancia)

    // --- Puntería precisa ---
    // Con el mouse, la bala sale de la punta del cañón exactamente hacia la mira
    // (si la mira está más cerca que esto, sale hacia donde mira la nariz).
    constexpr double DISTANCIA_MINIMA_MIRA = 1.0;  // m

    // --- Puntos ---
    constexpr int PUNTOS_MAXIMOS = 9999999;        // tope (el contador nunca da la vuelta)
    constexpr int BONO_POR_VIDA = 500;             // al ganar, cada vida que te queda suma esto

    // --- Combo: bajas seguidas (con menos de VENTANA_COMBO s entre una y otra) multiplican los puntos ---
    constexpr double VENTANA_COMBO = 2.0;          // s
    constexpr int BAJAS_POR_MULTIPLICADOR = 4;     // x2 a las 4 bajas seguidas, x3 a las 8, x4 a las 12
    constexpr int MULTIPLICADOR_MAXIMO = 4;

    // --- Pickups: los suelta un enemigo al morir y duran poco ---
    constexpr double PROBABILIDAD_PICKUP[3] = {0.12, 1.0, 0.35};   // básico 12 %, jefe siempre, élite 35 %
    constexpr int PESO_PICKUP[4] = {30, 30, 25, 15};               // casco, combustible, escudo, arma (sorteo)
    constexpr double VIDA_PICKUP = 8.0;            // s (titila los últimos 2)
    constexpr double RADIO_RECOGER = 1.6;          // m
    constexpr double RADIO_IMAN = 4.5;             // m: más cerca que esto, el pickup viene hacia vos
    constexpr double VELOCIDAD_IMAN = 14.0;        // m/s
    constexpr int MAXIMO_PICKUPS = 8;
    constexpr double PICKUP_CASCO = 30.0;          // repara
    constexpr double PICKUP_COMBUSTIBLE = 35.0;    // carga
    constexpr double DURACION_ARMA_EXTRA = 10.0;   // s con el arma del nivel siguiente
    // (el de escudo lo llena entero)

    // --- Sensación de juego ---
    constexpr double EMPUJE_GOLPE_ENEMIGO = 4.0;   // m/s: retroceso del enemigo cuando le pega una bala
    constexpr double DESTELLO_GOLPE = 0.08;        // s que el enemigo se ve blanco al recibir un golpe
    constexpr double SUAVIZADO_PUNTERIA = 22.0;    // 1/s: la nariz alcanza el 90 % del giro en ~0.1 s

    // --- Robustez ---
    constexpr double DT_MAXIMO = 0.05;             // el Modelo nunca avanza más que esto por llamada
}

#endif
