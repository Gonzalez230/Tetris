#include <stdio.h> 
#include <windows.h> 
#include <mmsystem.h> // Librería multimedia de Windows para el audio
#include <conio.h> 
#include <stdlib.h> 
#include <time.h> 

#define ROWS 20
#define COLUMNS 10 

const char* COLORS[] = {
    "\033[0m",    
    "\033[36m",   // Cyan (I)
    "\033[33m",   // Amarillo (O)
    "\033[35m",   // Magenta (T)
    "\033[32m",   // Verde (S)
    "\033[31m",   // Rojo (Z)
    "\033[34m",   // Azul (J)
    "\033[37m"    // Blanco (L)
};

const int TETROMINOS[7][4][4] = {
    {{0,0,0,0}, {1,1,1,1}, {0,0,0,0}, {0,0,0,0}},
    {{0,0,0,0}, {0,1,1,0}, {0,1,1,0}, {0,0,0,0}},
    {{0,0,0,0}, {0,1,0,0}, {1,1,1,0}, {0,0,0,0}},
    {{0,0,0,0}, {0,1,1,0}, {1,1,0,0}, {0,0,0,0}},
    {{0,0,0,0}, {1,1,0,0}, {0,1,1,0}, {0,0,0,0}},
    {{0,0,0,0}, {1,0,0,0}, {1,1,1,0}, {0,0,0,0}},
    {{0,0,0,0}, {0,0,1,0}, {1,1,1,0}, {0,0,0,0}},
};

void clearScreen(){
    printf("\033[H"); 
}

void spawnPiece(int activePiece[4][4], int pieceType) {
    for (int y = 0; y < 4; y++){
        for (int x = 0; x < 4; x++) {
            if (TETROMINOS[pieceType][y][x] != 0) {
                activePiece[y][x] = pieceType + 1;
            } else {
                activePiece[y][x] = 0;
            }
        }
    }
}

int checkCollision(int board[ROWS][COLUMNS],int pieceMatrix[4][4], int futureX, int futureY) {
    for (int py = 0; py < 4; py++){
        for (int px = 0; px < 4; px++){
            if (pieceMatrix[py][px] != 0){
                int checkX = futureX + px;
                int checkY = futureY + py;
            
                if (checkX < 0 || checkX >= COLUMNS || checkY >= ROWS) return 1; 
                if (checkY >= 0 && board[checkY][checkX] != 0) return 1; 
            }
        }
    }
    return 0; 
}

int clearLines(int board[ROWS][COLUMNS]) {
    int linesCleared = 0; 
    for (int y = ROWS - 1; y >= 0; y--) {
        int isFull = 1;
        for (int x = 0; x < COLUMNS; x++) {
            if (board[y][x] == 0) {
                isFull = 0; 
                break; 
            }
        }
        if (isFull) {
            for (int moveY = y; moveY > 0; moveY--) {
                for (int x = 0; x < COLUMNS; x++) board[moveY][x] = board[moveY- 1][x];
            }
            for (int x = 0; x < COLUMNS; x++) board[0][x] = 0;
            y++;
            linesCleared++;
        }
    }
    return linesCleared; 
}

int main(){

    //Creamos un búfer en memoria de 8KB para agrupar todos los printf
    char printBuffer[8192];
    setvbuf(stdout, printBuffer, _IOFBF, sizeof(printBuffer));


    //Ocultamos el cursor de la terminal
    printf("\033[?25l");

    srand(time(NULL));

    int board[ROWS][COLUMNS] = {0};
    int gameRunning = 1;

    int score = 0;
    int level = 1;
    int gravityThreshold = 15; 

    int activePiece[4][4] = {0};
    int pieceX = 3; 
    int pieceY = 0; 
    int ticks = 0; 
    
    int nextPiece = rand() % 7;
    spawnPiece(activePiece, rand() % 7);

    // Disparamos la música en bucle asíncrono justo antes de que inicie el juego
    PlaySound("volt.wav", NULL, SND_FILENAME | SND_ASYNC | SND_LOOP);

    while(gameRunning){
        while (_kbhit()) {
            char key = _getch();
            if (key == 'q' || key == 'Q') gameRunning = 0;
            else if (key == 'a' || key == 'A') {
                if (!checkCollision(board, activePiece, pieceX - 1, pieceY)) pieceX--;
            }
            else if (key == 'd' || key == 'D'){
                if (!checkCollision(board, activePiece, pieceX + 1, pieceY)) pieceX++;
            }
            else if (key == 'w' || key == 'W') {
                int tempPiece[4][4] = {0};
                for (int y = 0; y < 4; y++){
                    for (int x = 0; x < 4; x++) tempPiece[y][x] = activePiece[3 - x][y];
                }
                if (!checkCollision(board, tempPiece, pieceX, pieceY)) {
                    for (int y = 0; y < 4; y++) {
                        for (int x = 0; x < 4; x++) activePiece[y][x] = tempPiece[y][x];
                    }
                }
            }
            else if (key == 's' || key == 'S') {
                if (!checkCollision(board, activePiece, pieceX, pieceY + 1)) {
                    pieceY++;
                    score += 1; 
                }
            }
        }

        ticks++;
        if (ticks >= gravityThreshold) {
            if (!checkCollision(board, activePiece, pieceX, pieceY + 1)) {
                pieceY++;
            } else {
                for (int py = 0; py < 4; py++) {
                    for (int px = 0; px < 4; px++) {
                        if (activePiece[py][px] != 0) {
                            board[pieceY + py][pieceX + px] = activePiece[py][px];
                        }
                    }
                }

                int lines = clearLines(board);
                if (lines > 0) {
                    if (lines == 1) score += 40 * level;
                    else if (lines == 2) score += 100 * level;
                    else if (lines == 3) score += 300 * level;
                    else if (lines == 4) score += 1200 * level;

                    level = (score / 500) + 1;
                    gravityThreshold = 16 - level;
                    if (gravityThreshold < 1) gravityThreshold = 1;
                }

                spawnPiece(activePiece, nextPiece);
                nextPiece = rand() % 7; 
                
                pieceY = 0;
                pieceX = 3;

                if (checkCollision(board, activePiece, pieceX, pieceY)){
                    gameRunning = 0;
                }
            }
            ticks = 0;
        }

        clearScreen();
        printf("%s", COLORS[0]);
        printf("   T E T R I S\n");
        printf(" (Windows Edition)\n\n");
        printf(" LEVEL: %d   SCORE: %d\n\n", level, score);
        printf(" A(Izq), D(Der), S(Bajar), W(Rotar)\n\n");

        for (int y = 0; y < ROWS; y++){
            printf("<!");
            for(int x = 0; x < COLUMNS; x++){
                int cellValue = 0; 

                if(y >= pieceY && y < pieceY + 4 && x >= pieceX && x < pieceX + 4){
                    if (activePiece[y - pieceY][x - pieceX] != 0) {
                        cellValue = activePiece[y - pieceY][x - pieceX];
                    }
                }
                
                if(cellValue == 0 && board[y][x] != 0){
                    cellValue = board[y][x];
                }

                if(cellValue != 0){
                    printf("%s[]%s", COLORS[cellValue], COLORS[0]);
                } else {
                    printf(" .");
                }
            }
            
            printf("!>"); 

            if (y == 2) {
                printf("    SIGUIENTE:");
            }
            else if (y >= 4 && y < 8) {
                printf("    "); 
                for (int nx = 0; nx < 4; nx++) {
                    if (TETROMINOS[nextPiece][y - 4][nx] != 0) {
                        printf("%s[]%s", COLORS[nextPiece + 1], COLORS[0]); 
                    } else {
                        printf("  "); 
                    }
                }
            }

            printf("\n"); 
        }

        printf("  ====================\n");
        Sleep(33);
    }
    
    // OPCIONAL: Apagar la música cuando pierdes (NULL elimina cualquier sonido actual)
    PlaySound(NULL, 0, 0);

    //Volvemos a mostrar el cursor en la terminal
    printf("\033[?25h");

    printf("\n¡Juego terminado! Llegaste al Nivel %d con %d Puntos.\n", level, score);

    //es para asegurarnos de que se imprime la memoria del mensaje final
    fflush(stdout);
    
    return 0;
}