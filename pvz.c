/*
 * 植物大战僵尸（简化版）—— 纯 C 语言控制台游戏
 * ------------------------------------------------
 * 零第三方依赖，Windows 下用 MSVC(cl) 或 MinGW(gcc) 直接编译运行。
 * 用 AI 辅助编写，本人调试验证。
 *
 * 玩法：
 *   1 / 2 / 3  选择 向日葵 / 豌豆射手 / 坚果墙
 *   方向键      移动光标（行 1-5，列 1-9）
 *   回车        在光标处种下已选植物（消耗阳光）
 *   P           暂停 / 继续
 *   Q           退出；结束后 R 重新开始
 *
 *   向日葵定期产阳光，豌豆射手自动向本行僵尸射击，坚果墙阻挡僵尸。
 *   每行的割草机在僵尸逼近时自动启动，清掉本行僵尸（每行仅一次）。
 *   挡住 20 只僵尸即胜利；僵尸进入左侧房屋且割草机已用完则失败。
 */

#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <conio.h>
#include <windows.h>

#define ROWS 5
#define COLS 9
#define MAX_ZOMBIES 24
#define MAX_PEAS 80
#define TOTAL_ZOMBIES 20
#define CELL_W 3

/* 植物类型：0 空地，1 向日葵，2 豌豆射手，3 坚果墙 */
#define P_SUNFLOWER 1
#define P_PEASHOOTER 2
#define P_WALLNUT 3

/* 僵尸类型：0 普通，1 路障，2 铁桶 */
#define Z_BASIC 0
#define Z_CONE 1
#define Z_BUCKET 2

typedef struct {
    int active;
    int row;
    double x;
    int hp;
    int type;
    int eating;
} Zombie;

typedef struct {
    int active;
    int row;
    double x;
} Pea;

static int grid[ROWS][COLS];
static int plantHp[ROWS][COLS];
static int plantTimer[ROWS][COLS];
static int lawnmower[ROWS];
static Zombie zombies[MAX_ZOMBIES];
static Pea peas[MAX_PEAS];

static int sun, kills, spawned, tick, gameOver, win, paused;
static int curRow, curCol, selected;
static char message[80];

static void gotoxy(int x, int y)
{
    COORD c;
    c.X = (SHORT)x;
    c.Y = (SHORT)y;
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), c);
}

static void color(int attr)
{
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), (WORD)attr);
}

static void say(const char *s)
{
    int i;
    for (i = 0; s[i] != '\0' && i < 79; i++) message[i] = s[i];
    message[i] = '\0';
}

static void resetGame(void)
{
    int r, c, i;
    for (r = 0; r < ROWS; r++) {
        lawnmower[r] = 1;
        for (c = 0; c < COLS; c++) {
            grid[r][c] = 0;
            plantHp[r][c] = 0;
            plantTimer[r][c] = 0;
        }
    }
    for (i = 0; i < MAX_ZOMBIES; i++) zombies[i].active = 0;
    for (i = 0; i < MAX_PEAS; i++) peas[i].active = 0;
    sun = 150;
    kills = 0;
    spawned = 0;
    tick = 0;
    gameOver = 0;
    win = 0;
    paused = 0;
    curRow = 0;
    curCol = 0;
    selected = P_PEASHOOTER;
    say("准备好防线！按 1/2/3 选植物，方向键移动，回车种植");
}

static int plantCost(int type)
{
    if (type == P_SUNFLOWER) return 50;
    if (type == P_PEASHOOTER) return 100;
    if (type == P_WALLNUT) return 50;
    return 0;
}

static char plantChar(int type)
{
    if (type == P_SUNFLOWER) return 'S';
    if (type == P_PEASHOOTER) return 'P';
    if (type == P_WALLNUT) return 'N';
    return ' ';
}

static char zombieChar(int type)
{
    if (type == Z_CONE) return 'C';
    if (type == Z_BUCKET) return 'B';
    return 'Z';
}

static int zombieHp(int type)
{
    if (type == Z_CONE) return 140;
    if (type == Z_BUCKET) return 220;
    return 65;
}

static void handleInput(void)
{
    int key;
    while (_kbhit()) {
        key = _getch();
        if (key == 0 || key == 224) {
            key = _getch();
            if (key == 72 && curRow > 0) curRow--;
            else if (key == 80 && curRow < ROWS - 1) curRow++;
            else if (key == 75 && curCol > 0) curCol--;
            else if (key == 77 && curCol < COLS - 1) curCol++;
        } else if (key == '1') {
            selected = P_SUNFLOWER;
            say("已选择 向日葵 (50阳光)");
        } else if (key == '2') {
            selected = P_PEASHOOTER;
            say("已选择 豌豆射手 (100阳光)");
        } else if (key == '3') {
            selected = P_WALLNUT;
            say("已选择 坚果墙 (50阳光)");
        } else if (key == 13 || key == 10 || key == ' ') {
            int cost = plantCost(selected);
            if (grid[curRow][curCol] != 0) {
                say("这一格已经有植物了");
            } else if (sun < cost) {
                say("阳光不够！等向日葵产阳光吧");
            } else {
                sun -= cost;
                grid[curRow][curCol] = selected;
                plantHp[curRow][curCol] = (selected == P_WALLNUT) ? 400 : 100;
                plantTimer[curRow][curCol] = 0;
                say("种下了一株植物");
            }
        } else if (key == 'p' || key == 'P') {
            paused = !paused;
            say(paused ? "已暂停，按 P 继续" : "继续游戏");
        } else if (key == 'q' || key == 'Q') {
            exit(0);
        } else if ((key == 'r' || key == 'R') && gameOver) {
            resetGame();
        }
    }
}

static void spawnZombie(void)
{
    int i, type;
    for (i = 0; i < MAX_ZOMBIES; i++) {
        if (!zombies[i].active) {
            zombies[i].active = 1;
            zombies[i].row = rand() % ROWS;
            zombies[i].x = (double)COLS - 0.1;
            zombies[i].eating = 0;
            if (spawned > 10 && rand() % 3 == 0) type = Z_BUCKET;
            else if (spawned > 4 && rand() % 3 == 0) type = Z_CONE;
            else type = Z_BASIC;
            zombies[i].type = type;
            zombies[i].hp = zombieHp(type);
            spawned++;
            return;
        }
    }
}

static void updatePlants(void)
{
    int r, c, i, j, found;
    for (r = 0; r < ROWS; r++) {
        for (c = 0; c < COLS; c++) {
            if (grid[r][c] == 0) continue;
            plantTimer[r][c]++;
            if (grid[r][c] == P_SUNFLOWER && plantTimer[r][c] >= 10) {
                plantTimer[r][c] = 0;
                sun += 25;
            }
            if (grid[r][c] == P_PEASHOOTER && plantTimer[r][c] >= 5) {
                found = 0;
                for (i = 0; i < MAX_ZOMBIES; i++) {
                    if (zombies[i].active && zombies[i].row == r &&
                        zombies[i].x > c + 0.3) {
                        found = 1;
                        break;
                    }
                }
                if (found) {
                    for (j = 0; j < MAX_PEAS; j++) {
                        if (!peas[j].active) {
                            peas[j].active = 1;
                            peas[j].row = r;
                            peas[j].x = (double)c + 0.85;
                            plantTimer[r][c] = 0;
                            break;
                        }
                    }
                }
            }
        }
    }
}

static void updatePeas(void)
{
    int i, j;
    for (i = 0; i < MAX_PEAS; i++) {
        if (!peas[i].active) continue;
        peas[i].x += 0.55;
        if (peas[i].x >= COLS) {
            peas[i].active = 0;
            continue;
        }
        for (j = 0; j < MAX_ZOMBIES; j++) {
            if (!zombies[j].active || zombies[j].row != peas[i].row) continue;
            if (fabs(zombies[j].x - peas[i].x) < 0.45) {
                zombies[j].hp -= 25;
                peas[i].active = 0;
                if (zombies[j].hp <= 0) {
                    zombies[j].active = 0;
                    kills++;
                }
                break;
            }
        }
    }
}

static void killRow(int row)
{
    int i;
    for (i = 0; i < MAX_ZOMBIES; i++) {
        if (zombies[i].active && zombies[i].row == row) {
            zombies[i].active = 0;
            kills++;
        }
    }
}

static void updateZombies(void)
{
    int i, c;
    double speed;
    for (i = 0; i < MAX_ZOMBIES; i++) {
        if (!zombies[i].active) continue;
        c = (int)zombies[i].x;

        if (zombies[i].eating) {
            if (c >= 0 && c < COLS && grid[zombies[i].row][c] != 0) {
                if (tick % 2 == 0) plantHp[zombies[i].row][c] -= 12;
                if (plantHp[zombies[i].row][c] <= 0) {
                    grid[zombies[i].row][c] = 0;
                    zombies[i].eating = 0;
                    say("一株植物被吃掉了！");
                }
            } else {
                zombies[i].eating = 0;
            }
            continue;
        }

        if (c >= 0 && c < COLS && grid[zombies[i].row][c] != 0 &&
            zombies[i].x < (double)c + 0.95) {
            zombies[i].x = (double)c + 0.9;
            zombies[i].eating = 1;
            continue;
        }

        speed = (zombies[i].type == Z_BASIC) ? 0.055 : 0.045;
        zombies[i].x -= speed;

        if (zombies[i].x < 0.0) {
            if (lawnmower[zombies[i].row]) {
                lawnmower[zombies[i].row] = 0;
                killRow(zombies[i].row);
                say("割草机启动！清掉了这一行的僵尸");
            } else {
                gameOver = 1;
                win = 0;
                say("僵尸进屋了！游戏失败，按 R 重开");
                return;
            }
        }
    }

    if (spawned >= TOTAL_ZOMBIES) {
        for (i = 0; i < MAX_ZOMBIES; i++) {
            if (zombies[i].active) return;
        }
        gameOver = 1;
        win = 1;
        say("恭喜！你挡住了全部 20 只僵尸，按 R 再玩一次");
    }
}

static void update(void)
{
    tick++;
    if (tick % 14 == 0 && spawned < TOTAL_ZOMBIES) spawnZombie();
    if (tick % 12 == 0) sun += 25; /* 基础阳光收入，确保游戏可推进 */
    updatePlants();
    updatePeas();
    updateZombies();
}

static void draw(void)
{
    char line[COLS * CELL_W + 3];
    int r, c, pos, i;
    system("cls");
    color(14);
    printf("========== 植物大战僵尸 · 纯 C 语言版 ==========\n");
    color(7);
    printf("阳光:%-4d  消灭:%-3d/%d  已出现:%-3d/%d  提示:%s\n",
           sun, kills, TOTAL_ZOMBIES, spawned, TOTAL_ZOMBIES, message);
    printf("选植物: [1]向日葵50  [2]豌豆射手100  [3]坚果墙50   当前:");
    color(11);
    if (selected == P_SUNFLOWER) printf("向日葵\n");
    else if (selected == P_PEASHOOTER) printf("豌豆射手\n");
    else printf("坚果墙\n");
    color(7);
    printf("操作: 方向键移动光标 回车种植 P暂停 Q退出  光标: 第%d行 第%d列\n\n",
           curRow + 1, curCol + 1);

    printf("行  ");
    for (c = 0; c < COLS; c++) printf(" %d  ", c + 1);
    printf("\n");

    for (r = 0; r < ROWS; r++) {
        for (i = 0; i < COLS * CELL_W + 2; i++) line[i] = ' ';
        line[COLS * CELL_W + 2] = '\0';
        if (lawnmower[r]) line[0] = 'M';

        for (c = 0; c < COLS; c++) {
            pos = 1 + c * CELL_W + 1;
            if (grid[r][c] != 0) line[pos] = plantChar(grid[r][c]);
            if (r == curRow && c == curCol) {
                line[1 + c * CELL_W] = '[';
                line[1 + c * CELL_W + 2] = ']';
            }
        }
        for (i = 0; i < MAX_PEAS; i++) {
            if (!peas[i].active || peas[i].row != r) continue;
            pos = 1 + (int)(peas[i].x * CELL_W);
            if (pos >= 1 && pos < COLS * CELL_W + 1) line[pos] = 'o';
        }
        for (i = 0; i < MAX_ZOMBIES; i++) {
            if (!zombies[i].active || zombies[i].row != r) continue;
            pos = 1 + (int)(zombies[i].x * CELL_W);
            if (pos >= 1 && pos < COLS * CELL_W + 1)
                line[pos] = zombieChar(zombies[i].type);
        }

        color(10);
        printf(" %d  ", r + 1);
        color(7);
        for (i = 0; i < COLS * CELL_W + 2; i++) putchar(line[i]);
        printf("\n");
    }

    printf("\n图例: S向日葵 P豌豆射手 N坚果墙 | Z普通僵尸 C路障僵尸 B铁桶僵尸\n");
    printf("      o豌豆 M割草机  [ ]光标格\n");
    if (paused) {
        color(14);
        printf("\n【已暂停】按 P 继续\n");
        color(7);
    }
    if (gameOver) {
        color(win ? 10 : 12);
        printf("\n%s\n", win ? "★★★ 胜利！★★★" : "××× 失败 ×××");
        printf("按 R 重新开始，按 Q 退出\n");
        color(7);
    }
}

int main(void)
{
    srand((unsigned)time(NULL));
    resetGame();
    while (1) {
        handleInput();
        if (!paused && !gameOver) update();
        draw();
        Sleep(120);
    }
    return 0;
}
