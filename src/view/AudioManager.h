#ifndef AUDIOMANAGER_H
#define AUDIOMANAGER_H

#include <SFML/Audio.hpp>
#include <SFML/System/Clock.hpp>
#include <array>
#include <optional>

// VISTA: todo el sonido. El Modelo no sabe nada de esto: el Controlador
// traduce sus eventos (disparo, explosión, cambio de sector) en llamadas acá.
// - Cada SFX se carga una vez en un sf::SoundBuffer.
// - Un sf::Sound por canal, así un disparo no corta una explosión.
//   (En SFML 3 sf::Sound no tiene constructor vacío: se arma con su buffer,
//    por eso van en std::optional y se crean después de cargar.)
// - La música va con sf::Music (streaming desde el archivo).
// - Volumen final = 100 * volumenMaestro * volumen de la tabla del README.
class AudioManager
{
    public:
        enum class Sfx { Disparo = 0, ExplosionEnemigo, ExplosionJugador, Motor, Click, Pausa, DisparoEnemigo, Cantidad };
        enum class Pista { Sector1 = 0, Sector2, Sector3, Menu, GameOver, Cantidad };

    private:
        static constexpr int CANT_SFX = static_cast<int>(Sfx::Cantidad);
        static constexpr int CANT_PISTAS = static_cast<int>(Pista::Cantidad);

        // Tabla "Volúmenes" del README (0.0 a 1.0), mismo orden que los enums.
        static constexpr float VOLUMEN_SFX[CANT_SFX] = {0.6f, 0.7f, 0.8f, 0.5f, 0.4f, 0.4f, 0.45f};
        // Tiempo mínimo entre dos reproducciones del mismo sonido (0 = sin límite). Con 10 enemigos
        // disparando, el disparo enemigo sonaría como una ametralladora: así suena como mucho ~8 veces por segundo.
        static constexpr float INTERVALO_MINIMO[CANT_SFX] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.12f};
        static constexpr float VOLUMEN_MUSICA[CANT_PISTAS] = {0.3f, 0.3f, 0.35f, 0.25f, 0.3f};

        // Los buffers se declaran ANTES que los sonidos: tienen que vivir más que ellos.
        std::array<sf::SoundBuffer, CANT_SFX> buffers;
        std::array<std::optional<sf::Sound>, CANT_SFX> canales;
        std::array<sf::Clock, CANT_SFX> ultimaVez;   // para INTERVALO_MINIMO
        sf::Music musica;
        int pistaActual = -1;
        float volumenMaestro = 1.0f;
        float intensidadMotor = 0.0f;

        float volumenFinal(float volumenTabla) const;
        void aplicarVolumenes();

    public:
        AudioManager() = default;
        AudioManager(const AudioManager &) = delete;              // los sf::Sound apuntan a
        AudioManager & operator=(const AudioManager &) = delete;  // los buffers de este objeto

        bool cargar();   // carga los 7 SFX; devuelve false si falta alguno

        void reproducir(Sfx efecto);
        void setMotor(float intensidad);   // 0 = apagado, 1 = a fondo (loop, volumen atado a la aceleración)

        bool reproducirMusica(Pista pista, bool enLoop = true);
        void pausarMusica(bool pausar);
        void detenerTodo();

        void setVolumenMaestro(float volumen);   // 0.0 a 1.0
        float getVolumenMaestro() const;
};

#endif
