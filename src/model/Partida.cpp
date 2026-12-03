#include "Partida.h"
#include "Constantes.h"
#include <algorithm>
#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdlib>

namespace
{
    // Convierte un número entero sin excepciones. false si no es un número entero entero.
    bool leerEntero(const std::string & texto, long long & valor)
    {
        if (texto.empty())
        {
            return false;
        }
        errno = 0;
        char * fin = nullptr;
        long long leido = std::strtoll(texto.c_str(), &fin, 10);
        if (fin == texto.c_str() || *fin != '\0' || errno == ERANGE)
        {
            return false;
        }
        valor = leido;
        return true;
    }

    bool leerReal(const std::string & texto, double & valor)
    {
        if (texto.empty())
        {
            return false;
        }
        char * fin = nullptr;
        double leido = std::strtod(texto.c_str(), &fin);
        if (fin == texto.c_str() || *fin != '\0' || !std::isfinite(leido))
        {
            return false;
        }
        valor = leido;
        return true;
    }

    std::string sinEspacios(const std::string & texto)
    {
        size_t inicio = texto.find_first_not_of(" \t\r\n");
        if (inicio == std::string::npos)
        {
            return "";
        }
        size_t fin = texto.find_last_not_of(" \t\r\n");
        return texto.substr(inicio, fin - inicio + 1);
    }

    int acotar(long long valor, int minimo, int maximo)
    {
        return static_cast<int>(std::clamp<long long>(valor, minimo, maximo));
    }
}

namespace partida
{
    std::string aTexto(const DatosPartida & datos)
    {
        DatosPartida d = corregir(datos);
        std::string texto;
        texto += "sector " + std::to_string(d.sector) + "\n";
        texto += "puntos " + std::to_string(d.puntos) + "\n";
        texto += "vidas " + std::to_string(d.vidas) + "\n";
        texto += "enemigos " + std::to_string(d.enemigosDestruidos) + "\n";
        texto += "nave " + std::to_string(d.nave) + "\n";
        texto += "arma " + std::to_string(d.arma) + "\n";
        texto += "combustible " + std::to_string(static_cast<int>(std::lround(d.combustible))) + "\n";
        return texto;
    }

    DatosPartida corregir(DatosPartida d)
    {
        d.sector = std::clamp(d.sector, 1, reglas::SECTOR_MAXIMO);
        d.puntos = std::clamp(d.puntos, 0, reglas::PUNTOS_MAXIMOS);
        d.vidas = std::clamp(d.vidas, 1, 9);
        d.enemigosDestruidos = std::max(0, d.enemigosDestruidos);
        d.nave = std::clamp(d.nave, 0, 2);
        d.arma = std::clamp(d.arma, 0, 3);
        if (!std::isfinite(d.combustible))
        {
            d.combustible = reglas::COMBUSTIBLE_MAXIMO;
        }
        d.combustible = std::clamp(d.combustible, 0.0, reglas::COMBUSTIBLE_MAXIMO);
        return d;
    }

    bool desdeTexto(const std::string & texto, DatosPartida & datos)
    {
        DatosPartida d;
        int validos = 0;
        size_t inicio = 0;
        while (inicio <= texto.size())
        {
            size_t fin = texto.find('\n', inicio);
            if (fin == std::string::npos)
            {
                fin = texto.size();
            }
            std::string linea = sinEspacios(texto.substr(inicio, fin - inicio));
            inicio = fin + 1;

            size_t espacio = linea.find(' ');
            if (espacio == std::string::npos)
            {
                continue;   // línea vacía o sin valor: se ignora
            }
            std::string clave = linea.substr(0, espacio);
            std::string valor = sinEspacios(linea.substr(espacio + 1));
            long long entero = 0;
            double real = 0.0;
            if (clave == "combustible" && leerReal(valor, real))
            {
                d.combustible = real;
                validos++;
            }
            else if (leerEntero(valor, entero))
            {
                if (clave == "sector") { d.sector = acotar(entero, 1, reglas::SECTOR_MAXIMO); validos++; }
                else if (clave == "puntos") { d.puntos = acotar(entero, 0, reglas::PUNTOS_MAXIMOS); validos++; }
                else if (clave == "vidas") { d.vidas = acotar(entero, 1, 9); validos++; }
                else if (clave == "enemigos") { d.enemigosDestruidos = acotar(entero, 0, INT_MAX); validos++; }
                else if (clave == "nave") { d.nave = acotar(entero, 0, 2); validos++; }
                else if (clave == "arma") { d.arma = acotar(entero, 0, 3); validos++; }
            }
        }
        if (validos == 0)
        {
            return false;
        }
        datos = corregir(d);
        return true;
    }

    std::string recordATexto(int record)
    {
        return std::to_string(std::clamp(record, 0, reglas::PUNTOS_MAXIMOS)) + "\n";
    }

    int recordDesdeTexto(const std::string & texto)
    {
        long long valor = 0;
        if (!leerEntero(sinEspacios(texto), valor))
        {
            return 0;
        }
        return acotar(valor, 0, reglas::PUNTOS_MAXIMOS);
    }
}
