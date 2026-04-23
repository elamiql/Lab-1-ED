#ifndef MOVING_IMG_H
#define MOVING_IMG_H

#include "basics.h"
#include <iostream>
#include <stack>
#include <vector>

// Estructura para recordar la accion
struct Accion {
    int tipo; // 1: left, 2: right, 3: up, 4: down, 5: rotate
    int d;    // distancia en pixeles (0 para rotate)
};

// Clase que representa una imagen como una colección de 3 matrices
// siguiendo el esquema de colores RGB

class moving_image {
  private:
    unsigned char **red_layer;   // Capa de tonalidades rojas
    unsigned char **green_layer; // Capa de tonalidades verdes
    unsigned char **blue_layer;  // Capa de tonalidades azules

    std::stack<Accion> pila_undo;
    std::stack<Accion> pila_redo;
    std::vector<Accion> historial;
    bool grabando;
    bool limpiando_redo; // no borrar pila redo al rehacer

    void registrar_accion(int tipo, int d) {

        if (grabando) {
            Accion a = {tipo, d};
            historial.push_back(a);
            pila_undo.push(a);
            if (limpiando_redo) {
                while (!pila_redo.empty())
                    pila_redo.pop();
            }
        }
    }

  public:
    void debug_historial() {
        std::cout << "--- ESTADO INTERNO ---" << std::endl;
        std::cout << "Acciones en Undo (para deshacer): " << pila_undo.size()
                  << std::endl;
        std::cout << "Acciones en Redo (para rehacer): " << pila_redo.size()
                  << std::endl;
        std::cout << "Acciones en Historial Total: " << historial.size()
                  << std::endl;
        std::cout << "----------------------" << std::endl;
    }

    // Deshace el último movimiento aplicado
    void undo() {
        if (pila_undo.empty())
            return;
        Accion a = pila_undo.top();
        pila_undo.pop();

        grabando = false; // Apagamos grabación para no ensuciar las pilas

        // Ejecutamos el inverso y guardamos el "undo" como UNA sola acción
        // negativa
        if (a.tipo == 1) {
            move_right(a.d);
            historial.push_back({-1, a.d});
        } else if (a.tipo == 2) {
            move_left(a.d);
            historial.push_back({-2, a.d});
        } else if (a.tipo == 3) {
            move_down(a.d);
            historial.push_back({-3, a.d});
        } else if (a.tipo == 4) {
            move_up(a.d);
            historial.push_back({-4, a.d});
        } else if (a.tipo == 5) {
            rotate();
            rotate();
            rotate();
            historial.push_back({-5, 0});
        }

        grabando = true;
        pila_redo.push(a);
    }

    // Rehace el último movimiento eliminado
    void redo() {
        if (pila_redo.empty())
            return;
        Accion a = pila_redo.top();
        pila_redo.pop();

        limpiando_redo = false; // Evitamos borrar el futuro

        if (a.tipo == 1)
            move_left(a.d);
        else if (a.tipo == 2)
            move_right(a.d);
        else if (a.tipo == 3)
            move_up(a.d);
        else if (a.tipo == 4)
            move_down(a.d);
        else if (a.tipo == 5)
            rotate();

        limpiando_redo = true;
    }

    // Repite el último movimiento realizado
    void repeat() {
        if (pila_undo.empty())
            return;
        Accion a = pila_undo.top();

        if (a.tipo == 1)
            move_left(a.d);
        else if (a.tipo == 2)
            move_right(a.d);
        else if (a.tipo == 3)
            move_up(a.d);
        else if (a.tipo == 4)
            move_down(a.d);
        else if (a.tipo == 5)
            rotate();
    }

    // Genera la "película" de todos los movimientos
    void repeat_all() {
        moving_image peli;
        peli.grabando = false;
        peli.draw("frame_0.png");

        for (size_t i = 0; i < historial.size(); i++) {
            Accion a = historial[i];

            // Acciones normales
            if (a.tipo == 1)
                peli.move_left(a.d);
            else if (a.tipo == 2)
                peli.move_right(a.d);
            else if (a.tipo == 3)
                peli.move_up(a.d);
            else if (a.tipo == 4)
                peli.move_down(a.d);
            else if (a.tipo == 5)
                peli.rotate();

            // Acciones inversas creadas por el UNDO
            else if (a.tipo == -1)
                peli.move_right(a.d);
            else if (a.tipo == -2)
                peli.move_left(a.d);
            else if (a.tipo == -3)
                peli.move_down(a.d);
            else if (a.tipo == -4)
                peli.move_up(a.d);
            else if (a.tipo == -5) {
                peli.rotate();
                peli.rotate();
                peli.rotate();
            }

            std::string nombre = "frame_" + std::to_string(i + 1) + ".png";
            peli.draw(nombre.c_str());
        }
    }
    // Constructor de la imagen. Se crea una imagen por defecto
    moving_image() {
        // Reserva de memoria para las 3 matrices RGB
        red_layer = new unsigned char *[H_IMG];
        green_layer = new unsigned char *[H_IMG];
        blue_layer = new unsigned char *[H_IMG];

        for (int i = 0; i < H_IMG; i++) {
            red_layer[i] = new unsigned char[W_IMG];
            green_layer[i] = new unsigned char[W_IMG];
            blue_layer[i] = new unsigned char[W_IMG];
        }

        // Llenamos la imagen con su color de fondo
        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++) {
                red_layer[i][j] = DEFAULT_R;
                green_layer[i][j] = DEFAULT_G;
                blue_layer[i][j] = DEFAULT_B;
            }

        // Dibujamos el objeto en su posición inicial
        for (int i = 0; i < 322; i++)
            for (int j = 0; j < 256; j++) {
                if (!s_R[i][j] && !s_G[i][j] && !s_B[i][j]) {
                    red_layer[INIT_Y + i][INIT_X + j] = DEFAULT_R;
                    green_layer[INIT_Y + i][INIT_X + j] = DEFAULT_G;
                    blue_layer[INIT_Y + i][INIT_X + j] = DEFAULT_B;
                } else {
                    red_layer[INIT_Y + i][INIT_X + j] = s_R[i][j];
                    green_layer[INIT_Y + i][INIT_X + j] = s_G[i][j];
                    blue_layer[INIT_Y + i][INIT_X + j] = s_B[i][j];
                }
            }
        grabando = true;
        limpiando_redo = true;
    }

    // Destructor de la clase
    ~moving_image() {
        for (int i = 0; i < H_IMG; i++) {
            delete[] red_layer[i];
            delete[] green_layer[i];
            delete[] blue_layer[i];
        }

        delete[] red_layer;
        delete[] green_layer;
        delete[] blue_layer;
    }

    // Función utilizada para guardar la imagen en formato .png
    void draw(const char *nb) { _draw(nb); }

    // Función que similar desplazar la imagen, de manera circular, d pixeles a
    // la izquierda
    void move_left(int d) {
        d = d % W_IMG;
        unsigned char **tmp_layer = new unsigned char *[H_IMG];
        for (int i = 0; i < H_IMG; i++)
            tmp_layer[i] = new unsigned char[W_IMG];

        // Mover la capa roja
        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG - d; j++)
                tmp_layer[i][j] = red_layer[i][j + d];

        for (int i = 0; i < H_IMG; i++)
            for (int j = W_IMG - d, k = 0; j < W_IMG; j++, k++)
                tmp_layer[i][j] = red_layer[i][k];

        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                red_layer[i][j] = tmp_layer[i][j];

        // Mover la capa verde
        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG - d; j++)
                tmp_layer[i][j] = green_layer[i][j + d];

        for (int i = 0; i < H_IMG; i++)
            for (int j = W_IMG - d, k = 0; j < W_IMG; j++, k++)
                tmp_layer[i][j] = green_layer[i][k];

        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                green_layer[i][j] = tmp_layer[i][j];

        // Mover la capa azul
        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG - d; j++)
                tmp_layer[i][j] = blue_layer[i][j + d];

        for (int i = 0; i < H_IMG; i++)
            for (int j = W_IMG - d, k = 0; j < W_IMG; j++, k++)
                tmp_layer[i][j] = blue_layer[i][k];

        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                blue_layer[i][j] = tmp_layer[i][j];

        for (int i = 0; i < H_IMG; i++)
            delete[] tmp_layer[i];
        delete[] tmp_layer;
        registrar_accion(1, d); // left
    }

    void move_right(int d) {
        d = d % W_IMG;
        unsigned char **tmp_layer = new unsigned char *[H_IMG];
        for (int i = 0; i < H_IMG; i++)
            tmp_layer[i] = new unsigned char[W_IMG];

        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                tmp_layer[i][(j + d) % W_IMG] = red_layer[i][j];
        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                red_layer[i][j] = tmp_layer[i][j];

        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                tmp_layer[i][(j + d) % W_IMG] = green_layer[i][j];
        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                green_layer[i][j] = tmp_layer[i][j];

        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                tmp_layer[i][(j + d) % W_IMG] = blue_layer[i][j];
        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                blue_layer[i][j] = tmp_layer[i][j];

        for (int i = 0; i < H_IMG; i++)
            delete[] tmp_layer[i];
        delete[] tmp_layer;
        registrar_accion(2, d); // derecha
    }
    void move_down(int d) {
        d = d % H_IMG;
        unsigned char **tmp_layer = new unsigned char *[H_IMG];
        for (int i = 0; i < H_IMG; i++)
            tmp_layer[i] = new unsigned char[W_IMG];

        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                tmp_layer[(i + d) % H_IMG][j] = red_layer[i][j];
        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                red_layer[i][j] = tmp_layer[i][j];

        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                tmp_layer[(i + d) % H_IMG][j] = green_layer[i][j];
        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                green_layer[i][j] = tmp_layer[i][j];

        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                tmp_layer[(i + d) % H_IMG][j] = blue_layer[i][j];
        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                blue_layer[i][j] = tmp_layer[i][j];

        for (int i = 0; i < H_IMG; i++)
            delete[] tmp_layer[i];
        delete[] tmp_layer;
        registrar_accion(4, d); // abajo
    }

    void move_up(int d) {
        d = d % H_IMG;
        unsigned char **tmp_layer = new unsigned char *[H_IMG];
        for (int i = 0; i < H_IMG; i++)
            tmp_layer[i] = new unsigned char[W_IMG];

        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                tmp_layer[(i - d + H_IMG) % H_IMG][j] = red_layer[i][j];
        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                red_layer[i][j] = tmp_layer[i][j];

        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                tmp_layer[(i - d + H_IMG) % H_IMG][j] = green_layer[i][j];
        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                green_layer[i][j] = tmp_layer[i][j];

        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                tmp_layer[(i - d + H_IMG) % H_IMG][j] = blue_layer[i][j];
        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                blue_layer[i][j] = tmp_layer[i][j];

        for (int i = 0; i < H_IMG; i++)
            delete[] tmp_layer[i];
        delete[] tmp_layer;
        registrar_accion(3, d); // abajo
    }
    void rotate() {
        unsigned char **tmp_layer = new unsigned char *[H_IMG];
        for (int i = 0; i < H_IMG; i++)
            tmp_layer[i] = new unsigned char[W_IMG];

        // Capa Roja
        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                tmp_layer[i][j] = DEFAULT_R;

        for (int i = 0; i < H_IMG; i++) {
            for (int j = 0; j < W_IMG; j++) {
                int new_i = W_IMG - 1 - j;
                int new_j = i;
                if (new_i >= 0 && new_i < H_IMG && new_j >= 0 &&
                    new_j < W_IMG) {
                    tmp_layer[new_i][new_j] = red_layer[i][j];
                }
            }
        }
        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                red_layer[i][j] = tmp_layer[i][j];

        // Capa Verde
        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                tmp_layer[i][j] = DEFAULT_G;

        for (int i = 0; i < H_IMG; i++) {
            for (int j = 0; j < W_IMG; j++) {
                int new_i = W_IMG - 1 - j;
                int new_j = i;
                if (new_i >= 0 && new_i < H_IMG && new_j >= 0 &&
                    new_j < W_IMG) {
                    tmp_layer[new_i][new_j] = green_layer[i][j];
                }
            }
        }
        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                green_layer[i][j] = tmp_layer[i][j];

        // Capa Azul
        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                tmp_layer[i][j] = DEFAULT_B;

        for (int i = 0; i < H_IMG; i++) {
            for (int j = 0; j < W_IMG; j++) {
                int new_i = W_IMG - 1 - j;
                int new_j = i;
                if (new_i >= 0 && new_i < H_IMG && new_j >= 0 &&
                    new_j < W_IMG) {
                    tmp_layer[new_i][new_j] = blue_layer[i][j];
                }
            }
        }
        for (int i = 0; i < H_IMG; i++)
            for (int j = 0; j < W_IMG; j++)
                blue_layer[i][j] = tmp_layer[i][j];

        for (int i = 0; i < H_IMG; i++)
            delete[] tmp_layer[i];
        delete[] tmp_layer;
        registrar_accion(5, 0); // 5 = rotate (distancia 0 porque solo se rota)
    }

  private:
    // Función privada que guarda la imagen en formato .png
    void _draw(const char *nb) {
        //    unsigned char rgb[H_IMG * W_IMG * 3], *p = rgb;
        unsigned char *rgb = new unsigned char[H_IMG * W_IMG * 3];
        unsigned char *p = rgb;
        unsigned x, y;

        // La imagen resultante tendrá el nombre dado por la variable 'nb'
        FILE *fp = fopen(nb, "wb");

        // Transformamos las 3 matrices en una arreglo unidimensional
        for (y = 0; y < H_IMG; y++)
            for (x = 0; x < W_IMG; x++) {
                *p++ = red_layer[y][x];   /* R */
                *p++ = green_layer[y][x]; /* G */
                *p++ = blue_layer[y][x];  /* B */
            }
        // La función svpng() transforma las 3 matrices RGB en una imagen PNG
        svpng(fp, W_IMG, H_IMG, rgb, 0);
        fclose(fp);
        delete[] rgb;
    }
};

#endif
