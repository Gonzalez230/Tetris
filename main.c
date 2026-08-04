#include <stdio.h> 
#include <windows.h> 
#include <mmsystem.h> 
#include <conio.h> 
#include <stdlib.h> 
#include <time.h> 

// ============================================================================
// 1. CONFIGURACIÓN (Evitar "Magic Numbers")
// ============================================================================
#define BOARD_ROWS 20
#define BOARD_COLS 10 
#define TARGET_FPS_MS 33

// ============================================================================
// 2. DOMINIO / ESTADO DEL JUEGO (Data Layer)
// ============================================================================
// Agrupamos TODAS las variables sueltas en una sola entidad.
typedef struct {
    int board[BOARD_ROWS][BOARD_COLS];
    int activePiece[4][4];
    int pieceX;
    int pieceY;
    int nextPiece;
    int score;
    int level;
    int gravityThreshold;
    int currentTick;
    int isRunning;
} GameState;


// ============================================================================
// 3. MOTOR DEL JUEGO (Lógica y Físicas) - Prefijo: "Engine_"
// ============================================================================

// El uso de 'static' hace que estas variables y funciones sean PRIVADAS. 
// La interfaz gráfica no tiene por qué saber cómo son las matrices matemáticas.
static const int TETROMINOS[7][4][4] = {
    {{0,0,0,0}, {1,1,1,1}, {0,0,0,0}, {0,0,0,0}}, // I
    {{0,0,0,0}, {0,1,1,0}, {0,1,1,0}, {0,0,0,0}}, // O
    {{0,0,0,0}, {0,1,0,0}, {1,1,1,0}, {0,0,0,0}}, // T
    {{0,0,0,0}, {0,1,1,0}, {1,1,0,0}, {0,0,0,0}}, // S
    {{0,0,0,0}, {1,1,0,0}, {0,1,1,0}, {0,0,0,0}}, // Z
    {{0,0,0,0}, {1,0,0,0}, {1,1,1,0}, {0,0,0,0}}, // J
    {{0,0,0,0}, {0,0,1,0}, {1,1,1,0}, {0,0,0,0}}, // L
};

// Función Privada (Utility)
static int checkCollision(const GameState* state, int pieceMatrix[4][4], int futureX, int futureY) {
    for (int py = 0; py < 4; py++){
        for (int px = 0; px < 4; px++){
            if (pieceMatrix[py][px] != 0){
                int checkX = futureX + px;
                int checkY = futureY + py;
                if (checkX < 0 || checkX >= BOARD_COLS || checkY >= BOARD_ROWS) return 1; 
                if (checkY >= 0 && state->board[checkY][checkX] != 0) return 1; 
            }
        }
    }
    return 0; 
}

// Función Privada
static void clearLines(GameState* state) {
    int linesCleared = 0; 
    for (int y = BOARD_ROWS - 1; y >= 0; y--) {
        int isFull = 1;
        for (int x = 0; x < BOARD_COLS; x++) {
            if (state->board[y][x] == 0) {
                isFull = 0; break; 
            }
        }
        if (isFull) {
            for (int moveY = y; moveY > 0; moveY--) {
                for (int x = 0; x < BOARD_COLS; x++) state->board[moveY][x] = state->board[moveY - 1][x];
            }
            for (int x = 0; x < BOARD_COLS; x++) state->board[0][x] = 0;
            y++;
            linesCleared++;
        }
    }

    // Cálculo de puntuación (SRP: Separamos la matemática del dibujado)
    if (linesCleared > 0) {
        if (linesCleared == 1) state->score += 40 * state->level;
        else if (linesCleared == 2) state->score += 100 * state->level;
        else if (linesCleared == 3) state->score += 300 * state->level;
        else if (linesCleared == 4) state->score += 1200 * state->level;

        state->level = (state->score / 500) + 1;
        state->gravityThreshold = 16 - state->level;
        if (state->gravityThreshold < 1) state->gravityThreshold = 1;
    }
}

// API PÚBLICA DEL MOTOR (Se pasan punteros al estado para evitar copias masivas de memoria)
void Engine_SpawnPiece(GameState* state, int pieceType) {
    // Cláusula de guarda (Guard Clause): Previene crashes si llega un puntero nulo
    if (state == NULL) return; 

    state->pieceX = 3; 
    state->pieceY = 0;
    for (int y = 0; y < 4; y++){
        for (int x = 0; x < 4; x++) {
            state->activePiece[y][x] = TETROMINOS[pieceType][y][x] ? pieceType + 1 : 0;
        }
    }
}

void Engine_Init(GameState* state) {
    if (state == NULL) return;
    
    // Inicialización en cero (Memoria limpia)
    memset(state, 0, sizeof(GameState));
    
    state->isRunning = 1;
    state->level = 1;
    state->gravityThreshold = 15;
    state->nextPiece = rand() % 7;
    
    Engine_SpawnPiece(state, rand() % 7);
}

void Engine_MoveHorizontal(GameState* state, int direction) {
    if (!checkCollision(state, state->activePiece, state->pieceX + direction, state->pieceY)) {
        state->pieceX += direction;
    }
}

void Engine_Rotate(GameState* state) {
    int tempPiece[4][4] = {0};
    for (int y = 0; y < 4; y++){
        for (int x = 0; x < 4; x++) tempPiece[y][x] = state->activePiece[3 - x][y];
    }
    if (!checkCollision(state, tempPiece, state->pieceX, state->pieceY)) {
        for (int y = 0; y < 4; y++) {
            for (int x = 0; x < 4; x++) state->activePiece[y][x] = tempPiece[y][x];
        }
    }
}

void Engine_ApplyGravity(GameState* state) {
    state->currentTick++;
    if (state->currentTick >= state->gravityThreshold) {
        if (!checkCollision(state, state->activePiece, state->pieceX, state->pieceY + 1)) {
            state->pieceY++;
        } else {
            // Fusionar pieza con el tablero
            for (int py = 0; py < 4; py++) {
                for (int px = 0; px < 4; px++) {
                    if (state->activePiece[py][px] != 0) {
                        state->board[state->pieceY + py][state->pieceX + px] = state->activePiece[py][px];
                    }
                }
            }
            clearLines(state);
            Engine_SpawnPiece(state, state->nextPiece);
            state->nextPiece = rand() % 7; 
            
            // Game Over Check
            if (checkCollision(state, state->activePiece, state->pieceX, state->pieceY)){
                state->isRunning = 0;
            }
        }
        state->currentTick = 0;
    }
}


// ============================================================================
// 4. CAPA DE RENDERIZADO (Vista) - Prefijo: "Render_"
// ============================================================================

// El renderizado es estricto: recibe "const GameState*" 
// Promete por contrato (Const Correctness) que jamás modificará la matriz del juego.
static const char* COLORS[] = {
    "\033[0m", "\033[36m", "\033[33m", "\033[35m", 
    "\033[32m", "\033[31m", "\033[34m", "\033[37m"
};

void Render_Init() {
    printf("\033[?25l"); // Ocultar cursor
}

void Render_Cleanup() {
    printf("\033[?25h"); // Mostrar cursor
    fflush(stdout);
}

void Render_DrawFrame(const GameState* state) {
    if (state == NULL) return;

    printf("\033[H"); // Regresar cursor sin borrar (Doble Buffering efecto)
    printf("%s", COLORS[0]);
    printf("   T E T R I S\n");
    printf(" (Senior Edition)\n\n");
    printf(" LEVEL: %d   SCORE: %d\n\n", state->level, state->score);
    
    for (int y = 0; y < BOARD_ROWS; y++){
        printf("<!");
        for(int x = 0; x < BOARD_COLS; x++){
            int cellValue = 0; 
            // 1. Proyectar pieza activa
            if(y >= state->pieceY && y < state->pieceY + 4 && x >= state->pieceX && x < state->pieceX + 4){
                if (state->activePiece[y - state->pieceY][x - state->pieceX] != 0) {
                    cellValue = state->activePiece[y - state->pieceY][x - state->pieceX];
                }
            }
            // 2. Proyectar fondo si no hay pieza
            if(cellValue == 0 && state->board[y][x] != 0){
                cellValue = state->board[y][x];
            }

            if(cellValue != 0) printf("%s[]%s", COLORS[cellValue], COLORS[0]);
            else printf(" .");
        }
        printf("!>"); 
        
        // UI Lateral
        if (y == 2) printf("    NEXT:");
        else if (y >= 4 && y < 8) {
            printf("    "); 
            for (int nx = 0; nx < 4; nx++) {
                if (TETROMINOS[state->nextPiece][y - 4][nx] != 0) 
                    printf("%s[]%s", COLORS[state->nextPiece + 1], COLORS[0]); 
                else 
                    printf("  "); 
            }
        }
        printf("\n"); 
    }
    printf("  ====================\n");
    fflush(stdout); // Volcar buffer de memoria
}

// ============================================================================
// 5. CONTROLADOR (Input y Game Loop)
// ============================================================================

void Input_ProcessKeyboard(GameState* state) {
    while (_kbhit()) {
        char key = _getch();
        if (key == 'q' || key == 'Q') state->isRunning = 0;
        else if (key == 'a' || key == 'A') Engine_MoveHorizontal(state, -1);
        else if (key == 'd' || key == 'D') Engine_MoveHorizontal(state, 1);
        else if (key == 'w' || key == 'W') Engine_Rotate(state);
        else if (key == 's' || key == 'S') {
            if (!checkCollision(state, state->activePiece, state->pieceX, state->pieceY + 1)) {
                state->pieceY++;
                state->score += 1; 
            }
        }
    }
}

int main() {
    // 1. Optimización del buffer de la consola
    char printBuffer[8192];
    setvbuf(stdout, printBuffer, _IOFBF, sizeof(printBuffer));
    
    srand(time(NULL));
    Render_Init();

    // 2. Instanciación del Estado (Memoria Local)
    GameState gameState;
    Engine_Init(&gameState); // Pasamos el puntero (la llave de la memoria)

    PlaySound("volt.wav", NULL, SND_FILENAME | SND_ASYNC | SND_LOOP);

    // 3. El Bucle Principal (Limpio, legible, una sola responsabilidad por línea)
    while (gameState.isRunning) {
        Input_ProcessKeyboard(&gameState);
        Engine_ApplyGravity(&gameState);
        Render_DrawFrame(&gameState);
        
        Sleep(TARGET_FPS_MS);
    }
    
    // 4. Limpieza (Tear Down)
    PlaySound(NULL, 0, 0);
    Render_Cleanup();
    
    printf("\nGame Over! Llegaste al Nivel %d con %d Puntos.\n", gameState.level, gameState.score);
    return 0;
}