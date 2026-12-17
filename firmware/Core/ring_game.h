#ifndef RING_GAME_H
#define RING_GAME_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Hold squeeze for up to this long to fully charge an attack. */
#define RING_GAME_MAX_CHARGE_MS 1000U
/* Shorter squeeze produces a miss instead of an attack. */
#define RING_GAME_MIN_CHARGE_MS 300U
/* Hold pull for at least this long, then release, to score a guard. */
#define RING_GAME_MIN_PULL_MS 300U
#define RING_GAME_GUARD_POINTS 2U

/* IMU strike: base 5 points + up to 5 bonus points depending on |tilt|. */
#define RING_GAME_STRIKE_BASE_POINTS 5U
#define RING_GAME_STRIKE_MAX_BONUS 5U
#define RING_GAME_TILT_FULL_SCALE 1000

/* Round lasts 30 seconds; reaching the target score wins the round. */
#define RING_GAME_ROUND_MS 30000U
#define RING_GAME_TARGET_SCORE 30U

typedef struct {
    bool attack;
    bool miss;
    bool guard;
    bool strike_attack; /* true when this attack came from an IMU strike */
    bool round_end;
    bool round_won;
} RingGameResult;

typedef struct {
    uint32_t last_update_ms;
    uint32_t round_elapsed_ms;

    bool charging;
    uint32_t charge_ms; /* 0 .. RING_GAME_MAX_CHARGE_MS */

    bool pulling;
    uint32_t pull_ms; /* 0 .. RING_GAME_MIN_PULL_MS (capped) */

    uint32_t last_points;
    uint32_t score; /* current round score */
    uint32_t best_score;
    uint32_t level;
    uint32_t round;
    uint32_t attacks;
    uint32_t misses;
    uint32_t guards;
    uint32_t strikes; /* IMU strike attacks */
} RingGame;

void ring_game_init(RingGame* game, uint32_t now_ms);

/**
 * @brief "Charge, attack, guard" mini-game with rounds and targets.
 *
 * SQUEEZE: hold to charge; release after >= 300 ms -> ATTACK worth
 * charge_ms / 100 points (3..10), shorter -> MISS.
 * PULL: hold >= 300 ms then release -> GUARD +2 points.
 * STRIKE: a one-shot event from ring_motion -> ATTACK worth 5 points plus
 * up to 5 bonus points scaled by |tilt| (tilt is clamped to -1000..+1000).
 * Round lasts 30 s; if score >= 30 the round is won and level increases.
 * Call every sample for accurate charge/pull/timer timing.
 */
RingGameResult ring_game_update(RingGame* game, bool squeezing, bool pulling, bool strike,
                                int32_t tilt, uint32_t now_ms);

/* Points for a strike at the given tilt: 5 (upright) .. 10 (|tilt| >= 1000). */
uint32_t ring_game_strike_points(int32_t tilt);

uint32_t ring_game_charge_percent(const RingGame* game);
uint32_t ring_game_time_left_ms(const RingGame* game);

#ifdef __cplusplus
}
#endif

#endif /* RING_GAME_H */
