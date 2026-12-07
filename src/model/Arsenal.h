#ifndef ARSENAL_H
#define ARSENAL_H

#include <vector>
#include "Tipos.h"

// MODELO: qué armas tiene el jugador y cuál está usando. Solo std (ni Box2D ni SFML),
// así se prueba con Tau sin mundo ni ventana.
// - El Cañón (el arma de la nave) está siempre.
// - Rayo láser, Orbe y Multibala se desbloquean al juntar reglas::PUNTOS_ARMA puntos
//   y quedan desbloqueadas toda la partida (los puntos nunca bajan).
// - Se elige con seleccionar() (teclas 1-4) o se recorre con siguiente()/anterior()
//   (Q y la rueda del mouse), salteando las que todavía están bloqueadas.
class Arsenal
{
    private:
        TipoArma seleccionada = TipoArma::Canon;
        int desbloqueadas = 1;   // las primeras N de TipoArma (en orden de umbral)

        static int cuantasConPuntos(int puntos);

    public:
        static int puntosParaDesbloquear(TipoArma arma);
        // Tiempo entre disparos de cada arma. El cañón depende de la nave (se lo pasa el Modelo).
        static double enfriamientoDe(TipoArma arma, double enfriamientoCanon);

        // Revisa los umbrales con los puntos actuales; devuelve las armas recién desbloqueadas
        // (en orden), para que el Modelo avise con un evento.
        std::vector<TipoArma> actualizarDesbloqueos(int puntos);
        void sincronizar(int puntos);   // como actualizarDesbloqueos pero sin avisar (cargar partida)
        void reiniciar();

        bool seleccionar(TipoArma arma);   // false si está bloqueada (no cambia nada)
        void siguiente();
        void anterior();

        bool estaDesbloqueada(TipoArma arma) const;
        TipoArma getSeleccionada() const;
        int getCantidadDesbloqueadas() const;
        int getProximoUmbral() const;      // puntos de la próxima arma a desbloquear; -1 si ya están todas
};

#endif
