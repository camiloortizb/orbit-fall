#ifndef ENTRADA_H
#define ENTRADA_H

// Lo que el jugador está pidiendo en este cuadro. No depende de SFML:
// la Vista lo completa (Vista::leerEntrada) y el Controlador decide qué hacer.
// Controles (ver README, sección Controles):
struct Entrada
{
    // Movimiento directo en las 4 direcciones de la pantalla (se pueden combinar: diagonales).
    bool izquierda = false;   // flecha izquierda o A
    bool derecha = false;     // flecha derecha o D
    bool arriba = false;      // flecha arriba o W
    bool abajo = false;       // flecha abajo o S
    bool disparar = false;    // clic izquierdo (mantener = ráfaga) o barra espaciadora
    bool nitro = false;       // Shift: nitro (empujón largo de velocidad)
    int armaElegida = -1;     // 1-4 (fila de números o teclado numérico) -> 0..3; -1 = ninguna
    bool siguienteArma = false;   // Q: la próxima arma desbloqueada
    int rueda = 0;            // rueda del mouse en este cuadro: +1 arriba (anterior), -1 abajo (siguiente)
    bool controles = false;   // T: pantalla de controles (desde el menú)
    bool misil = false;       // clic derecho o E: misil teledirigido (solo Nave 3)
    bool pausa = false;       // P
    bool salir = false;       // Escape: pide confirmación y guarda antes de cerrar
    bool confirmar = false;   // Enter (o S en la pantalla de salida): confirmar / jugar
    bool cancelar = false;    // N: cancela la salida
    bool reintentar = false;  // R: jugar de nuevo después del game over
    bool continuar = false;   // C: en el menú, seguir la partida guardada
    bool perdioFoco = false;  // la ventana dejó de estar activa (alt+tab, clic afuera): el juego se pausa solo

    // Mouse: posición en coordenadas del MUNDO (píxeles), ya convertida por la Vista con la cámara.
    bool mouseActivo = false; // true si el jugador viene usando el mouse para apuntar
    float mouseX = 0.0f;
    float mouseY = 0.0f;
};

#endif
