#include <stdio.h> // Libreria para usar printf e imprimir mensajes en la consola
#include <windows.h> // API nativa de Windows (Para Sleep)
#include <conio.h> // Para leer el teclado sin bloquear (_kbhit, _getch)
#include <stdlib.h> // Libreria para usar la aleatoriedad con (srand() y rand())
#include <time.h> // Libreria para que lea el reloj del sistema

#define ROWS 20
#define COLUMNS 10

//Paleta de colores ANSI
const char* COLORS[] = {
    "\033[0m",    // 0: Reset (Color por defecto para el texto y paredes)
    "\033[36m",   // 1: Cyan (I)
    "\033[33m",   // 2: Amarillo (O)
    "\033[35m",   // 3: Magenta (T)
    "\033[32m",   // 4: Verde (S)
    "\033[31m",   // 5: Rojo (Z)
    "\033[34m",   // 6: Azul (J)
    "\033[37m"    // 7: Blanco (L)
};

//Base de datos de todas las piezas de tetris

const int TETROMINOS[7][4][4] = {
    // 0: pieza I (la línea)
    {{0,0,0,0},
     {1,1,1,1},
     {0,0,0,0},
     {0,0,0,0}},
    // 1: Pieza O (cuadrado)
    {{0,0,0,0},
     {0,1,1,0},
     {0,1,1,0},
     {0,0,0,0}},
     // 2: Pieza T
    {{0,0,0,0},
     {0,1,0,0},
     {1,1,1,0},
     {0,0,0,0}},
     // 3: Pieza S
     {{0,0,0,0},
      {0,1,1,0},
      {1,1,0,0},
      {0,0,0,0}},
    // 4: Pieza Z
     {{0,0,0,0},
      {1,1,0,0},
      {0,1,1,0},
      {0,0,0,0}},
    // Pieza J
    {{0,0,0,0},
     {1,0,0,0},
     {1,1,1,0},
     {0,0,0,0}},
     //Pieza L
     {{0,0,0,0},
      {0,0,1,0},
      {1,1,1,0},
      {0,0,0,0}},
};

void clearScreen(){
    // Secuencia ANSI limpia, sin el corchete extra al final
    printf("\033[H\033[J"); 
}

void spawnPiece(int activePiece[4][4], int pieceType) {
    for (int y = 0; y < 4; y++){
        for (int x = 0; x < 4; x++) {
            if (TETROMINOS[pieceType][y][x] != 0) {
                // Sumamos 1 porque el pieceType va de 0 a 6, y los colores van de 1 a 7
                activePiece[y][x] = pieceType + 1;
            } else {
                activePiece[y][x] = 0;
            }
        }
    }
}

int checkCollision(int board[ROWS][COLUMNS],int pieceMatrix[4][4], int futureX, int futureY) {
    // Nuestra pieza mide 4x4, así que revisamos esos 4 espacios relativos a (futureX, futureY)
    for (int py = 0; py < 4; py++){
        for (int px = 0; px < 4; px++){
            if (pieceMatrix[py][px] != 0){
                int checkX = futureX + px;
                int checkY = futureY + py;
            
                //Programamos las paredes y el suelo para las piezas que van cayendo
                if (checkX < 0 || checkX >= COLUMNS || checkY >= ROWS) {
                    return 1; // la pieza chocara en el suelo, en la pared
                }
                //Logica para verificar si hay otro bloque congelado
                // Primero nos aseguramos de que checkY sea mayor o igual a 0 para no leer memoria inválida.
                if (checkY >= 0 && board[checkY][checkX] != 0) {
                    return 1; //la pieza chocara en otra pieza
                }
            }
        }
    }
    return 0; //todo despejado
}

//Funcion para destruccion de lineas al completar espacios con fila
int clearLines(int board[ROWS][COLUMNS]) {
    int linesCleared = 0; //Contador de líneas destruidas

    //Escaneamos desde el suelo (ROWS - 1) hacia el techo (0)
    for (int y = ROWS - 1; y >= 0; y--) {
        //asumimos que est alinea demuestra lo contrario
        int isFull = 1;
        for (int x = 0; x < COLUMNS; x++) {
            if (board[y][x] == 0) {
                isFull = 0; //Encontramos un agujero, la línea no está llena
                break; //Dejamos de buscar esa columna
            }
        }

        // Si realmente está llena
        if (isFull) {
            // Bajamos todas las filas que están por encima de 'y'
            for (int moveY = y; moveY > 0; moveY--) {
                for (int x = 0; x < COLUMNS; x++) {
                    board[moveY][x] = board[moveY- 1][x];
                }
            }
            // La fila 0 (el techo) se vacía completamente
            for (int x = 0; x < COLUMNS; x++) {
                board[0][x] = 0;
            }
            // Como acabamos de bajar una fila nueva a la posición 'y',
            // necesitamos volver a revisar esta misma fila en el siguiente ciclo.
            // Al sumar 1 aquí, contrarrestamos el 'y--' del bucle principal.
            y++;
            linesCleared++;//sumamos 1 al contador
        }
    }
    return linesCleared; // Devolvemos el total a la función main
}

int main(){
    //semilla para los números aleatorios basada en la hora actual
    srand(time(NULL));

    int board[ROWS][COLUMNS] = {0};
    int gameRunning = 1;

    // sistema de puntos y niveles
    int score = 0;
    int level = 1;
    int gravityThreshold = 15; // 15 vueltas * 33ms = ~500ms

    //variables para la pieza que está activa
    int activePiece[4][4] = {0};
    int pieceX = 3; //Empieza en la columna 3 en el centro
    int pieceY = 0; //Empieza en la fila 0, arriba de todo
    int ticks = 0; //temporizador para la gravedad
    
    spawnPiece(activePiece, rand() % 7);

    while(gameRunning){

        // Usamos 'while' en vez de 'if'
        // Esto vacía el búfer del teclado por completo en cada frame.
        while (_kbhit()) {
            char key = _getch();
            // Si el usuario presiona 'q' o 'Q', cambiamos el estado para salir del bucle
            if (key == 'q' || key == 'Q') {
                gameRunning = 0;
            }
            //Mover pieza hacia la izquierda
            else if (key == 'a' || key == 'A') {
                if (!checkCollision(board, activePiece, pieceX - 1, pieceY)){ 
                    pieceX--;
                }
            }

            //Mover pieza hacia la derecha
            else if (key == 'd' || key == 'D'){
                if (!checkCollision(board, activePiece, pieceX + 1, pieceY)){ 
                    pieceX++;
            }
        }

            //Rotar pieza
            else if (key == 'w' || key == 'W') {
                int tempPiece[4][4] = {0};

                //Aplicamos la formula matematica de rotación 90 grados hacia la derecha
                for (int y = 0; y < 4; y++){
                    for (int x = 0; x < 4; x++){
                        tempPiece[y][x] = activePiece[3 - x][y];
                    }
                }

                //La pieza rotada cae sin chocar?
                if (!checkCollision(board, tempPiece, pieceX, pieceY)) {
                    //si cabe copiamos la pieza temporal al búfer activo
                    for (int y = 0; y < 4; y++) {
                        for (int x = 0; x < 4; x++) {
                            activePiece[y][x] = tempPiece[y][x];
                        }
                    }
                }
            }
            //botón para bajar rápido
            else if (key == 's' || key == 'S') {
                //siempre preguntamos al radar primero
                if (!checkCollision(board, activePiece, pieceX, pieceY + 1)) {
                    pieceY++;
                    score += 1; // Un pequeño incentivo por jugar rápido
                }
            }
        }

        //Logica para actualizar el estado de gravedad y colisiones
        ticks++;
        if (ticks >= gravityThreshold) {
            //Logica de verificacion si chocó con el suelo o no a chocado con el suelo
            if (!checkCollision(board, activePiece, pieceX, pieceY + 1)) {
                pieceY++;
            } else {
                // Al congelar, ahora el board guardará el ID de color (1-7) en vez de 1
                for (int py = 0; py < 4; py++) {
                    for (int px = 0; px < 4; px++) {
                        if (activePiece[py][px] != 0) {
                            board[pieceY + py][pieceX + px] = activePiece[py][px];
                        }
                    }
                }

                //Capturamos cuantas lineas se destruyeron y sumamos puntos
                int lines = clearLines(board);
                if (lines > 0) {
                    if (lines == 1) score += 40 * level;
                    else if (lines == 2) score += 100 * level;
                    else if (lines == 3) score += 300 * level;
                    else if (lines == 4) score += 1200 * level;

                    //calculo de nivel y velocidad
                    level = (score / 500) + 1;
                    gravityThreshold = 16 - level;

                    //Limite de seguridad: velocidad maxima permitida es 1 tick
                    if (gravityThreshold < 1) gravityThreshold = 1;
                }

                //Generamos una nueva pieza que cae
                spawnPiece(activePiece, rand() % 7);
                pieceY = 0;
                pieceX = 3;

                // DETALLE DE CALIDAD (Game Over prematuro): 
                // Si la nueva pieza choca inmediatamente al nacer, perdimos el juego.
                if (checkCollision(board, activePiece, pieceX, pieceY)){
                    gameRunning = 0;
                }
            }
            ticks = 0;
        }

        //Dibujar renderizado del juego
        clearScreen();

        printf("%s", COLORS[0]);

        printf("   T E T R I S\n");
        printf(" (Windows Edition)\n\n");

        printf(" LEVEL: %d   SCORE: %d\n\n", level, score);
        
        printf(" Controles: A(Izq), D(Der), W(Rotar), Q(Salir)\n\n");

        // INICIALIZAMOS y = 0
        for (int y = 0; y < ROWS; y++){
            printf("<!");
            // INICIALIZAMOS x = 0. Esto es VITAL para que se reinicie en cada fila
            for(int x = 0; x < COLUMNS; x++){
                int cellValue = 0; //Guardara el color (0 si está vacio)

                //Lógica para verificar si las coordenadas "x" y "y" pertenecen a coordenadas activas
                if(y >= pieceY && y < pieceY + 4 && x >= pieceX && x < pieceX + 4){
                    if (activePiece[y - pieceY][x - pieceX] != 0) {
                        cellValue = activePiece[y - pieceY][x - pieceX];
                    }
                }

                if(cellValue == 0 && board[y][x] != 0){
                    cellValue = board[y][x];
                }

                // 3. Imprimimos el bloque con su color, o un punto vacío
                if(cellValue != 0){
                    // Imprime código de color, luego [], luego código de reset para no manchar lo demás
                    printf("%s[]%s", COLORS[cellValue], COLORS[0]);
                } else {
                    printf(" .");
                }
            }
            printf("!>\n"); 
        }

        printf("  ====================\n");

        //Controlamos el tiempo con sleep
        Sleep(33);
    }
    printf("\n¡Juego terminado! Llegaste al Nivel %d con %d Puntos.\n", level, score);
    return 0;
}