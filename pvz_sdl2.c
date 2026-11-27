/*
 * 植物大战僵尸（简化版） —— 用纯 C 语言 + SDL2 实现
 * --------------------------------------------------
 * 玩法：
 *   - 顶部选择植物种子（向日葵 / 豌豆射手 / 坚果墙），消耗阳光种植
 *   - 向日葵产阳光，豌豆射手发射豌豆打僵尸，坚果墙挡路
 *   - 僵尸从右边走来，吃到植物会停下来啃；走到最左边且割草机已用完则失败
 *   - 每行最左边有一台割草机，僵尸逼近时自动启动清场（每行仅一次）
 *   - 消灭 20 个僵尸获胜；失败/胜利后按 R 重开
 *
 * 图片资源（可选）：把 PNG 放进 ./assets/ 即可，缺少时自动用彩色方块占位，
 * 所以没有图片也能直接运行。资源清单与 AI 提示词见《图片资源清单与AI提示词.md》。
 *
 * 编译见文件末尾 / Makefile。
 */

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---------------- 基本尺寸常量 ---------------- */
#define WINDOW_W   900
#define WINDOW_H   600
#define GRID_X     0      /* 草坪左上角 x */
#define GRID_Y     100    /* 草坪左上角 y（顶部 100 像素是工具栏）*/
#define CELL_W     100    /* 每格宽 */
#define CELL_H     100    /* 每格高 */
#define COLS       9
#define ROWS       5
#define TOPBAR_H   100

#define MAX_ZOMBIES 60
#define MAX_PEAS    400
#define MAX_SUNS    40
#define START_SUN   50
#define WIN_KILLS   20

/* 植物类型 */
enum { P_NONE=0, P_SUNFLOWER, P_PEASHOOTER, P_WALLNUT };
/* 僵尸类型 */
enum { Z_BASIC=0, Z_CONE, Z_BUCKET };
/* 游戏状态 */
enum { ST_PLAY=0, ST_WIN, ST_LOSE };

/* ---------------- 数据结构 ---------------- */
typedef struct {
    int active;
    int type;
    int row, col;
    int x, y;        /* 中心像素坐标 */
    int hp;
    float timer;     /* 生产 / 射击计时器（秒）*/
} Plant;

typedef struct {
    int active;
    int type;
    int row;
    int x, y;
    int hp;
    int eating;
} Zombie;

typedef struct {
    int active;
    int row;
    int x, y;
} Pea;

typedef struct {
    int active;
    int x, y;
    int targetY;
    int value;
    float life;      /* 停留剩余时间（秒）*/
    int falling;     /* 是否还在下落 */
} Sun;

typedef struct {
    int state;       /* 0=待命 1=已触发(右移) 2=已用完 */
    int x, y;
} Mower;

/* ---------------- 全局状态 ---------------- */
static SDL_Texture *texBg = NULL;
static SDL_Texture *texPea = NULL;
static SDL_Texture *texSun = NULL;
static SDL_Texture *texMower = NULL;
static SDL_Texture *texPlant[4] = {NULL, NULL, NULL, NULL};
static SDL_Texture *texZombie[3] = {NULL, NULL, NULL};

static Plant  grid[ROWS][COLS];
static Zombie zombies[MAX_ZOMBIES];
static Pea    peas[MAX_PEAS];
static Sun    suns[MAX_SUNS];
static Mower  mowers[ROWS];

static int sunCount   = START_SUN;
static int kills      = 0;
static int gameState  = ST_PLAY;
static int selectedSeed = -1;          /* 当前选中的种子下标，-1 表示没选 */
static int seedCooldown[3] = {0,0,0};   /* 每种子剩余冷却(毫秒) */
static int seedTypes[3] = {P_SUNFLOWER, P_PEASHOOTER, P_WALLNUT};
static float spawnTimer = 3.0f;        /* 下一只僵尸倒计时 */
static float skySunTimer = 0.0f;       /* 天空掉阳光计时 */
static float elapsed = 0.0f;           /* 已进行时间 */
static TTF_Font *font = NULL;
static int mouseX = 0, mouseY = 0;

/* 植物属性表 */
typedef struct { const char* name; int cost; int hp; int cooldown; } PInfo;
static PInfo pinfo[4] = {
    {"",               0,   0,   0},
    {"Sunflower",      50,  100, 5000},
    {"Peashooter",     100, 100, 5000},
    {"Wall-nut",       50,  400, 15000},
};

/* 僵尸属性表（hp / 速度 像素每秒）*/
typedef struct { int hp; int speed; } ZInfo;
static ZInfo zinfo[3] = {
    {100, 18},   /* 普通 */
    {200, 16},   /* 路障 */
    {350, 14},   /* 铁桶 */
};

/* ---------------- 工具函数 ---------------- */

/* 加载字体（找不到就用系统常见路径，再不行就关闭文字）*/
static void loadFont(void) {
    const char* paths[] = {
        "C:/Windows/Fonts/arial.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "arial.ttf"
    };
    for (int i = 0; i < 4; i++) {
        font = TTF_OpenFont(paths[i], 24);
        if (font) break;
    }
    if (!font) printf("提示：未找到字体，游戏中文字将不显示（不影响玩法）\n");
}

/* 绘制文字 */
static void drawText(SDL_Renderer* r, TTF_Font* f, const char* text, int x, int y, SDL_Color c) {
    if (!f || !text) return;
    SDL_Surface* s = TTF_RenderText_Solid(f, text, c);
    if (!s) return;
    SDL_Texture* t = SDL_CreateTextureFromSurface(r, s);
    if (t) {
        SDL_Rect dst = {x, y, s->w, s->h};
        SDL_RenderCopy(r, t, NULL, &dst);
        SDL_DestroyTexture(t);
    }
    SDL_FreeSurface(s);
}

/* 画精灵：有贴图用贴图，没有则用彩色方块+标签占位 */
static void drawSprite(SDL_Renderer* r, SDL_Texture* tex, int cx, int cy,
                       int w, int h, Uint8 R, Uint8 G, Uint8 B,
                       const char* label) {
    if (tex) {
        SDL_Rect dst = { cx - w/2, cy - h/2, w, h };
        SDL_RenderCopy(r, tex, NULL, &dst);
    } else {
        SDL_Rect dst = { cx - w/2, cy - h/2, w, h };
        SDL_SetRenderDrawColor(r, R, G, B, 255);
        SDL_RenderFillRect(r, &dst);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
        SDL_RenderDrawRect(r, &dst);
        if (label && font) {
            SDL_Color c = {255,255,255,255};
            drawText(r, font, label, cx - (int)strlen(label)*6, cy - 8, c);
        }
    }
}

/* 加载所有图片资源（缺失不报错，仅提示）*/
static void loadAssets(SDL_Renderer* r) {
    texBg            = IMG_LoadTexture(r, "assets/background.png");
    texPlant[P_SUNFLOWER]  = IMG_LoadTexture(r, "assets/sunflower.png");
    texPlant[P_PEASHOOTER] = IMG_LoadTexture(r, "assets/peashooter.png");
    texPlant[P_WALLNUT]    = IMG_LoadTexture(r, "assets/wallnut.png");
    texZombie[Z_BASIC]  = IMG_LoadTexture(r, "assets/zombie.png");
    texZombie[Z_CONE]   = IMG_LoadTexture(r, "assets/conehead.png");
    texZombie[Z_BUCKET] = IMG_LoadTexture(r, "assets/buckethead.png");
    texPea   = IMG_LoadTexture(r, "assets/pea.png");
    texSun   = IMG_LoadTexture(r, "assets/sun.png");
    texMower = IMG_LoadTexture(r, "assets/lawnmower.png");

    if (!texBg || !texPlant[P_SUNFLOWER] || !texPlant[P_PEASHOOTER] ||
        !texPlant[P_WALLNUT] || !texZombie[Z_BASIC] || !texZombie[Z_CONE] ||
        !texZombie[Z_BUCKET] || !texPea || !texSun || !texMower) {
        printf("提示：部分/全部图片缺失，将使用彩色方块占位。\n");
        printf("      把对应 PNG 放进 ./assets/ 后重启即可替换。\n");
    }
}

/* ---------------- 生成实体 ---------------- */
static void spawnZombie(void) {
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        if (!zombies[i].active) {
            int row = rand() % ROWS;
            int type = Z_BASIC;
            if (elapsed > 10 && rand() % 100 < 20) type = Z_CONE;
            if (elapsed > 20 && rand() % 100 < 30) type = Z_CONE;
            if (elapsed > 40 && rand() % 100 < 25) type = Z_BUCKET;
            zombies[i].active = 1;
            zombies[i].type   = type;
            zombies[i].row    = row;
            zombies[i].x      = WINDOW_W + 30;
            zombies[i].y      = GRID_Y + row * CELL_H + CELL_H / 2;
            zombies[i].hp     = zinfo[type].hp;
            zombies[i].eating = 0;
            return;
        }
    }
}

static void spawnSkySun(void) {
    for (int i = 0; i < MAX_SUNS; i++) {
        if (!suns[i].active) {
            int col = rand() % COLS;
            suns[i].active   = 1;
            suns[i].x        = GRID_X + col * CELL_W + CELL_W / 2;
            suns[i].y        = GRID_Y + 10;
            suns[i].targetY  = GRID_Y + 40 + rand() % (ROWS * CELL_H - 80);
            suns[i].value    = 25;
            suns[i].life     = 12.0f;
            suns[i].falling  = 1;
            return;
        }
    }
}

static void spawnPlantSun(int cx, int cy) {
    for (int i = 0; i < MAX_SUNS; i++) {
        if (!suns[i].active) {
            suns[i].active  = 1;
            suns[i].x       = cx + (rand() % 40 - 20);
            suns[i].y       = cy;
            suns[i].targetY = cy + (rand() % 40 - 10);
            suns[i].value   = 25;
            suns[i].life    = 10.0f;
            suns[i].falling = 1;
            return;
        }
    }
}

/* ---------------- 更新逻辑 ---------------- */
static void update(float dt) {
    if (gameState != ST_PLAY) return;
    elapsed += dt;

    for (int i = 0; i < 3; i++)
        if (seedCooldown[i] > 0) seedCooldown[i] -= (int)(dt * 1000);

    /* 天空掉阳光 */
    skySunTimer += dt;
    if (skySunTimer > 10) { skySunTimer = 0; spawnSkySun(); }

    /* 刷僵尸，随时间加快 */
    spawnTimer -= dt;
    if (spawnTimer <= 0) {
        float interval = 8.0f;
        if (elapsed > 30)  interval = 6.0f;
        if (elapsed > 60)  interval = 4.0f;
        if (elapsed > 90)  interval = 3.0f;
        if (elapsed > 120) interval = 2.0f;
        spawnTimer = interval;
        spawnZombie();
        if (elapsed > 50 && rand() % 100 < 30) spawnZombie();
    }

    /* 植物行为 */
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) {
            Plant* p = &grid[r][c];
            if (!p->active) continue;
            p->timer -= dt;
            if (p->type == P_SUNFLOWER && p->timer <= 0) {
                p->timer = 8.0f;
                spawnPlantSun(p->x, p->y);
            }
            if (p->type == P_PEASHOOTER && p->timer <= 0) {
                int shoot = 0;
                for (int z = 0; z < MAX_ZOMBIES; z++)
                    if (zombies[z].active && zombies[z].row == r && zombies[z].x > p->x) {
                        shoot = 1; break;
                    }
                if (shoot) {
                    p->timer = 1.4f;
                    for (int q = 0; q < MAX_PEAS; q++)
                        if (!peas[q].active) {
                            peas[q].active = 1; peas[q].row = r;
                            peas[q].x = p->x + 30; peas[q].y = p->y - 10;
                            break;
                        }
                } else {
                    p->timer = 0.2f; /* 没僵尸就稍后重试 */
                }
            }
        }

    /* 豌豆飞行 + 命中 */
    for (int q = 0; q < MAX_PEAS; q++) {
        if (!peas[q].active) continue;
        peas[q].x += 320 * dt;
        if (peas[q].x > WINDOW_W + 20) { peas[q].active = 0; continue; }
        for (int z = 0; z < MAX_ZOMBIES; z++) {
            if (zombies[z].active && zombies[z].row == peas[q].row &&
                peas[q].x >= zombies[z].x - 30 && peas[q].x <= zombies[z].x + 30) {
                zombies[z].hp -= 25;
                peas[q].active = 0;
                if (zombies[z].hp <= 0) {
                    zombies[z].active = 0; kills++;
                    if (kills >= WIN_KILLS) gameState = ST_WIN;
                }
                break;
            }
        }
    }

    /* 僵尸移动 / 啃食 */
    for (int z = 0; z < MAX_ZOMBIES; z++) {
        if (!zombies[z].active) continue;
        Zombie* zb = &zombies[z];
        int eatPlant = 0;
        for (int c = 0; c < COLS; c++) {
            Plant* p = &grid[zb->row][c];
            if (p->active) {
                int pcx = GRID_X + c * CELL_W + CELL_W / 2;
                float dx = zb->x - pcx;
                if (dx > -35 && dx < 35) {
                    eatPlant = 1;
                    p->hp -= 40 * dt;
                    if (p->hp <= 0) p->active = 0;
                    break;
                }
            }
        }
        if (eatPlant) zb->eating = 1;
        else { zb->eating = 0; zb->x -= zinfo[zb->type].speed * dt; }

        Mower* m = &mowers[zb->row];
        if (zb->x <= 50 && m->state == 0) m->state = 1; /* 触发割草机 */
        if (zb->x <= 5 && m->state == 2) gameState = ST_LOSE;
    }

    /* 割草机清场 */
    for (int r = 0; r < ROWS; r++) {
        Mower* m = &mowers[r];
        if (m->state == 1) {
            m->x += 520 * dt;
            for (int z = 0; z < MAX_ZOMBIES; z++)
                if (zombies[z].active && zombies[z].row == r &&
                    abs(zombies[z].x - m->x) < 60) {
                    zombies[z].active = 0; kills++;
                    if (kills >= WIN_KILLS) gameState = ST_WIN;
                }
            if (m->x > WINDOW_W + 60) m->state = 2;
        }
    }

    /* 阳光下落 / 消失 */
    for (int i = 0; i < MAX_SUNS; i++) {
        if (!suns[i].active) continue;
        if (suns[i].falling) {
            suns[i].y += 60 * dt;
            if (suns[i].y >= suns[i].targetY) { suns[i].y = suns[i].targetY; suns[i].falling = 0; }
        } else {
            suns[i].life -= dt;
            if (suns[i].life <= 0) suns[i].active = 0;
        }
    }
}

/* ---------------- 渲染 ---------------- */
static void render(SDL_Renderer* r) {
    SDL_SetRenderDrawColor(r, 30, 120, 30, 255);
    SDL_RenderClear(r);

    /* 草坪背景 */
    if (texBg) {
        SDL_Rect lawn = {GRID_X, GRID_Y, COLS * CELL_W, ROWS * CELL_H};
        SDL_RenderCopy(r, texBg, &lawn, &lawn);
    } else {
        for (int rr = 0; rr < ROWS; rr++)
            for (int c = 0; c < COLS; c++) {
                SDL_Rect cell = {GRID_X + c * CELL_W, GRID_Y + rr * CELL_H, CELL_W, CELL_H};
                if ((rr + c) % 2 == 0) SDL_SetRenderDrawColor(r, 80, 170, 80, 255);
                else                   SDL_SetRenderDrawColor(r, 70, 150, 70, 255);
                SDL_RenderFillRect(r, &cell);
            }
    }
    /* 网格线 */
    SDL_SetRenderDrawColor(r, 0, 0, 0, 60);
    for (int c = 0; c <= COLS; c++)
        SDL_RenderDrawLine(r, GRID_X + c * CELL_W, GRID_Y, GRID_X + c * CELL_W, GRID_Y + ROWS * CELL_H);
    for (int rr = 0; rr <= ROWS; rr++)
        SDL_RenderDrawLine(r, GRID_X, GRID_Y + rr * CELL_H, GRID_X + COLS * CELL_W, GRID_Y + rr * CELL_H);

    /* 割草机（待命/工作中）*/
    for (int rr = 0; rr < ROWS; rr++) {
        Mower* m = &mowers[rr];
        if (m->state != 2)
            drawSprite(r, texMower, m->x, m->y, 60, 60, 180, 40, 40, NULL);
    }

    /* 植物 */
    for (int rr = 0; rr < ROWS; rr++)
        for (int c = 0; c < COLS; c++) {
            Plant* p = &grid[rr][c];
            if (!p->active) continue;
            if (p->type == P_SUNFLOWER)
                drawSprite(r, texPlant[p->type], p->x, p->y, 80, 90, 240, 200, 40, "SF");
            else if (p->type == P_PEASHOOTER)
                drawSprite(r, texPlant[p->type], p->x, p->y, 80, 90, 60, 200, 60, "PS");
            else
                drawSprite(r, texPlant[p->type], p->x, p->y, 80, 90, 150, 100, 50, "WN");
        }

    /* 豌豆 */
    for (int q = 0; q < MAX_PEAS; q++)
        if (peas[q].active)
            drawSprite(r, texPea, peas[q].x, peas[q].y, 20, 20, 60, 200, 60, NULL);

    /* 僵尸 */
    for (int z = 0; z < MAX_ZOMBIES; z++)
        if (zombies[z].active)
            drawSprite(r, texZombie[zombies[z].type], zombies[z].x, zombies[z].y, 70, 100, 120, 140, 120, "Z");

    /* 阳光 */
    for (int i = 0; i < MAX_SUNS; i++)
        if (suns[i].active)
            drawSprite(r, texSun, suns[i].x, suns[i].y, 45, 45, 255, 220, 40, NULL);

    /* 顶部工具栏 */
    SDL_SetRenderDrawColor(r, 120, 80, 40, 255);
    SDL_RenderFillRect(r, &(SDL_Rect){0, 0, WINDOW_W, TOPBAR_H});

    /* 阳光计数器 */
    drawSprite(r, texSun, 40, 50, 40, 40, 255, 220, 40, NULL);
    char buf[32]; sprintf(buf, "%d", sunCount);
    if (font) drawText(r, font, buf, 65, 38, (SDL_Color){255,255,255,255});

    /* 种子卡片 */
    for (int i = 0; i < 3; i++) {
        int type = seedTypes[i];
        int cx = 130 + i * 90, cy = 50;
        SDL_Rect card = {cx - 35, cy - 45, 70, 90};
        SDL_SetRenderDrawColor(r, 230, 210, 170, 255);
        SDL_RenderFillRect(r, &card);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
        SDL_RenderDrawRect(r, &card);
        drawSprite(r, texPlant[type], cx, cy - 10, 50, 55, 100, 180, 100, NULL);
        char cb[16]; sprintf(cb, "%d", pinfo[type].cost);
        if (font) drawText(r, font, cb, cx - 10, cy + 25, (SDL_Color){255,255,255,255});
        /* 冷却遮罩 */
        if (seedCooldown[i] > 0) {
            SDL_SetRenderDrawColor(r, 0, 0, 0, 150);
            int h = (int)(90 * (seedCooldown[i] / (float)pinfo[type].cooldown));
            SDL_RenderFillRect(r, &(SDL_Rect){cx - 35, cy - 45 + (90 - h), 70, h});
        }
        /* 选中高亮 */
        if (selectedSeed == i) {
            SDL_SetRenderDrawColor(r, 255, 255, 0, 255);
            SDL_RenderDrawRect(r, &card);
        }
    }

    /* 种植预览（半透明）*/
    if (selectedSeed >= 0 && mouseY > TOPBAR_H) {
        int c = (mouseX - GRID_X) / CELL_W;
        int rr = (mouseY - GRID_Y) / CELL_H;
        if (c >= 0 && c < COLS && rr >= 0 && rr < ROWS && !grid[rr][c].active) {
            int cx = GRID_X + c * CELL_W + CELL_W / 2;
            int cy = GRID_Y + rr * CELL_H + CELL_H / 2;
            SDL_Texture* t = texPlant[seedTypes[selectedSeed]];
            if (t) {
                SDL_SetTextureAlphaMod(t, 120);
                drawSprite(r, t, cx, cy, 80, 90, 0, 0, 0, NULL);
                SDL_SetTextureAlphaMod(t, 255);
            }
        }
    }

    /* 胜负覆盖层 */
    if (gameState == ST_WIN || gameState == ST_LOSE) {
        SDL_SetRenderDrawColor(r, 0, 0, 0, 180);
        SDL_RenderFillRect(r, &(SDL_Rect){0, 0, WINDOW_W, WINDOW_H});
        const char* msg = gameState == ST_WIN
            ? "YOU WIN!  按 R 重新开始"
            : "GAME OVER  按 R 重新开始";
        if (font) drawText(r, font, msg, WINDOW_W / 2 - 170, WINDOW_H / 2 - 20,
                           (SDL_Color){255,255,255,255});
    }

    SDL_RenderPresent(r);
}

/* ---------------- 重置游戏 ---------------- */
static void resetGame(void) {
    memset(grid,   0, sizeof(grid));
    memset(zombies,0, sizeof(zombies));
    memset(peas,   0, sizeof(peas));
    memset(suns,   0, sizeof(suns));
    for (int r = 0; r < ROWS; r++) {
        mowers[r].state = 0;
        mowers[r].x = 10;
        mowers[r].y = GRID_Y + r * CELL_H + CELL_H / 2;
    }
    sunCount = START_SUN;
    kills = 0;
    gameState = ST_PLAY;
    selectedSeed = -1;
    seedCooldown[0] = seedCooldown[1] = seedCooldown[2] = 0;
    spawnTimer = 3.0f;
    skySunTimer = 0.0f;
    elapsed = 0.0f;
}

/* ---------------- 主函数 ---------------- */
int main(int argc, char** argv) {
    (void)argc; (void)argv;
    srand((unsigned)time(NULL));

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL 初始化失败：%s\n", SDL_GetError());
        return 1;
    }
    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
        printf("SDL_image 初始化失败：%s\n", IMG_GetError());
        return 1;
    }
    if (TTF_Init() < 0) {
        printf("SDL_ttf 初始化失败：%s\n", TTF_GetError());
    }

    SDL_Window* win = SDL_CreateWindow("植物大战僵尸 (C)",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WINDOW_W, WINDOW_H, 0);
    if (!win) { printf("创建窗口失败：%s\n", SDL_GetError()); return 1; }
    SDL_Renderer* r = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    if (!r) { printf("创建渲染器失败：%s\n", SDL_GetError()); return 1; }

    loadFont();
    loadAssets(r);
    resetGame();

    int running = 1;
    Uint32 last = SDL_GetTicks();
    while (running) {
        Uint32 now = SDL_GetTicks();
        float dt = (now - last) / 1000.0f;
        last = now;
        if (dt > 0.05f) dt = 0.05f;

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                running = 0;
            } else if (e.type == SDL_MOUSEMOTION) {
                mouseX = e.motion.x; mouseY = e.motion.y;
            } else if (e.type == SDL_MOUSEBUTTONDOWN) {
                int mx = e.button.x, my = e.button.y;
                if (e.button.button == SDL_BUTTON_LEFT) {
                    if (my < TOPBAR_H) {
                        /* 点击顶部工具栏选种子 */
                        for (int i = 0; i < 3; i++) {
                            int cx = 130 + i * 90, cy = 50;
                            SDL_Rect card = {cx - 35, cy - 45, 70, 90};
                            if (mx >= card.x && mx <= card.x + card.w &&
                                my >= card.y && my <= card.y + card.h) {
                                int type = seedTypes[i];
                                if (sunCount >= pinfo[type].cost && seedCooldown[i] <= 0)
                                    selectedSeed = (selectedSeed == i) ? -1 : i;
                            }
                        }
                    } else {
                        /* 先尝试收集阳光 */
                        int got = 0;
                        for (int i = 0; i < MAX_SUNS; i++)
                            if (suns[i].active) {
                                int dx = mx - suns[i].x, dy = my - suns[i].y;
                                if (dx * dx + dy * dy < 30 * 30) {
                                    sunCount += suns[i].value;
                                    suns[i].active = 0; got = 1; break;
                                }
                            }
                        if (got) continue;
                        /* 种植物 */
                        if (selectedSeed >= 0) {
                            int c = (mx - GRID_X) / CELL_W;
                            int rr = (my - GRID_Y) / CELL_H;
                            if (c >= 0 && c < COLS && rr >= 0 && rr < ROWS && !grid[rr][c].active) {
                                int type = seedTypes[selectedSeed];
                                if (sunCount >= pinfo[type].cost && seedCooldown[selectedSeed] <= 0) {
                                    Plant* p = &grid[rr][c];
                                    p->active = 1; p->type = type; p->row = rr; p->col = c;
                                    p->x = GRID_X + c * CELL_W + CELL_W / 2;
                                    p->y = GRID_Y + rr * CELL_H + CELL_H / 2;
                                    p->hp = pinfo[type].hp;
                                    p->timer = (type == P_SUNFLOWER) ? 5.0f : 0.0f;
                                    sunCount -= pinfo[type].cost;
                                    seedCooldown[selectedSeed] = pinfo[type].cooldown;
                                    selectedSeed = -1;
                                }
                            }
                        }
                    }
                } else if (e.button.button == SDL_BUTTON_RIGHT) {
                    /* 右键铲除植物 */
                    if (my >= TOPBAR_H) {
                        int c = (mx - GRID_X) / CELL_W;
                        int rr = (my - GRID_Y) / CELL_H;
                        if (c >= 0 && c < COLS && rr >= 0 && rr < ROWS)
                            grid[rr][c].active = 0;
                        selectedSeed = -1;
                    }
                }
            } else if (e.type == SDL_KEYDOWN) {
                if (e.key.keysym.sym == 'r' || e.key.keysym.sym == 'R')
                    resetGame();
            }
        }

        update(dt);
        render(r);
        SDL_Delay(16);
    }

    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(win);
    IMG_Quit();
    TTF_Quit();
    SDL_Quit();
    return 0;
}

/*
 * 编译方式：
 *  Linux / macOS（先装 SDL2, SDL2_image, SDL2_ttf）：
 *      gcc main.c -o pvz $(sdl2-config --cflags --libs) -lSDL2_image -lSDL2_ttf
 *  Windows (MSYS2 / MinGW)：
 *      pacman -S mingw-w64-x86_64-SDL2 mingw-w64-x86_64-SDL2_image mingw-w64-x86_64-SDL2_ttf
 *      gcc main.c -o pvz.exe -lSDL2 -lSDL2_image -lSDL2_ttf
 *  运行：把 assets/ 文件夹放在可执行文件同目录，双击 pvz 即可。
 *  没有图片也能玩（彩色方块占位）。
 */
