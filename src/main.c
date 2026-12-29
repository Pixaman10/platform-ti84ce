#include <graphx.h>
#include <keypadc.h>
#include <stdbool.h>
#include <stdint.h>

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240
#define PLAYER_WIDTH 12
#define PLAYER_HEIGHT 18
#define PLAYER_DEPTH 12
#define MOVE_SPEED 2
#define JUMP_VELOCITY 7
#define MAX_FALL_SPEED 10
#define START_X (-120)
#define START_Y 8
#define GOAL_X 200
#define GOAL_Y 24

typedef struct {
    int x;
    int y;
} screen_point_t;

typedef struct {
    int x;
    int y;
    int z;
    int w;
    int h;
    int d;
} box_t;

typedef struct {
    int x;
    int y;
    int vx;
    int vy;
    bool grounded;
    bool won;
} player_t;

enum {
    SKY = 0,
    WHITE = 1,
    PLATFORM_TOP = 3,
    PLATFORM_FRONT = 4,
    PLAYER_FRONT = 5,
    PLAYER_TOP = 6,
    PLAYER_SIDE = 7,
    PLATFORM_SIDE = 10
};

static const uint16_t palette[] = {
    gfx_RGBTo1555(20, 28, 48),
    gfx_RGBTo1555(255, 255, 255),
    gfx_RGBTo1555(120, 130, 140),
    gfx_RGBTo1555(60, 180, 80),
    gfx_RGBTo1555(140, 90, 50),
    gfx_RGBTo1555(220, 130, 40),
    gfx_RGBTo1555(255, 220, 60),
    gfx_RGBTo1555(220, 60, 60),
    gfx_RGBTo1555(30, 100, 50),
    gfx_RGBTo1555(100, 170, 230),
    gfx_RGBTo1555(90, 55, 35),
    gfx_RGBTo1555(0, 0, 0)
};

static const box_t platforms[] = {
    {-120, 0, 0, 80, 8, 30},
    {-40, 0, 0, 60, 12, 30},
    {40, 0, 0, 60, 16, 30},
    {120, 0, 0, 60, 20, 30},
    {200, 0, 0, 60, 24, 30}
};

#define PLATFORM_COUNT ((int)(sizeof platforms / sizeof platforms[0]))

static const box_t goal = {GOAL_X, GOAL_Y, 0, 12, 16, 12};

static screen_point_t project(int x, int y, int z, int camera)
{
    screen_point_t result;
    result.x = 160 + (x - camera) - z / 2;
    result.y = 215 - y * 2 + z / 4;
    return result;
}

static void fill_poly(const screen_point_t *points, int count, uint8_t color)
{
    int min_y = SCREEN_HEIGHT - 1;
    int max_y = 0;
    int i;
    int y;

    for (i = 0; i < count; ++i) {
        if (points[i].y < min_y) {
            min_y = points[i].y;
        }
        if (points[i].y > max_y) {
            max_y = points[i].y;
        }
    }

    if (min_y < 0) {
        min_y = 0;
    }
    if (max_y >= SCREEN_HEIGHT) {
        max_y = SCREEN_HEIGHT - 1;
    }

    gfx_SetColor(color);

    for (y = min_y; y <= max_y; ++y) {
        int min_x = SCREEN_WIDTH;
        int max_x = -1;

        for (i = 0; i < count; ++i) {
            int next = (i + 1) % count;
            int x0 = points[i].x;
            int y0 = points[i].y;
            int x1 = points[next].x;
            int y1 = points[next].y;

            if (y0 == y1) {
                continue;
            }

            if ((y >= y0 && y <= y1) || (y >= y1 && y <= y0)) {
                int x = x0 + (x1 - x0) * (y - y0) / (y1 - y0);
                if (x < min_x) {
                    min_x = x;
                }
                if (x > max_x) {
                    max_x = x;
                }
            }
        }

        if (min_x < 0) {
            min_x = 0;
        }
        if (max_x >= SCREEN_WIDTH) {
            max_x = SCREEN_WIDTH - 1;
        }
        if (min_x <= max_x) {
            gfx_HorizLine(min_x, y, max_x - min_x + 1);
        }
    }
}

static void draw_box(const box_t *box, int camera, uint8_t top_color, uint8_t front_color, uint8_t side_color)
{
    int x0 = box->x - box->w / 2;
    int x1 = x0 + box->w;
    int z0 = box->z - box->d / 2;
    int z1 = z0 + box->d;
    int y0 = box->y;
    int y1 = y0 + box->h;
    screen_point_t front_bottom_left = project(x0, y0, z1, camera);
    screen_point_t front_bottom_right = project(x1, y0, z1, camera);
    screen_point_t front_top_left = project(x0, y1, z1, camera);
    screen_point_t front_top_right = project(x1, y1, z1, camera);
    screen_point_t back_top_left = project(x0, y1, z0, camera);
    screen_point_t back_top_right = project(x1, y1, z0, camera);
    screen_point_t back_bottom_right = project(x1, y0, z0, camera);
    screen_point_t side[] = {front_top_right, back_top_right, back_bottom_right, front_bottom_right};
    screen_point_t front[] = {front_top_left, front_top_right, front_bottom_right, front_bottom_left};
    screen_point_t top[] = {back_top_left, back_top_right, front_top_right, front_top_left};

    fill_poly(side, 4, side_color);
    fill_poly(front, 4, front_color);
    fill_poly(top, 4, top_color);
}

static void reset_player(player_t *player)
{
    player->x = START_X;
    player->y = START_Y;
    player->vx = 0;
    player->vy = 0;
    player->grounded = true;
    player->won = false;
}

static void update_player(player_t *player)
{
    int old_x = player->x;
    int old_y = player->y;
    int i;

    player->vx = 0;
    if (kb_IsDown(kb_KeyLeft)) {
        player->vx = -MOVE_SPEED;
    }
    if (kb_IsDown(kb_KeyRight)) {
        player->vx = MOVE_SPEED;
    }

    if (player->grounded && (kb_IsDown(kb_Key2nd) || kb_IsDown(kb_KeyUp))) {
        player->vy = JUMP_VELOCITY;
        player->grounded = false;
    }

    player->vy -= 1;
    if (player->vy < -MAX_FALL_SPEED) {
        player->vy = -MAX_FALL_SPEED;
    }

    player->x += player->vx;

    for (i = 0; i < PLATFORM_COUNT; ++i) {
        const box_t *platform = &platforms[i];
        int left = platform->x - platform->w / 2 - PLAYER_WIDTH / 2;
        int right = platform->x - platform->w / 2 + platform->w + PLAYER_WIDTH / 2;
        int top = platform->y + platform->h;

        if (player->y < top && player->y + PLAYER_HEIGHT > platform->y) {
            if (player->vx > 0 && old_x <= left && player->x > left) {
                player->x = left;
                player->vx = 0;
            } else if (player->vx < 0 && old_x >= right && player->x < right) {
                player->x = right;
                player->vx = 0;
            }
        }
    }

    player->y += player->vy;
    player->grounded = false;

    for (i = 0; i < PLATFORM_COUNT; ++i) {
        const box_t *platform = &platforms[i];
        int left = platform->x - platform->w / 2 - PLAYER_WIDTH / 2;
        int right = platform->x - platform->w / 2 + platform->w + PLAYER_WIDTH / 2;
        int top = platform->y + platform->h;

        if (player->vy <= 0 && old_y >= top && player->y <= top && player->x >= left && player->x <= right) {
            player->y = top;
            player->vy = 0;
            player->grounded = true;
        }
    }

    if (player->y < -60) {
        reset_player(player);
    }

    if (!player->won && player->x >= GOAL_X - 10 && player->y >= GOAL_Y) {
        player->won = true;
    }
}

static void draw_world(const player_t *player)
{
    box_t player_box = {player->x, player->y, 0, PLAYER_WIDTH, PLAYER_HEIGHT, PLAYER_DEPTH};
    int camera = player->x;
    int i;

    gfx_FillScreen(SKY);

    for (i = 0; i < PLATFORM_COUNT; ++i) {
        draw_box(&platforms[i], camera, PLATFORM_TOP, PLATFORM_FRONT, PLATFORM_SIDE);
    }

    draw_box(&goal, camera, WHITE, PLAYER_TOP, PLAYER_FRONT);
    draw_box(&player_box, camera, PLAYER_TOP, PLAYER_FRONT, PLAYER_SIDE);

    gfx_SetTextFGColor(WHITE);
    gfx_PrintStringXY("TI-84 PLATFORM DEMO", 4, 4);
    gfx_PrintStringXY("ARROWS: MOVE  2ND: JUMP  CLEAR: EXIT", 4, 226);

    if (player->won) {
        gfx_PrintStringXY("YOU WIN! ENTER: RESTART", 66, 20);
    }
}

int main(void)
{
    player_t player;

    gfx_Begin();
    gfx_SetPalette(palette, sizeof palette, 0);
    gfx_SetDrawBuffer();
    reset_player(&player);

    for (;;) {
        kb_Scan();

        if (kb_IsDown(kb_KeyClear)) {
            break;
        }

        if (player.won) {
            if (kb_IsDown(kb_KeyEnter)) {
                reset_player(&player);
            }
        } else {
            update_player(&player);
        }

        draw_world(&player);
        gfx_SwapDraw();
        gfx_Wait();
    }

    gfx_End();
    return 0;
}
