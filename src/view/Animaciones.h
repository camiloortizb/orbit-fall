#ifndef ANIMACIONES_H
#define ANIMACIONES_H

#include <SFML/Graphics.hpp>
#include <vector>

// VISTA: las animaciones del README (sección Animaciones). Todo es "de mentira":
// el Modelo no se entera, son solo efectos visuales que dependen de números
// (velocidad, sentido de giro) y de avisos (disparo, explosión).
//  - Llama del motor que crece y brilla con la velocidad.
//  - Reposo (idle): con la nave quieta la llama late suave y la nave flota apenas.
//  - Giro: la nave se inclina (banking) hacia el lado al que se mueve.
//  - Disparo: fogonazo en la punta del cañón + leve retroceso.
//  - Explosión: un anillo que se expande y se desvanece.
//  (La transición de sector está en Background.)
class Animaciones
{
    private:
        struct Explosion
        {
            sf::Vector2f posicion;
            float tiempo = 0.0f;
            float duracion = 0.6f;
            float radioMaximo = 40.0f;
            sf::Color color;
        };

        struct Fogonazo
        {
            sf::Vector2f posicion;
            float tiempo = 0.0f;
        };

        std::vector<Explosion> explosiones;
        std::vector<Fogonazo> fogonazos;
        float reloj = 0.0f;           // tiempo total, para las oscilaciones del idle
        float inclinacion = 0.0f;     // -1 a 1, suavizada
        float retroceso = 0.0f;       // 1 justo al disparar, baja a 0
        float velocidadNave = 0.0f;   // píxeles/s
        float inclinacionObjetivo = 0.0f;   // -1 a 1: cuánto se mueve de costado respecto de la nariz

    public:
        static constexpr float DURACION_FOGONAZO = 0.08f;
        static constexpr float INCLINACION_MAXIMA = 12.0f;   // grados extra al girar
        static constexpr float RETROCESO_MAXIMO = 4.0f;      // píxeles
        static constexpr float VELOCIDAD_PARA_LLAMA_MAXIMA = 450.0f;   // px/s (velocidad máxima de la nave)

        void actualizar(float dt);
        void setEstadoNave(float velocidad, float inclinacion);   // inclinación -1..1 (de costado)

        void agregarExplosion(sf::Vector2f posicion, bool grande);
        void agregarFogonazo(sf::Vector2f posicion);
        void agregarEstela(sf::Vector2f posicion);   // anillo cian al arrancar el nitro

        // Para dibujar la nave:
        float getInclinacionGrados() const;   // se suma a la rotación
        float getEscalaGiro() const;          // se "achica" en X al inclinarse (como un banking)
        float getFlotacion() const;           // desplazamiento vertical del idle, en px
        float getRetroceso() const;           // en px, hacia atrás

        // La llama sale de la cola de la nave (cola = punto opuesto a la punta).
        void dibujarLlama(sf::RenderTarget & destino, sf::Vector2f cola, float anguloGrados,
                          float anchoNave) const;
        void dibujarEfectos(sf::RenderTarget & destino) const;   // explosiones y fogonazos
};

#endif
