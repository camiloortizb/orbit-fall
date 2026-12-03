#ifndef PARTIDA_H
#define PARTIDA_H

#include <string>
#include "Tipos.h"

// MODELO: pasar la partida guardada y el récord a texto y de texto, sin tocar archivos
// (abrir y escribir el archivo es cosa del Controlador). Así se puede probar con Tau
// qué pasa con un archivo roto, vacío o con valores locos.
//
// Formato "clave valor", una por línea:
//   sector 2
//   puntos 840
//   ...
namespace partida
{
    std::string aTexto(const DatosPartida & datos);

    // Lee lo que entiende y deja el resto en los valores por defecto. Corrige valores fuera de rango
    // (sector 1..3, vidas 1..9, puntos 0..máximo, combustible 0..100...).
    // Devuelve false si el texto no tiene ni un dato válido (archivo vacío o basura): no hay partida.
    bool desdeTexto(const std::string & texto, DatosPartida & datos);

    // Deja los valores dentro de rango (también la usa Modelo::cargarPartida).
    DatosPartida corregir(DatosPartida datos);

    // Récord: un solo número. Si el texto está roto, el récord es 0.
    std::string recordATexto(int record);
    int recordDesdeTexto(const std::string & texto);
}

#endif
