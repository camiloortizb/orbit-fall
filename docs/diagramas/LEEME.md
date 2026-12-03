# Diagramas de Orbit Fall

Cada diagrama es un archivo `.mmd` (Mermaid, el código fuente) y su `.png` (renderizado con el tema oscuro/neón de `mermaid-neon.json`).
GitHub dibuja los `.mmd` pegados en un bloque ```mermaid; los PNG sirven para el informe y las diapositivas.

| # | Diagrama |
|---|---|
| 01 | Arquitectura MVC |
| 02 | Clases (modelo, vista, controlador) |
| 03 | Bucle por cuadro (secuencia) |
| 04 | Estados del juego |
| 05 | IA de los enemigos (máquinas de estados) |
| 06 | Estructura de carpetas |

`viejos/` guarda los diagramas de las rondas anteriores (no reflejan el código actual).

Para regenerar un PNG (necesita `@mermaid-js/mermaid-cli`):

```
mmdc -i 01_arquitectura_mvc.mmd -o 01_arquitectura_mvc.png -c mermaid-neon.json -b "#0b1220" -s 2
```
