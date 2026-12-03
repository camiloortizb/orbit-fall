#ifndef RUTAS_H
#define RUTAS_H

#include <string>

// VISTA: rutas de los assets, RELATIVAS a la carpeta del proyecto (orbit_fall/).
// Por eso en Code::Blocks el "Execution working dir" de cada target es "." (la raíz).
namespace rutas
{
    // Índice = TipoNave (0, 1, 2)
    inline const char * const NAVES[3] = {
        "assets/naves/nave_nivel1.png",
        "assets/naves/nave_nivel2.png",
        "assets/naves/nave_nivel3.png"
    };

    // Índice = TipoEnemigo (0 básico, 1 jefe, 2 élite)
    inline const char * const ENEMIGOS[3] = {
        "assets/enemigos/enemigo_basico.png",
        "assets/enemigos/jefe1.png",
        "assets/enemigos/enemigo_elite.png"
    };

    // Índice = TipoBala (0 laser, 1 doble, 2 plasma, 3 misil)
    inline const char * const BALAS_JUGADOR[4] = {
        "assets/balas/bala_jugador_1_laser.png",
        "assets/balas/bala_jugador_2_doble.png",
        "assets/balas/bala_jugador_3_plasma.png",
        "assets/balas/bala_jugador_4_misil.png"
    };

    // Índice = TipoEnemigo que la disparó (0 básico, 1 jefe, 2 élite)
    inline const char * const BALAS_ENEMIGAS[3] = {
        "assets/balas/bala_enemiga_1_basica.png",
        "assets/balas/bala_enemiga_2_jefe.png",
        "assets/balas/bala_enemiga_3_elite.png"
    };

    // Fondos de la NASA (tamaños distintos: se escalan "cubriendo" la ventana).
    // OJO: las texturas muy grandes pueden fallar en placas viejas; si la placa no banca texturas tan
    // grandes (sf::Texture::getMaximumSize()), la carga falla. Ya están achicados a 3840 px (originales en backgrounds/originales/).
    inline const char * const FONDOS[9] = {
        "assets/backgrounds/fondo_01_nebulosa_spitzer.jpg",
        "assets/backgrounds/fondo_02_saturno.jpg",
        "assets/backgrounds/fondo_03_jupiter_polo_sur.jpg",
        "assets/backgrounds/fondo_04_titan_infrarrojo.jpg",
        "assets/backgrounds/fondo_05_saturno_aurora.jpg",
        "assets/backgrounds/fondo_06_miranda.jpg",
        "assets/backgrounds/fondo_07_caronte.png",
        "assets/backgrounds/fondo_08_marte_hellas.jpg",
        "assets/backgrounds/fondo_09_anillos_saturno.jpg"
    };

    // Fondo de cada sector (índice en FONDOS). TODO: elegir los definitivos.
    inline const int FONDO_DE_SECTOR[3] = {0, 4, 2};   // nebulosa, aurora de Saturno, polo sur de Júpiter

    // HUD (iconos de Gemini) y marcos neón del Kenney UI Pack Sci-Fi (CC0).
    inline const char * const HUD_VIDA = "assets/ui/hud_vida.png";
    inline const char * const HUD_CASCO = "assets/ui/hud_casco.png";
    inline const char * const HUD_ESCUDO = "assets/ui/hud_escudo.png";
    inline const char * const HUD_COMBUSTIBLE = "assets/ui/hud_combustible.png";

    // ui_border_NN.png (cian) y ui_border_NN_magenta.png. Se arman con 9-slice en Vista::dibujarPanel.
    // 01: vidrio cuadrado, 07: octogonal, 11: panel sólido, 12: panel con tornillos, 13/14: rectangulares.
    inline std::string borde(int numero, bool magenta)
    {
        std::string n = (numero < 10 ? "0" : "") + std::to_string(numero);
        return "assets/ui/ui_border_" + n + (magenta ? "_magenta" : "") + ".png";
    }

    // Fuentes (SIL Open Font License, ver assets/fonts/OFL_*.txt).
    inline const char * const FUENTE_TITULOS = "assets/fonts/Orbitron.ttf";
    inline const char * const FUENTE_HUD = "assets/fonts/ShareTechMono-Regular.ttf";

    // Audio. Ojo con las extensiones reales: motor es .wav y sector1/game_over son .mp3.
    // Índice = AudioManager::Sfx
    inline const char * const SFX[7] = {
        "assets/audio/sfx/disparo.ogg",
        "assets/audio/sfx/explosion_enemigo.ogg",
        "assets/audio/sfx/explosion_jugador.ogg",
        "assets/audio/sfx/motor.wav",
        "assets/audio/sfx/click.ogg",
        "assets/audio/sfx/pausa.ogg",
        "assets/audio/sfx/disparo_enemigo.ogg"   // laser6.ogg del pack Space Sound Effects (CC0)
    };

    // Índice = AudioManager::Pista
    inline const char * const MUSICA[5] = {
        "assets/audio/music/sector1.mp3",
        "assets/audio/music/sector2.ogg",
        "assets/audio/music/sector3.ogg",
        "assets/audio/music/menu.ogg",
        "assets/audio/music/game_over.mp3"
    };
}

#endif
