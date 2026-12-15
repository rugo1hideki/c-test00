#ifndef RING_GAME_H
#define RING_GAME_H

#include <stdbool.h>
#include <stdint.h>

/* Hold squeeze for up to this long to fully charge an attack. */
#define RING_GAME_MAX_CHARGE_MS 1000U
/* Shorter squeeze produces a miss instead of an attack. */
#define RING_GAME_MIN_CHARGE_MS 300U

typedef enum {
    RING_GAME_EVENT_NONE = 0,
    RING_GAME_EVENT_ATTACK,
    RING_GAME_EVENT_MISS
} RingGameEvent;

typedef struct {
    bool charging;
    uint32_t last_update_ms;
    uint32_t charge_ms;      /* 0 .. RING_GAME_MAX_CHARGE_MS */
    uint32_t last_points;
    uint32_t score;
    uint32_t attacks;
    uint32_t misses;
} RingGame;

void ring_game_init(RingGame *game, uint32_t now_ms);

/**
 * @brief Simple "charge and release" mini-game.
 *
 * While squeezing, charge grows with elapsed time up to MAX_CHARGE_MS.
 * On release: charge >= MIN_CHARGE_MS gives an ATTACK worth charge_ms / 100
 * points (3..10); shorter release is a MISS. Call every sample for accurate
 * charge timing.
 */
RingGameEvent ring_game_update(RingGame *game, bool squeezing, uint32_t now_ms);

uint32_t ring_game_charge_percent(const RingGame *game);

#endif /* RING_GAME_H */
