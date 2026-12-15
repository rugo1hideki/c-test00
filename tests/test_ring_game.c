#include "ring_game.h"

#include <assert.h>
#include <stdio.h>

static void test_charge_and_attack(void) {
    RingGame game;
    ring_game_init(&game, 0U);

    assert(ring_game_update(&game, false, 0U) == RING_GAME_EVENT_NONE);
    assert(ring_game_charge_percent(&game) == 0U);

    /* Start squeezing at t=100: charge begins at 0. */
    assert(ring_game_update(&game, true, 100U) == RING_GAME_EVENT_NONE);
    assert(game.charging);
    assert(game.charge_ms == 0U);

    /* 250 ms of squeezing */
    assert(ring_game_update(&game, true, 350U) == RING_GAME_EVENT_NONE);
    assert(game.charge_ms == 250U);
    assert(ring_game_charge_percent(&game) == 25U);

    /* 500 ms of squeezing */
    assert(ring_game_update(&game, true, 600U) == RING_GAME_EVENT_NONE);
    assert(game.charge_ms == 500U);
    assert(ring_game_charge_percent(&game) == 50U);

    /* Charge caps at 1000 ms */
    assert(ring_game_update(&game, true, 1200U) == RING_GAME_EVENT_NONE);
    assert(game.charge_ms == RING_GAME_MAX_CHARGE_MS);
    assert(ring_game_charge_percent(&game) == 100U);

    /* Release: full charge -> ATTACK for 10 points */
    assert(ring_game_update(&game, false, 1220U) == RING_GAME_EVENT_ATTACK);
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

    assert(ring_game_update(&game, true, 2000U) == RING_GAME_EVENT_NONE);
    assert(ring_game_update(&game, true, 2100U) == RING_GAME_EVENT_NONE);
    assert(game.charge_ms == 100U);

    assert(ring_game_update(&game, false, 2120U) == RING_GAME_EVENT_MISS);
    assert(game.last_points == 0U);
    assert(game.score == 0U);
    assert(game.attacks == 0U);
    assert(game.misses == 1U);
    assert(game.charge_ms == 0U);
}

static void test_minimum_charge_boundary(void) {
    RingGame game;
    ring_game_init(&game, 0U);

    assert(ring_game_update(&game, true, 3000U) == RING_GAME_EVENT_NONE);
    assert(ring_game_update(&game, true, 3300U) == RING_GAME_EVENT_NONE);
    assert(game.charge_ms == RING_GAME_MIN_CHARGE_MS);

    assert(ring_game_update(&game, false, 3320U) == RING_GAME_EVENT_ATTACK);
    assert(game.last_points == 3U);
    assert(game.score == 3U);
    assert(game.attacks == 1U);
    assert(game.misses == 0U);
}

static void test_pull_is_not_squeeze(void) {
    RingGame game;
    ring_game_init(&game, 0U);

    assert(ring_game_update(&game, false, 100U) == RING_GAME_EVENT_NONE);
    assert(!game.charging);
    assert(game.attacks == 0U);
    assert(game.misses == 0U);
}

int main(void) {
    test_charge_and_attack();
    test_short_squeeze_is_miss();
    test_minimum_charge_boundary();
    test_pull_is_not_squeeze();
    printf("RingConController ring_game tests PASSED!\n");
    return 0;
}
