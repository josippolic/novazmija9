#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <windows.h>
#include <time.h>
#include <string.h>

#define WIDTH 40
#define HEIGHT 20
#define MAX_SNAKE 1000
#define MAX_SCORES 1000
#define TARGET_SCORE 1000

typedef struct {
    int x, y;
} Point;

typedef struct {
    char name[100];
    char score[20];
    char timeStr[20];
    char lives[10];
    char reason[50];
} ScoreEntry;

/* ================= GLOBALS ================= */
Point snake[MAX_SNAKE];
Point food;
ScoreEntry highscoreEntries[MAX_SCORES];

int snakeLen;
int dx = 1, dy = 0;
int score = 0;
int lives = 3;
int delayMs = 150;

int paused = 0;
int returnToMenu = 0;
int restartGame = 0;
int soundOn = 1;

time_t startTime;
char playerName[100] = "";

const char* SCORE_PATH = "C:\\Users\\Dark Prince\\source\\repos\\novazmija9\\x64\\Debug\\score.txt";/*zamijeniti sa svojom putanjom za spremanje*/

/* ================= CONSOLE ================= */
void gotoxy(int x, int y) {
    COORD c;
    c.X = (SHORT)x;
    c.Y = (SHORT)y;
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), c);
}

void setColor(int c) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), c);
}

/* ================= SOUND ================= */
void snd(int f, int d) {
    if (soundOn) Beep(f, d);
}

void soundMenu() {
    snd(659, 150);
    snd(587, 150);
    snd(370, 300);
    snd(415, 300);
}

void soundEat() {
    snd(800, 120);
}

void soundWall() {
    snd(200, 300);
}

void soundSelf() {
    snd(120, 500);
}

void soundLifeLost() {
    snd(300, 150);
    snd(200, 150);
}

void soundPause() {
    snd(600, 120);
}

void soundRestart() {
    snd(500, 100);
    snd(700, 100);
}

void soundVictory() {
    snd(900, 120);
    snd(1100, 120);
    snd(1300, 200);
}

/* ================= SNAKE ================= */
void resetSnake() {
    snakeLen = 3;
    snake[0].x = WIDTH / 2;
    snake[0].y = HEIGHT / 2;

    snake[1].x = WIDTH / 2 - 1;
    snake[1].y = HEIGHT / 2;

    snake[2].x = WIDTH / 2 - 2;
    snake[2].y = HEIGHT / 2;

    dx = 1;
    dy = 0;
}

void placeFood() {
    int ok, i;

    do {
        ok = 1;
        food.x = rand() % WIDTH;
        food.y = rand() % HEIGHT;

        for (i = 0; i < snakeLen; i++) {
            if (snake[i].x == food.x && snake[i].y == food.y) {
                ok = 0;
                break;
            }
        }
    } while (!ok);
}

/* ================= DRAW ================= */
void drawBorderTop() {
    int i;
    printf("%c", 201);
    for (i = 0; i < WIDTH; i++) printf("%c", 205);
    printf("%c\n", 187);
}

void drawBorderBottom() {
    int i;
    printf("%c", 200);
    for (i = 0; i < WIDTH; i++) printf("%c", 205);
    printf("%c\n", 188);
}

void drawGame() {
    int x, y, i;

    gotoxy(0, 0);
    setColor(11);

    printf("SNAKE | Score: %04d/%04d | Lives: %d | Sound: %-3s",
        score, TARGET_SCORE, lives, soundOn ? "ON" : "OFF");

    if (paused) printf(" | PAUSED");
    printf("                \n");

    printf("Controls: P Pause | M Menu | R Restart | V Mute | WASD / Arrows    \n");

    setColor(7);
    drawBorderTop();

    for (y = 0; y < HEIGHT; y++) {
        printf("%c", 186);

        for (x = 0; x < WIDTH; x++) {
            int drawn = 0;

            if (x == food.x && y == food.y) {
                setColor(12);
                printf("*");
                setColor(7);
                drawn = 1;
            }

            for (i = 0; i < snakeLen && !drawn; i++) {
                if (snake[i].x == x && snake[i].y == y) {
                    setColor(i == 0 ? 10 : 2);
                    printf(i == 0 ? "O" : "o");
                    setColor(7);
                    drawn = 1;
                }
            }

            if (!drawn) printf(" ");
        }

        printf("%c\n", 186);
    }

    drawBorderBottom();
}

/* ================= SCORE ================= */
void askPlayerNameIfEmpty() {
    if (strlen(playerName) == 0) {
        system("cls");
        printf("Unesite ime igraca: ");
        fgets(playerName, sizeof(playerName), stdin);
        playerName[strcspn(playerName, "\n")] = 0;

        if (strlen(playerName) == 0) {
            strcpy(playerName, "Nepoznati igrac");
        }
    }
}

void saveScore(const char* reason) {
    FILE* f;
    int t;

    askPlayerNameIfEmpty();

    f = fopen(SCORE_PATH, "a");
    if (!f) return;

    t = (int)(time(NULL) - startTime);

    fprintf(f, "%s | Score: %04d/%04d | Time: %d sec | Lives left: %d | Reason: %s\n",
        playerName, score, TARGET_SCORE, t, lives, reason);

    fclose(f);
}

/* ================= HIGHSCORE HELPERS ================= */
int loadScores(ScoreEntry arr[], int maxCount) {
    FILE* f = fopen(SCORE_PATH, "r");
    int count = 0;
    char line[512];

    if (!f) return 0;

    while (count < maxCount && fgets(line, sizeof(line), f)) {
        int parsed;

        arr[count].name[0] = '\0';
        arr[count].score[0] = '\0';
        arr[count].timeStr[0] = '\0';
        arr[count].lives[0] = '\0';
        arr[count].reason[0] = '\0';

        parsed = sscanf(line,
            " %99[^|]| Score: %19[^|]| Time: %19[^|]| Lives left: %9[^|]| Reason: %49[^\n]",
            arr[count].name,
            arr[count].score,
            arr[count].timeStr,
            arr[count].lives,
            arr[count].reason);

        if (parsed >= 5) {
            int len = (int)strlen(arr[count].name);
            while (len > 0 && arr[count].name[len - 1] == ' ') {
                arr[count].name[len - 1] = '\0';
                len--;
            }
            count++;
        }
    }

    fclose(f);
    return count;
}

void saveAllScores(ScoreEntry arr[], int count) {
    FILE* f = fopen(SCORE_PATH, "w");
    int i;

    if (!f) return;

    for (i = 0; i < count; i++) {
        fprintf(f, "%s | Score: %s | Time: %s | Lives left: %s | Reason: %s\n",
            arr[i].name,
            arr[i].score,
            arr[i].timeStr,
            arr[i].lives,
            arr[i].reason);
    }

    fclose(f);
}

void deleteScoreAt(ScoreEntry arr[], int* count, int index) {
    int i;

    if (index < 0 || index >= *count) return;

    for (i = index; i < *count - 1; i++) {
        arr[i] = arr[i + 1];
    }

    (*count)--;
    saveAllScores(arr, *count);
}

void clearAllScores() {
    FILE* f = fopen(SCORE_PATH, "w");
    if (f) fclose(f);
}

int getNameColumnWidth(ScoreEntry entries[], int count) {
    int maxLen = 3;
    int i;

    for (i = 0; i < count; i++) {
        int len = (int)strlen(entries[i].name);
        if (len > maxLen) maxLen = len;
    }

    maxLen += 2;

    if (maxLen < 22) maxLen = 22;
    if (maxLen > 80) maxLen = 80;

    return maxLen;
}

void printSeparator(int nameWidth) {
    int total = 3 + 1 + nameWidth + 1 + 12 + 1 + 10 + 1 + 8 + 1 + 20;
    int i;

    for (i = 0; i < total; i++) printf("-");
    printf("\n");
}

/* ================= HIGHSCORE ================= */
void showHighscore() {
    int selected = 0;

    while (1) {
        int count = loadScores(highscoreEntries, MAX_SCORES);
        int nameWidth;
        int c;

        system("cls");
        printf("=============== HIGHSCORE ===============\n\n");

        if (count <= 0) {
            printf("Nema high score zapisa.\n\n");
            printf("ESC - povratak\n");

            c = _getch();
            if (c == 27) {
                return;
            }
            continue;
        }

        if (selected < 0) selected = 0;
        if (selected >= count) selected = count - 1;

        nameWidth = getNameColumnWidth(highscoreEntries, count);

        printf("Strelice gore/dolje = odabir | DEL = obrisi zapis | D = obrisi sve | ESC = izlaz\n\n");

        printf("%-3s %-*s %-12s %-10s %-8s %-20s\n",
            "", nameWidth, "IME", "SCORE", "TIME", "LIVES", "REASON");

        printSeparator(nameWidth);

        {
            int i;
            for (i = 0; i < count; i++) {
                if (i == selected) {
                    setColor(240);
                    printf(">  %-*s %-12s %-10s %-8s %-20s\n",
                        nameWidth,
                        highscoreEntries[i].name,
                        highscoreEntries[i].score,
                        highscoreEntries[i].timeStr,
                        highscoreEntries[i].lives,
                        highscoreEntries[i].reason);
                    setColor(7);
                }
                else {
                    printf("   %-*s %-12s %-10s %-8s %-20s\n",
                        nameWidth,
                        highscoreEntries[i].name,
                        highscoreEntries[i].score,
                        highscoreEntries[i].timeStr,
                        highscoreEntries[i].lives,
                        highscoreEntries[i].reason);
                }
            }
        }

        c = _getch();

        if (c == 0 || c == 224) {
            c = _getch();

            if (c == 72 && selected > 0) {
                selected--;
            }
            else if (c == 80 && selected < count - 1) {
                selected++;
            }
            else if (c == 83 && count > 0) {
                char conf;
                system("cls");
                printf("Obrisati zapis za igraca \"%s\"? (Y/N)\n", highscoreEntries[selected].name);

                conf = _getch();
                printf("%c\n", conf);

                if (conf == 'y' || conf == 'Y') {
                    deleteScoreAt(highscoreEntries, &count, selected);
                    if (selected >= count && selected > 0) selected--;
                    printf("Zapis obrisan.\n");
                }
                else {
                    printf("Brisanje otkazano.\n");
                }
                Sleep(700);
            }
        }
        else if (c == 'd' || c == 'D') {
            char conf;
            system("cls");
            printf("Obrisati SVE highscore zapise? (Y/N)\n");

            conf = _getch();
            printf("%c\n", conf);

            if (conf == 'y' || conf == 'Y') {
                clearAllScores();
                selected = 0;
                printf("Svi zapisi su obrisani.\n");
            }
            else {
                printf("Brisanje otkazano.\n");
            }
            Sleep(700);
        }
        else if (c == 27) {
            return;
        }
    }
}

/* ================= INPUT ================= */
void inputGame() {
    int c;

    if (!_kbhit()) return;

    c = _getch();

    if (c == 0 || c == 224) {
        c = _getch();
        if (!paused) {
            if (c == 72 && dy == 0) { dx = 0; dy = -1; }
            else if (c == 80 && dy == 0) { dx = 0; dy = 1; }
            else if (c == 75 && dx == 0) { dx = -1; dy = 0; }
            else if (c == 77 && dx == 0) { dx = 1; dy = 0; }
        }
        return;
    }

    if (!paused) {
        if ((c == 'w' || c == 'W') && dy == 0) { dx = 0; dy = -1; }
        else if ((c == 's' || c == 'S') && dy == 0) { dx = 0; dy = 1; }
        else if ((c == 'a' || c == 'A') && dx == 0) { dx = -1; dy = 0; }
        else if ((c == 'd' || c == 'D') && dx == 0) { dx = 1; dy = 0; }
    }

    if (c == 'v' || c == 'V') soundOn = !soundOn;
    else if (c == 'p' || c == 'P') { paused = !paused; soundPause(); }
    else if (c == 'm' || c == 'M') returnToMenu = 1;
    else if (c == 'r' || c == 'R') { restartGame = 1; soundRestart(); }
    else if (c == 'q' || c == 'Q') exit(0);
}

/* ================= UPDATE ================= */
void updateGame() {
    int i;

    for (i = snakeLen - 1; i > 0; i--) {
        snake[i] = snake[i - 1];
    }

    snake[0].x += dx;
    snake[0].y += dy;

    if (snake[0].x < 0 || snake[0].x >= WIDTH ||
        snake[0].y < 0 || snake[0].y >= HEIGHT) {
        soundWall();
        soundLifeLost();
        lives--;

        if (lives <= 0) {
            saveScore("Wall collision");
            returnToMenu = 1;
            return;
        }

        resetSnake();
        placeFood();
        return;
    }

    for (i = 1; i < snakeLen; i++) {
        if (snake[0].x == snake[i].x && snake[0].y == snake[i].y) {
            soundSelf();
            saveScore("Self collision");
            returnToMenu = 1;
            return;
        }
    }

    if (snake[0].x == food.x && snake[0].y == food.y) {
        soundEat();

        if (snakeLen < MAX_SNAKE) {
            snake[snakeLen] = snake[snakeLen - 1];
            snakeLen++;
        }

        score += (score < 100) ? 1 : 2;
        placeFood();

        if (score >= TARGET_SCORE) {
            soundVictory();
            saveScore("Victory");
            returnToMenu = 1;
            return;
        }
    }
}

/* ================= MENU ================= */
int menu() {
    const char* items[] = {
        "Start game",
        "Unesi ime igraca",
        "Highscore",
        "Izlaz"
    };
    int sel = 0;

    soundMenu();

    while (1) {
        int i;
        int c;

        system("cls");
        printf("===== S N A K E =====\n\n");

        for (i = 0; i < 4; i++) {
            if (i == sel) {
                setColor(240);
                printf(" > %s\n", items[i]);
                setColor(7);
            }
            else {
                printf("   %s\n", items[i]);
            }
        }

        c = _getch();
        if (c == 0 || c == 224) {
            c = _getch();
            if (c == 72 && sel > 0) sel--;
            else if (c == 80 && sel < 3) sel++;
        }
        else if (c == 13) {
            return sel;
        }
    }
}

/* ================= MAIN ================= */
int main() {
    CONSOLE_CURSOR_INFO ci;
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);

    srand((unsigned)time(NULL));
    SetConsoleOutputCP(437);
    SetConsoleCP(437);

    ci.dwSize = 1;
    ci.bVisible = FALSE;
    SetConsoleCursorInfo(hConsole, &ci);

    while (1) {
        int choice = menu();

        if (choice == 3)
            break;

        if (choice == 2) {
            showHighscore();
            continue;
        }

        if (choice == 1) {
            system("cls");
            printf("Unesite ime igraca: ");
            fgets(playerName, sizeof(playerName), stdin);
            playerName[strcspn(playerName, "\n")] = 0;

            if (strlen(playerName) == 0) {
                strcpy(playerName, "Nepoznati igrac");
            }
        }

        score = 0;
        lives = 3;
        paused = 0;
        returnToMenu = 0;
        restartGame = 0;

        startTime = time(NULL);
        resetSnake();
        placeFood();

        system("cls");

        while (!returnToMenu) {
            if (restartGame) {
                restartGame = 0;
                score = 0;
                lives = 3;
                paused = 0;
                returnToMenu = 0;
                startTime = time(NULL);
                resetSnake();
                placeFood();
                system("cls");
            }

            inputGame();

            if (!paused)
                updateGame();

            if (returnToMenu)
                break;

            drawGame();
            Sleep(delayMs);
        }
    }

    ci.dwSize = 1;
    ci.bVisible = TRUE;
    SetConsoleCursorInfo(hConsole, &ci);

    system("cls");
    return 0;
}
