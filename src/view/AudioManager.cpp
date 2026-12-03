#include "AudioManager.h"
#include "Rutas.h"
#include <algorithm>
#include <iostream>

float AudioManager::volumenFinal(float volumenTabla) const
{
    // setVolume de SFML va de 0 a 100: por eso el * 100.
    return 100.0f * volumenMaestro * volumenTabla;
}

bool AudioManager::cargar()
{
    bool todoBien = true;
    for (int i = 0; i < CANT_SFX; i++)
    {
        if (!buffers[i].loadFromFile(rutas::SFX[i]))
        {
            std::cerr << "[Audio] No se pudo cargar " << rutas::SFX[i] << "\n";
            todoBien = false;
            continue;
        }
        canales[i].emplace(buffers[i]);   // un sf::Sound por canal, atado a su buffer
        canales[i]->setVolume(volumenFinal(VOLUMEN_SFX[i]));
    }
    if (canales[static_cast<int>(Sfx::Motor)])
    {
        canales[static_cast<int>(Sfx::Motor)]->setLooping(true);
    }
    return todoBien;
}

void AudioManager::reproducir(Sfx efecto)
{
    int indice = static_cast<int>(efecto);
    auto & canal = canales[indice];
    if (INTERVALO_MINIMO[indice] > 0.0f)
    {
        if (ultimaVez[indice].getElapsedTime().asSeconds() < INTERVALO_MINIMO[indice])
        {
            return;   // sonó hace muy poco: lo salteamos
        }
        ultimaVez[indice].restart();
    }
    if (canal)
    {
        canal->play();   // si ya sonaba, vuelve a empezar (solo en SU canal)
    }
}

void AudioManager::setMotor(float intensidad)
{
    auto & motor = canales[static_cast<int>(Sfx::Motor)];
    if (!motor)
    {
        return;
    }
    intensidadMotor = std::clamp(intensidad, 0.0f, 1.0f);
    if (intensidadMotor <= 0.01f)
    {
        if (motor->getStatus() == sf::SoundSource::Status::Playing)
        {
            motor->stop();
        }
        return;
    }
    motor->setVolume(volumenFinal(VOLUMEN_SFX[static_cast<int>(Sfx::Motor)]) * intensidadMotor);
    motor->setPitch(0.8f + 0.4f * intensidadMotor);   // más agudo cuanto más rápido
    if (motor->getStatus() != sf::SoundSource::Status::Playing)
    {
        motor->play();
    }
}

bool AudioManager::reproducirMusica(Pista pista, bool enLoop)
{
    int indice = static_cast<int>(pista);
    if (indice == pistaActual && musica.getStatus() == sf::SoundSource::Status::Playing)
    {
        return true;   // ya está sonando esa
    }
    musica.stop();
    if (!musica.openFromFile(rutas::MUSICA[indice]))
    {
        std::cerr << "[Audio] No se pudo abrir " << rutas::MUSICA[indice] << "\n";
        pistaActual = -1;
        return false;
    }
    pistaActual = indice;
    musica.setLooping(enLoop);
    musica.setVolume(volumenFinal(VOLUMEN_MUSICA[indice]));
    musica.play();
    // TODO: fundido de volumen entre pistas al cambiar de sector
    return true;
}

void AudioManager::pausarMusica(bool pausar)
{
    if (pistaActual < 0)
    {
        return;
    }
    if (pausar)
    {
        musica.pause();
    }
    else
    {
        musica.play();
    }
}

void AudioManager::detenerTodo()
{
    musica.stop();
    for (auto & canal : canales)
    {
        if (canal)
        {
            canal->stop();
        }
    }
}

void AudioManager::setVolumenMaestro(float volumen)
{
    volumenMaestro = std::clamp(volumen, 0.0f, 1.0f);
    aplicarVolumenes();
}

float AudioManager::getVolumenMaestro() const
{
    return volumenMaestro;
}

void AudioManager::aplicarVolumenes()
{
    for (int i = 0; i < CANT_SFX; i++)
    {
        if (canales[i])
        {
            canales[i]->setVolume(volumenFinal(VOLUMEN_SFX[i]));
        }
    }
    setMotor(intensidadMotor);
    if (pistaActual >= 0)
    {
        musica.setVolume(volumenFinal(VOLUMEN_MUSICA[pistaActual]));
    }
}
