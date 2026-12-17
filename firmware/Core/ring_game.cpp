#include "ring_game.hpp"

namespace ring {

void game_init(Game& game, std::uint32_t now_ms) noexcept {
    /* Assign fields explicitly: aggregate zeroing can turn into a memset call,
       and the firmware links with -nostdlib (no libc). */
    game.last_update_ms = now_ms;
    game.round_elapsed_ms = 0U;

    game.charging = false;
    game.charge_ms = 0U;

    game.pulling = false;
    game.pull_ms = 0U;

    game.last_points = 0U;
    game.score = 0U;
    game.best_score = 0U;
    game.level = 1U;
    game.round = 1U;
    game.attacks = 0U;
    game.misses = 0U;
    game.guards = 0U;
    game.strikes = 0U;
}

GameResult game_update(Game& game, bool squeezing, bool pulling, bool strike, std::int32_t tilt,
                       std::uint32_t now_ms) noexcept {
    GameResult result{};

    const std::uint32_t elapsed = now_ms - game.last_update_ms;
    game.last_update_ms = now_ms;
    game.round_elapsed_ms += elapsed;

    /* ---- Squeeze: charge then release to attack ---- */
    if (squeezing) {
        if (!game.charging) {
            game.charging = true;
            game.charge_ms = 0U;
        } else {
            game.charge_ms += elapsed;
            if (game.charge_ms > kMaxChargeMs) {
                game.charge_ms = kMaxChargeMs;
            }
        }
    } else if (game.charging) {
        const std::uint32_t charge = game.charge_ms;
        game.charging = false;
        game.charge_ms = 0U;

        if (charge >= kMinChargeMs) {
            game.last_points = charge / 100U; /* 3..10 points */
            game.score += game.last_points;
            ++game.attacks;
            result.attack = true;
        } else {
            game.last_points = 0U;
            ++game.misses;
            result.miss = true;
        }
    }

    /* ---- Pull: hold briefly then release to guard ---- */
    if (pulling) {
        if (!game.pulling) {
            game.pulling = true;
            game.pull_ms = 0U;
        } else {
            game.pull_ms += elapsed;
            if (game.pull_ms > kMinPullMs) {
                game.pull_ms = kMinPullMs;
            }
        }
    } else if (game.pulling) {
        const std::uint32_t held = game.pull_ms;
        game.pulling = false;
        game.pull_ms = 0U;

        if (held >= kMinPullMs) {
            game.last_points = kGuardPoints;
            game.score += kGuardPoints;
            ++game.guards;
            result.guard = true;
        }
    }

    /* ---- Strike: IMU hit, stronger when leaning ---- */
    if (strike) {
        const std::uint32_t points = strike_points(tilt);
        game.last_points = points;
        game.score += points;
        ++game.attacks;
        ++game.strikes;
        result.attack = true;
        result.strike_attack = true;
    }

    /* ---- Round timer and target ---- */
    if (game.round_elapsed_ms >= kRoundMs) {
        const std::uint32_t round_score = game.score;
        if (round_score > game.best_score) {
            game.best_score = round_score;
        }
        result.round_won = (round_score >= kTargetScore);
        result.round_end = true;

        if (result.round_won) {
            ++game.level;
        }

        ++game.round;
        game.round_elapsed_ms = 0U;
        game.score = 0U;
        game.charging = false;
        game.charge_ms = 0U;
        game.pulling = false;
        game.pull_ms = 0U;
    }

    return result;
}

std::uint32_t strike_points(std::int32_t tilt) noexcept {
    /* Clamp first so negation cannot overflow for extreme int32 values. */
    if (tilt < -kTiltFullScale) {
        tilt = -kTiltFullScale;
    } else if (tilt > kTiltFullScale) {
        tilt = kTiltFullScale;
    }
    const auto lean = static_cast<std::uint32_t>((tilt < 0) ? -tilt : tilt);
    return kStrikeBasePoints +
           (lean * kStrikeMaxBonus) / static_cast<std::uint32_t>(kTiltFullScale);
}

std::uint32_t game_charge_percent(const Game& game) noexcept {
    return (game.charge_ms * 100U) / kMaxChargeMs;
}

std::uint32_t game_time_left_ms(const Game& game) noexcept {
    if (game.round_elapsed_ms >= kRoundMs) {
        return 0U;
    }
    return kRoundMs - game.round_elapsed_ms;
}

}  // namespace ring

/* C ABI for main.c and the rest of the C firmware. */
extern "C" {

void ring_game_init(RingGame* game, uint32_t now_ms) {
    if (game != nullptr) {
        ring::game_init(*game, now_ms);
    }
}

RingGameResult ring_game_update(RingGame* game, bool squeezing, bool pulling, bool strike,
                                int32_t tilt, uint32_t now_ms) {
    if (game == nullptr) {
        return RingGameResult{};
    }
    return ring::game_update(*game, squeezing, pulling, strike, tilt, now_ms);
}

uint32_t ring_game_strike_points(int32_t tilt) {
    return ring::strike_points(tilt);
}

uint32_t ring_game_charge_percent(const RingGame* game) {
    return (game == nullptr) ? 0U : ring::game_charge_percent(*game);
}

uint32_t ring_game_time_left_ms(const RingGame* game) {
    return (game == nullptr) ? 0U : ring::game_time_left_ms(*game);
}

}  // extern "C"
