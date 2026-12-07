#ifndef GEOMETRIA_H
#define GEOMETRIA_H

#include <box2d/box2d.h>
#include <algorithm>
#include <cmath>

// MODELO: cuentas de vectores y ángulos que usan la nave y la IA.
// Convención: ángulo 0 = hacia arriba (y negativo), positivo = sentido horario.
namespace geo
{
    constexpr double PI = 3.14159265358979323846;

    inline b2Vec2 direccion(double angulo)
    {
        return b2Vec2(static_cast<float>(std::sin(angulo)), static_cast<float>(-std::cos(angulo)));
    }

    inline double anguloHacia(b2Vec2 desde, b2Vec2 hacia)
    {
        b2Vec2 d = hacia - desde;
        return std::atan2(d.x, -d.y);
    }

    inline double anguloDe(b2Vec2 v)
    {
        return std::atan2(v.x, -v.y);
    }

    inline b2Vec2 normalizar(b2Vec2 v)
    {
        float largo = v.Length();
        if (largo < 1e-6f)
        {
            return b2Vec2(0.0f, 0.0f);
        }
        return b2Vec2(v.x / largo, v.y / largo);
    }

    // Perpendicular "a la derecha" de una dirección (girada 90° en sentido horario en pantalla).
    inline b2Vec2 perpendicular(b2Vec2 v)
    {
        return b2Vec2(-v.y, v.x);
    }

    inline b2Vec2 limitar(b2Vec2 v, double maximo)
    {
        float largo = v.Length();
        if (largo > maximo && largo > 1e-6f)
        {
            v *= static_cast<float>(maximo) / largo;
        }
        return v;
    }

    // Lleva un ángulo a (-pi, pi].
    inline double envolverAngulo(double a)
    {
        if (!std::isfinite(a))
        {
            return 0.0;   // un ángulo roto (NaN, infinito) no puede romper el resto
        }
        if (a > PI || a <= -PI)
        {
            a = std::fmod(a + PI, 2.0 * PI);   // fmod en vez de un while: anda igual con ángulos enormes
            if (a <= 0.0) a += 2.0 * PI;
            a -= PI;
        }
        return a;
    }

    // Gira "actual" hacia "objetivo" por el camino más corto, como mucho "paso" radianes.
    inline double girarHacia(double actual, double objetivo, double paso)
    {
        double diferencia = envolverAngulo(objetivo - actual);
        if (std::abs(diferencia) <= paso)
        {
            return objetivo;
        }
        return actual + (diferencia > 0.0 ? paso : -paso);
    }

    // Hacia dónde disparar para pegarle a algo que se mueve (puntería con anticipación).
    // Resuelve |objetivo + velObjetivo*t - origen| = velBala*t. Si no hay solución, apunta directo.
    // Devuelve true si encontró una intercepción.
    inline bool apuntarConAnticipacion(b2Vec2 origen, b2Vec2 objetivo, b2Vec2 velObjetivo,
                                       double velBala, double & angulo)
    {
        b2Vec2 d = objetivo - origen;
        double a = b2Dot(velObjetivo, velObjetivo) - velBala * velBala;
        double b = 2.0 * b2Dot(d, velObjetivo);
        double c = b2Dot(d, d);
        double t = -1.0;
        if (std::abs(a) < 1e-9)
        {
            if (std::abs(b) > 1e-9)
            {
                t = -c / b;
            }
        }
        else
        {
            double discriminante = b * b - 4.0 * a * c;
            if (discriminante >= 0.0)
            {
                double raiz = std::sqrt(discriminante);
                double t1 = (-b - raiz) / (2.0 * a);
                double t2 = (-b + raiz) / (2.0 * a);
                if (t1 > 0.0 && t2 > 0.0) t = std::min(t1, t2);
                else if (t1 > 0.0) t = t1;
                else if (t2 > 0.0) t = t2;
            }
        }
        if (t <= 0.0)
        {
            angulo = anguloHacia(origen, objetivo);
            return false;
        }
        b2Vec2 futuro = objetivo + static_cast<float>(t) * velObjetivo;
        angulo = anguloHacia(origen, futuro);
        return true;
    }

    // Distancia de un punto p al segmento a-b (para el rayo láser: ¿la línea toca al enemigo?).
    // Proyecta p sobre la recta, recorta al segmento y mide. Si a == b, es la distancia a a.
    inline double distanciaASegmento(double px, double py, double ax, double ay, double bx, double by)
    {
        double abx = bx - ax;
        double aby = by - ay;
        double largo2 = abx * abx + aby * aby;
        double t = largo2 > 1e-12 ? ((px - ax) * abx + (py - ay) * aby) / largo2 : 0.0;
        t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);
        double dx = px - (ax + t * abx);
        double dy = py - (ay + t * aby);
        return std::sqrt(dx * dx + dy * dy);
    }
}

#endif
