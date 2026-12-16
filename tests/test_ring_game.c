#include "ring_game.h"

#include <assert.h>
#include <stdio.h>

static RingGameResult step(RingGame *game, bool squeezing, bool pulling, uint32_t now_ms) {
    return ring_game_update(game, squeezing, pulling, now_ms);
}

static void test_charge_and_attack(void) {
    RingGame game;
    ring_game_init(&game, 0U);
    assert(game.level == 1U);
    assert(game.round == 1U);
    assert(ring_game_time_left_ms(&game) == RING_GAME_ROUND_MS);
    assert(ring_game_charge_percent(&game) == 0U);

    RingGameResult r = step(&game, false, false, 0U);
    assert(!r.attack && !r.miss && !r.guard && !r.round_end);

    /* Start squeezing at t=100: charge begins at 0. */
    r = step(&game, true, false, 100U);
    assert(!r.attack && game.charging && game.charge_ms == 0U);

    /* 250 ms of squeezing */
    step(&game, true, false, 350U);
    assert(game.charge_ms == 250U);
    assert(ring_game_charge_percent(&game) == 25U);

    /* 500 ms of squeezing */
    step(&game, true, false, 600U);
    assert(game.charge_ms == 500U);
    assert(ring_game_charge_percent(&game) == 50U);

    /* Charge caps at 1000 ms */
    step(&game, true, false, 1200U);
    assert(game.charge_ms == RING_GAME_MAX_CHARGE_MS);
    assert(ring_game_charge_percent(&game) == 100U);

    /* Release: full charge -> ATTACK for 10 points */
    r = step(&game, false, false, 1220U);
    assert(r.attack && !r.miss && !r.guard && !r.round_end);
    assert(game.last_points == 10U);
    assert(game.score == 10U);
    assert(game.attacks == 1U);
    assert(game.misses == 0U);
    assert(!game.charging);
    assert(game.charge_ms == 0U);
}

static void test_short_squeeze_is_miss(void) {
    RingGame game;
    ring_game_init(&game, 0U);

    step(&game, true, false, 2000U);
    step(&game, true, false, 2100U);
    assert(game.charge_ms == 100U);

    RingGameResult r = step(&game, false, false, 2120U);
    assert(r.miss && !r.attack && !r.guard);
    assert(game.last_points == 0U);
    assert(game.score == 0U);
    assert(game.attacks == 0U);
    assert(game.misses == 1U);
    assert(game.charge_ms == 0U);
}

static void test_minimum_charge_boundary(void) {
    RingGame game;
    ring_game_init(&game, 0U);

    step(&game, true, false, 3000U);
    step(&game, true, false, 3300U);
    assert(game.charge_ms == RING_GAME_MIN_CHARGE_MS);

    RingGameResult r = step(&game, false, false, 3320U);
    assert(r.attack && !r.miss);
    assert(game.last_points == 3U);
    assert(game.score == 3U);
    assert(game.guards == 0U);
}

static void test_pull_guard(void) {
    RingGame game;
    ring_game_init(&game, 0U);

    /* Short pull (<300 ms): ignored, no points and no miss. */
    step(&game, false, true, 100U);
    step(&game, false, true, 250U);
    RingGameResult r = step(&game, false, false, 270U);
    assert(!r.guard && !r.miss && !r.attack);
    assert(game.guards == 0U);
    assert(game.score == 0U);

    /* Hold pull for >=300 ms then release -> GUARD +2 points. */
    step(&game, false, true, 500U);
    step(&game, false, true, 800U);
    assert(game.pull_ms == RING_GAME_MIN_PULL_MS);
    r = step(&game, false, false, 820U);
    assert(r.guard && !r.miss && !r.attack);
    assert(game.guards == 1U);
    assert(game.last_points == RING_GAME_GUARD_POINTS);
    assert(game.score == RING_GAME_GUARD_POINTS);
    assert(game.pull_ms == 0U);
}

static void test_round_lost_resets_score(void) {
    RingGame game;
    ring_game_init(&game, 0U);

    /* Guard gives 2 points, then let the 30 s round expire. */
    step(&game, false, true, 100U);
    step(&game, false, true, 400U);
    step(&game, false, false, 420U);
    assert(game.score == 2U);

    /* Time left decreases with elapsed time. */
    step(&game, false, false, 1000U);
    assert(ring_game_time_left_ms(&game) == RING_GAME_ROUND_MS - 1000U);

    RingGameResult r = step(&game, false, false, RING_GAME_ROUND_MS);
    assert(r.round_end && !r.round_won);
    assert(game.round == 2U);
    assert(game.level == 1U);
    assert(game.best_score == 2U);
    assert(game.score == 0U);
    assert(ring_game_time_left_ms(&game) == RING_GAME_ROUND_MS);
}

static void test_round_won_increases_level(void) {
    RingGame game;
    ring_game_init(&game, 0U);

    /* Three full-charge attacks: 10 + 10 + 10 = 30 points. */
    for (uint32_t i = 0U; i < 3U; i++) {
        uint32_t t = 1000U + i * 2000U;
        step(&game, true, false, t);
        step(&game, true, false, t + 1000U);
        RingGameResult r = step(&game, false, false, t + 1020U);
        assert(r.attack);
    }
    assert(game.score == RING_GAME_TARGET_SCORE);

    RingGameResult r = step(&game, false, false, RING_GAME_ROUND_MS);
    assert(r.round_end && r.round_won);
    assert(game.level == 2U);
    assert(game.best_score == RING_GAME_TARGET_SCORE);
    assert(game.score == 0U);
    assert(game.round == 2U);
}

int main(void) {
    test_charge_and_attack();
    test_short_squeeze_is_miss();
    test_minimum_charge_boundary();
    test_pull_guard();
    test_round_lost_resets_score();
    test_round_won_increases_level();
    printf("RingConController ring_game tests PASSED!\n");
    return 0;
}
