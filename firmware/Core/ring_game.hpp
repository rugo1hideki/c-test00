#ifndef RING_GAME_HPP
#define RING_GAME_HPP

#include <cstdint>

#include "ring_game.h"

namespace ring {

using Game = RingGame;
using GameResult = RingGameResult;

inline constexpr std::uint32_t kMaxChargeMs = RING_GAME_MAX_CHARGE_MS;
inline constexpr std::uint32_t kMinChargeMs = RING_GAME_MIN_CHARGE_MS;
inline constexpr std::uint32_t kMinPullMs = RING_GAME_MIN_PULL_MS;
inline constexpr std::uint32_t kGuardPoints = RING_GAME_GUARD_POINTS;
inline constexpr std::uint32_t kStrikeBasePoints = RING_GAME_STRIKE_BASE_POINTS;
inline constexpr std::uint32_t kStrikeMaxBonus = RING_GAME_STRIKE_MAX_BONUS;
inline constexpr std::int32_t kTiltFullScale = RING_GAME_TILT_FULL_SCALE;
inline constexpr std::uint32_t kRoundMs = RING_GAME_ROUND_MS;
inline constexpr std::uint32_t kTargetScore = RING_GAME_TARGET_SCORE;

void game_init(Game& game, std::uint32_t now_ms) noexcept;

/**
 * "Charge, attack, guard" mini-game with rounds and targets.
 * SQUEEZE: hold to charge; release after >= 300 ms -> ATTACK worth
 * charge_ms / 100 points (3..10), shorter -> MISS.
 * PULL: hold >= 300 ms then release -> GUARD +2 points.
 * STRIKE: one-shot event from ring_motion -> ATTACK worth 5 base points
 * plus up to 5 bonus points scaled by |tilt| (tilt clamped to +-1000).
 * Round lasts 30 s; if score >= 30 the round is won and level increases.
 */
[[nodiscard]] GameResult game_update(Game& game, bool squeezing, bool pulling, bool strike,
                                     std::int32_t tilt, std::uint32_t now_ms) noexcept;

/** Points for a strike at the given tilt: 5 (upright) .. 10 (|tilt| >= 1000). */
[[nodiscard]] std::uint32_t strike_points(std::int32_t tilt) noexcept;

[[nodiscard]] std::uint32_t game_charge_percent(const Game& game) noexcept;
[[nodiscard]] std::uint32_t game_time_left_ms(const Game& game) noexcept;

}  // namespace ring

#endif /* RING_GAME_HPP */
