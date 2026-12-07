#include "Arsenal.h"
#include "Constantes.h"

int Arsenal::puntosParaDesbloquear(TipoArma arma)
{
    return reglas::PUNTOS_ARMA[static_cast<int>(arma)];
}

double Arsenal::enfriamientoDe(TipoArma arma, double enfriamientoCanon)
{
    switch (arma)
    {
        case TipoArma::Rayo:      return reglas::ENFRIAMIENTO_RAYO;
        case TipoArma::Orbe:      return reglas::ENFRIAMIENTO_ORBE;
        case TipoArma::Multibala: return reglas::ENFRIAMIENTO_MULTIBALA;
        case TipoArma::Canon:     break;
    }
    return enfriamientoCanon;
}

int Arsenal::cuantasConPuntos(int puntos)
{
    int cantidad = 0;
    for (int i = 0; i < CANTIDAD_ARMAS; i++)
    {
        if (puntos >= reglas::PUNTOS_ARMA[i])
        {
            cantidad = i + 1;
        }
    }
    return cantidad < 1 ? 1 : cantidad;   // el cañón siempre está
}

std::vector<TipoArma> Arsenal::actualizarDesbloqueos(int puntos)
{
    std::vector<TipoArma> nuevas;
    int ahora = cuantasConPuntos(puntos);
    for (int i = desbloqueadas; i < ahora; i++)
    {
        nuevas.push_back(static_cast<TipoArma>(i));
    }
    if (ahora > desbloqueadas)
    {
        desbloqueadas = ahora;
    }
    return nuevas;
}

void Arsenal::sincronizar(int puntos)
{
    desbloqueadas = cuantasConPuntos(puntos);
    if (!estaDesbloqueada(seleccionada))
    {
        seleccionada = TipoArma::Canon;
    }
}

void Arsenal::reiniciar()
{
    seleccionada = TipoArma::Canon;
    desbloqueadas = 1;
}

bool Arsenal::seleccionar(TipoArma arma)
{
    int indice = static_cast<int>(arma);
    if (indice < 0 || indice >= CANTIDAD_ARMAS || !estaDesbloqueada(arma))
    {
        return false;
    }
    seleccionada = arma;
    return true;
}

void Arsenal::siguiente()
{
    seleccionada = static_cast<TipoArma>((static_cast<int>(seleccionada) + 1) % desbloqueadas);
}

void Arsenal::anterior()
{
    seleccionada = static_cast<TipoArma>((static_cast<int>(seleccionada) + desbloqueadas - 1) % desbloqueadas);
}

bool Arsenal::estaDesbloqueada(TipoArma arma) const
{
    return static_cast<int>(arma) < desbloqueadas;
}

TipoArma Arsenal::getSeleccionada() const { return seleccionada; }
int Arsenal::getCantidadDesbloqueadas() const { return desbloqueadas; }

int Arsenal::getProximoUmbral() const
{
    return desbloqueadas < CANTIDAD_ARMAS ? reglas::PUNTOS_ARMA[desbloqueadas] : -1;
}
