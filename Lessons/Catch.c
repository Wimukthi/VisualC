#include "Main.ui.h"
#include "vc.h"

#define LEFT 0x25
#define RIGHT 0x27

static void new_apple(Main *form)
{
    form->state.appleX = RandomInt(20, 620);
    form->state.appleY = 0;
}

void form_load(Main *form)
{
    form->state.basket = 280;
    form->state.speed = 3;
    new_apple(form);
}

void game_tick(Main *form)
{
    MainState *game = &form->state;

    if (ui_key_down(LEFT)) game->basket -= 6;

    game->appleY += game->speed;
    if (game->appleY > 410 && game->appleX > game->basket && game->appleX < game->basket + 80) {
        new_apple(form);
    }
    if (game->appleY > 440) new_apple(form);

    ui_draw_clear(form->picture1, 0xBFE8FF);
    ui_draw_circle(form->picture1, game->appleX, game->appleY, 12, 0xE03030);
    ui_draw_box(form->picture1, game->basket, 416, 80, 16, 0x8A5A2B);
    ui_draw_text(form->picture1, 12, 8, Text(L"Points: %d", game->points), 24, 0x204060);
}
