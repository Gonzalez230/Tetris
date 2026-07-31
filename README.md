# Tetris en C (Console Edition) 🧱

Un motor de Tetris completo desarrollado en **C puro**, renderizado enteramente a través de secuencias de escape ANSI en la terminal de Windows.

![Gameplay](gameplay.png)

## Arquitectura y Características
* **Renderizado sin librerías gráficas:** Uso exclusivo de secuencias ANSI y `printf` para manipular el buffer de la consola.
* **Física de Colisiones Predictiva:** Algoritmo *Look-ahead* (matriz 4x4) que previene la superposición de memoria antes de dibujar.
* **Control de Tiempo (Game Loop):** Desacoplamiento del Input y los FPS utilizando `_kbhit()` (I/O no bloqueante) a ~30 FPS (`Sleep(33)`).
* **Gestión de Memoria:** Arrays tridimensionales estáticos para las piezas y ausencia absoluta de *memory leaks*.
* **Mecánicas Completas:** Sistema de puntuación, niveles dinámicos de velocidad, rotación matricial (90°) y *Soft Drop*.

## Requisitos
* Entorno operativo: Windows
* Compilador: GCC (MinGW)

## Compilación y Ejecución
Abre tu terminal en la carpeta del proyecto y ejecuta:

```powershell
gcc main.c -o tetris.exe -Wall -Wextra
.\tetris.exe