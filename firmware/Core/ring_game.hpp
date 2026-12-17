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
inline constexpr std::uint32_t kRoundMs = RING_GAME_ROUND_MS;
inline constexpr std::uint32_t kTargetScore = RING_GAME_TARGET_SCORE;

void game_init(Game& game, std::uint32_t now_ms) noexcept;

/**
 * "Charge, attack, guard" mini-game with rounds and targets.
 * SQUEEZE: hold to charge; release after >= 300 ms -> ATTACK worth
 * charge_ms / 100 points (3..10), shorter -> MISS.
 * PULL: hold >= 300 ms then release -> GUARD +2 points.
 * Round lasts 30 s; if score >= 30 the round is won and level increases.
 */
[[nodiscard]] GameResult game_update(Game& game, bool squeezing, bool pulling,
                                     std::uint32_t now_ms) noexcept;

[[nodiscard]] std::uint32_t game_charge_percent(const Game& game) noexcept;
[[nodiscard]] std::uint32_t game_time_left_ms(const Game& game) noexcept;

}  // namespace ring

#endif /* RING_GAME_HPP */
