#include <gtest/gtest.h>

#include <cstdint>

#include "ring_game.hpp"

namespace {

using ring::Game;
using ring::GameResult;

GameResult step(Game& game, bool squeezing, bool pulling, std::uint32_t now_ms, bool strike = false,
                std::int32_t tilt = 0) {
    return ring::game_update(game, squeezing, pulling, strike, tilt, now_ms);
}

TEST(RingGame, InitStartsRoundOneWithFullTime) {
    Game game{};
    ring::game_init(game, 1234U);

    EXPECT_EQ(game.level, 1U);
    EXPECT_EQ(game.round, 1U);
    EXPECT_EQ(game.last_update_ms, 1234U);
    EXPECT_EQ(ring::game_time_left_ms(game), RING_GAME_ROUND_MS);
    EXPECT_EQ(ring::game_charge_percent(game), 0U);
    EXPECT_EQ(game.score, 0U);
}

TEST(RingGame, ChargeAndAttack) {
    Game game{};
    ring::game_init(game, 0U);

    GameResult r = step(game, false, false, 0U);
    EXPECT_FALSE(r.attack);
    EXPECT_FALSE(r.miss);
    EXPECT_FALSE(r.guard);
    EXPECT_FALSE(r.round_end);

    /* Start squeezing at t=100: charge begins at 0. */
    r = step(game, true, false, 100U);
    EXPECT_FALSE(r.attack);
    EXPECT_TRUE(game.charging);
    EXPECT_EQ(game.charge_ms, 0U);

    /* 250 ms of squeezing. */
    (void)step(game, true, false, 350U);
    EXPECT_EQ(game.charge_ms, 250U);
    EXPECT_EQ(ring::game_charge_percent(game), 25U);

    /* 500 ms of squeezing. */
    (void)step(game, true, false, 600U);
    EXPECT_EQ(game.charge_ms, 500U);
    EXPECT_EQ(ring::game_charge_percent(game), 50U);

    /* Charge caps at 1000 ms. */
    (void)step(game, true, false, 1200U);
    EXPECT_EQ(game.charge_ms, RING_GAME_MAX_CHARGE_MS);
    EXPECT_EQ(ring::game_charge_percent(game), 100U);

    /* Release: full charge -> ATTACK for 10 points. */
    r = step(game, false, false, 1220U);
    EXPECT_TRUE(r.attack);
    EXPECT_FALSE(r.miss);
    EXPECT_FALSE(r.guard);
    EXPECT_FALSE(r.round_end);
    EXPECT_EQ(game.last_points, 10U);
    EXPECT_EQ(game.score, 10U);
    EXPECT_EQ(game.attacks, 1U);
    EXPECT_EQ(game.misses, 0U);
    EXPECT_FALSE(game.charging);
    EXPECT_EQ(game.charge_ms, 0U);
}

TEST(RingGame, ShortSqueezeIsMiss) {
    Game game{};
    ring::game_init(game, 0U);

    (void)step(game, true, false, 2000U);
    (void)step(game, true, false, 2100U);
    EXPECT_EQ(game.charge_ms, 100U);

    const GameResult r = step(game, false, false, 2120U);
    EXPECT_TRUE(r.miss);
    EXPECT_FALSE(r.attack);
    EXPECT_FALSE(r.guard);
    EXPECT_EQ(game.last_points, 0U);
    EXPECT_EQ(game.score, 0U);
    EXPECT_EQ(game.attacks, 0U);
    EXPECT_EQ(game.misses, 1U);
    EXPECT_EQ(game.charge_ms, 0U);
}

TEST(RingGame, MinimumChargeBoundary) {
    Game game{};
    ring::game_init(game, 0U);

    (void)step(game, true, false, 3000U);
    (void)step(game, true, false, 3300U);
    EXPECT_EQ(game.charge_ms, RING_GAME_MIN_CHARGE_MS);

    const GameResult r = step(game, false, false, 3320U);
    EXPECT_TRUE(r.attack);
    EXPECT_FALSE(r.miss);
    EXPECT_EQ(game.last_points, 3U);
    EXPECT_EQ(game.score, 3U);
    EXPECT_EQ(game.guards, 0U);
}

TEST(RingGame, PullGuard) {
    Game game{};
    ring::game_init(game, 0U);

    /* Short pull (<300 ms): ignored, no points and no miss. */
    (void)step(game, false, true, 100U);
    (void)step(game, false, true, 250U);
    GameResult r = step(game, false, false, 270U);
    EXPECT_FALSE(r.guard);
    EXPECT_FALSE(r.miss);
    EXPECT_FALSE(r.attack);
    EXPECT_EQ(game.guards, 0U);
    EXPECT_EQ(game.score, 0U);

    /* Hold pull for >=300 ms then release -> GUARD +2 points. */
    (void)step(game, false, true, 500U);
    (void)step(game, false, true, 800U);
    EXPECT_EQ(game.pull_ms, RING_GAME_MIN_PULL_MS);
    r = step(game, false, false, 820U);
    EXPECT_TRUE(r.guard);
    EXPECT_FALSE(r.miss);
    EXPECT_FALSE(r.attack);
    EXPECT_EQ(game.guards, 1U);
    EXPECT_EQ(game.last_points, RING_GAME_GUARD_POINTS);
    EXPECT_EQ(game.score, RING_GAME_GUARD_POINTS);
    EXPECT_EQ(game.pull_ms, 0U);
}

TEST(RingGame, RoundLostResetsScore) {
    Game game{};
    ring::game_init(game, 0U);

    /* Guard gives 2 points, then let the 30 s round expire. */
    (void)step(game, false, true, 100U);
    (void)step(game, false, true, 400U);
    (void)step(game, false, false, 420U);
    EXPECT_EQ(game.score, 2U);

    /* Time left decreases with elapsed time. */
    (void)step(game, false, false, 1000U);
    EXPECT_EQ(ring::game_time_left_ms(game), RING_GAME_ROUND_MS - 1000U);

    const GameResult r = step(game, false, false, RING_GAME_ROUND_MS);
    EXPECT_TRUE(r.round_end);
    EXPECT_FALSE(r.round_won);
    EXPECT_EQ(game.round, 2U);
    EXPECT_EQ(game.level, 1U);
    EXPECT_EQ(game.best_score, 2U);
    EXPECT_EQ(game.score, 0U);
    EXPECT_EQ(ring::game_time_left_ms(game), RING_GAME_ROUND_MS);
}

TEST(RingGame, RoundWonIncreasesLevel) {
    Game game{};
    ring::game_init(game, 0U);

    /* Three full-charge attacks: 10 + 10 + 10 = 30 points. */
    for (std::uint32_t i = 0U; i < 3U; ++i) {
        const std::uint32_t t = 1000U + i * 2000U;
        (void)step(game, true, false, t);
        (void)step(game, true, false, t + 1000U);
        const GameResult r = step(game, false, false, t + 1020U);
        EXPECT_TRUE(r.attack);
    }
    EXPECT_EQ(game.score, RING_GAME_TARGET_SCORE);

    const GameResult r = step(game, false, false, RING_GAME_ROUND_MS);
    EXPECT_TRUE(r.round_end);
    EXPECT_TRUE(r.round_won);
    EXPECT_EQ(game.level, 2U);
    EXPECT_EQ(game.best_score, RING_GAME_TARGET_SCORE);
    EXPECT_EQ(game.score, 0U);
    EXPECT_EQ(game.round, 2U);
}

TEST(RingGame, StrikePointsScaleWithTilt) {
    /* Upright: base points only. */
    EXPECT_EQ(ring::strike_points(0), 5U);
    EXPECT_EQ(ring::strike_points(1000), 10U);
    EXPECT_EQ(ring::strike_points(-1000), 10U);
    EXPECT_EQ(ring::strike_points(500), 7U);
    EXPECT_EQ(ring::strike_points(-500), 7U);
    /* Out-of-range tilt is clamped instead of overflowing. */
    EXPECT_EQ(ring::strike_points(5000), 10U);
    EXPECT_EQ(ring::strike_points(-5000), 10U);
    EXPECT_EQ(ring::strike_points(INT32_MIN), 10U);
    EXPECT_EQ(ring::strike_points(INT32_MAX), 10U);
}

TEST(RingGame, StrikeScoresAttackWithTiltBonus) {
    Game game{};
    ring::game_init(game, 0U);

    /* Upright strike: 5 points. */
    GameResult r = step(game, false, false, 100U, true, 0);
    EXPECT_TRUE(r.attack);
    EXPECT_TRUE(r.strike_attack);
    EXPECT_FALSE(r.miss);
    EXPECT_FALSE(r.guard);
    EXPECT_EQ(game.last_points, 5U);
    EXPECT_EQ(game.score, 5U);
    EXPECT_EQ(game.attacks, 1U);
    EXPECT_EQ(game.strikes, 1U);

    /* Full lean strike: 10 points. */
    r = step(game, false, false, 120U, true, -1000);
    EXPECT_TRUE(r.attack);
    EXPECT_TRUE(r.strike_attack);
    EXPECT_EQ(game.last_points, 10U);
    EXPECT_EQ(game.score, 15U);
    EXPECT_EQ(game.attacks, 2U);
    EXPECT_EQ(game.strikes, 2U);

    /* No strike flag: nothing changes. */
    r = step(game, false, false, 140U, false, 1000);
    EXPECT_FALSE(r.attack);
    EXPECT_FALSE(r.strike_attack);
    EXPECT_EQ(game.score, 15U);
    EXPECT_EQ(game.attacks, 2U);
    EXPECT_EQ(game.strikes, 2U);
}

TEST(RingGame, CApiForwardsToCppImplementation) {
    RingGame game;
    ring_game_init(&game, 0U);

    (void)ring_game_update(&game, true, false, false, 0, 100U);
    (void)ring_game_update(&game, true, false, false, 0, 1100U);
    const RingGameResult r = ring_game_update(&game, false, false, false, 0, 1120U);

    EXPECT_TRUE(r.attack);
    EXPECT_FALSE(r.strike_attack);
    EXPECT_EQ(game.score, 10U);
    EXPECT_EQ(ring_game_charge_percent(&game), 0U);
    EXPECT_EQ(ring_game_time_left_ms(&game), RING_GAME_ROUND_MS - 1120U);

    /* C strike path and helper. */
    const RingGameResult s = ring_game_update(&game, false, false, true, 1000, 1140U);
    EXPECT_TRUE(s.attack);
    EXPECT_TRUE(s.strike_attack);
    EXPECT_EQ(game.score, 20U);
    EXPECT_EQ(game.strikes, 1U);
    EXPECT_EQ(ring_game_strike_points(0), 5U);
    EXPECT_EQ(ring_game_strike_points(-1000), 10U);

    /* Invalid pointers are ignored instead of crashing. */
    ring_game_init(nullptr, 0U);
    const RingGameResult empty = ring_game_update(nullptr, true, true, true, 0, 0U);
    EXPECT_FALSE(empty.attack);
    EXPECT_FALSE(empty.miss);
    EXPECT_FALSE(empty.guard);
    EXPECT_FALSE(empty.strike_attack);
    EXPECT_FALSE(empty.round_end);
    EXPECT_EQ(ring_game_charge_percent(nullptr), 0U);
    EXPECT_EQ(ring_game_time_left_ms(nullptr), 0U);
}

}  // namespace
