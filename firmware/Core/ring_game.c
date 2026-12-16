#include "ring_game.h"

void ring_game_init(RingGame *game, uint32_t now_ms) {
    game->last_update_ms = now_ms;
    game->round_elapsed_ms = 0U;

    game->charging = false;
    game->charge_ms = 0U;

    game->pulling = false;
    game->pull_ms = 0U;

    game->last_points = 0U;
    game->score = 0U;
    game->best_score = 0U;
    game->level = 1U;
    game->round = 1U;
    game->attacks = 0U;
    game->misses = 0U;
    game->guards = 0U;
}

RingGameResult ring_game_update(RingGame *game, bool squeezing, bool pulling, uint32_t now_ms) {
    RingGameResult result = {false, false, false, false, false};

    uint32_t elapsed = now_ms - game->last_update_ms;
    game->last_update_ms = now_ms;
    game->round_elapsed_ms += elapsed;

    /* ---- Squeeze: charge then release to attack ---- */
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
            result.attack = true;
        } else {
            game->last_points = 0U;
            game->misses++;
            result.miss = true;
        }
    }

    /* ---- Pull: hold briefly then release to guard ---- */
    if (pulling) {
        if (!game->pulling) {
            game->pulling = true;
            game->pull_ms = 0U;
        } else {
            game->pull_ms += elapsed;
            if (game->pull_ms > RING_GAME_MIN_PULL_MS) {
                game->pull_ms = RING_GAME_MIN_PULL_MS;
            }
        }
    } else if (game->pulling) {
        uint32_t held = game->pull_ms;
        game->pulling = false;
        game->pull_ms = 0U;

        if (held >= RING_GAME_MIN_PULL_MS) {
            game->last_points = RING_GAME_GUARD_POINTS;
            game->score += RING_GAME_GUARD_POINTS;
            game->guards++;
            result.guard = true;
        }
    }

    /* ---- Round timer and target ---- */
    if (game->round_elapsed_ms >= RING_GAME_ROUND_MS) {
        uint32_t round_score = game->score;
        if (round_score > game->best_score) {
            game->best_score = round_score;
        }
        result.round_won = (round_score >= RING_GAME_TARGET_SCORE);
        result.round_end = true;

        if (result.round_won) {
            game->level++;
        }

        game->round++;
        game->round_elapsed_ms = 0U;
        game->score = 0U;
        game->charging = false;
        game->charge_ms = 0U;
        game->pulling = false;
        game->pull_ms = 0U;
    }

    return result;
}

uint32_t ring_game_charge_percent(const RingGame *game) {
    return (game->charge_ms * 100U) / RING_GAME_MAX_CHARGE_MS;
}

uint32_t ring_game_time_left_ms(const RingGame *game) {
    if (game->round_elapsed_ms >= RING_GAME_ROUND_MS) {
        return 0U;
    }
    return RING_GAME_ROUND_MS - game->round_elapsed_ms;
}
