#include "ring_game.h"

void ring_game_init(RingGame *game, uint32_t now_ms) {
    game->charging       = false;
    game->last_update_ms = now_ms;
    game->charge_ms      = 0U;
    game->last_points    = 0U;
    game->score          = 0U;
    game->attacks        = 0U;
    game->misses         = 0U;
}

RingGameEvent ring_game_update(RingGame *game, bool squeezing, uint32_t now_ms) {
    uint32_t elapsed = now_ms - game->last_update_ms;
    game->last_update_ms = now_ms;

    RingGameEvent event = RING_GAME_EVENT_NONE;

    if (squeezing) {
        if (!game->charging) {
            game->charging  = true;
            game->charge_ms = 0U;
        } else {
            game->charge_ms += elapsed;
            if (game->charge_ms > RING_GAME_MAX_CHARGE_MS) {
                game->charge_ms = RING_GAME_MAX_CHARGE_MS;
            }
        }
    } else if (game->charging) {
        uint32_t charge = game->charge_ms;
        game->charging  = false;
        game->charge_ms = 0U;

        if (charge >= RING_GAME_MIN_CHARGE_MS) {
            game->last_points = charge / 100U; /* 3..10 points */
            game->score += game->last_points;
            game->attacks++;
            event = RING_GAME_EVENT_ATTACK;
        } else {
            game->last_points = 0U;
            game->misses++;
            event = RING_GAME_EVENT_MISS;
        }
    }

    return event;
}

uint32_t ring_game_charge_percent(const RingGame *game) {
    return (game->charge_ms * 100U) / RING_GAME_MAX_CHARGE_MS;
}
