#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// The documents the Archipelago bridge shares with the Sunrise Archipelago client, and the state
// it keeps between sessions. Nothing here touches Windows, files or game state, so it builds and
// tests on any platform.
//
// The client writes `archipelago/client.json`: the seed it is connected to and every item it has
// received, in order, already translated into game actions. The game writes
// `archipelago/game.json`: the milestones it saw, how many items it applied, and any it could not.
// The game never sees an Archipelago id: the client maps milestones to locations and items to
// actions.

namespace sunrise::server::archipelago {

inline constexpr std::uint64_t kProtocolVersion = 1;
/** A milestone or unlock key is lowercase ASCII letters, digits and `_ . / -`, up to this long. */
inline constexpr std::size_t kMaximumKeyBytes = 128;
inline constexpr std::size_t kMaximumSeedBytes = 256;
inline constexpr std::size_t kMaximumReasonBytes = 64;
inline constexpr std::size_t kMaximumItems = 65'536;
inline constexpr std::size_t kMaximumMilestones = 8'192;
inline constexpr std::size_t kMaximumUnlocks = 1'024;
/** The name a mission reports when it completes. */
inline constexpr std::string_view kCompleteMilestone = "complete";

enum class ActionKind : std::uint8_t {
    /** Applied with no effect, such as an item the client resolves on its own side. */
    none,
    /** Grants one item through the same staging as world rewards. */
    grantItem,
    /** Records an unlock key that game features can test. */
    unlock,
};

/** One received item, translated by the client. */
struct Action {
    ActionKind kind{};
    std::uint32_t itemHash{};
    std::uint32_t quantity{};
    std::string key{};

    bool operator==(const Action&) const = default;
};

/** `client.json`. An item's index is its position. */
struct ClientDocument {
    std::string seed{};
    std::vector<Action> items{};
};

/** An item the game could not apply, and why. The game moves past it. */
struct Failure {
    std::uint64_t index{};
    std::string reason{};

    bool operator==(const Failure&) const = default;
};

/** `game.json`, which is also the state the game keeps between sessions. */
struct GameState {
    /** Empty until a client connects; milestones seen before that are kept for it. */
    std::string seed{};
    /** Items processed so far, which is also the index of the next item. */
    std::uint64_t applied{};
    /** Sorted and unique. */
    std::vector<std::string> milestones{};
    /** Sorted and unique. */
    std::vector<std::string> unlocks{};
    std::vector<Failure> failures{};
    /** Written for the client to show; not read back. */
    std::string status{};
};

/** @return True for a key in the milestone and unlock alphabet. */
[[nodiscard]] bool valid_key(std::string_view key) noexcept;

/**
 * Joins a script's stem and a milestone name into the key the client maps.
 * @return False, leaving output empty, when the result is not a valid key.
 */
[[nodiscard]] bool milestone_key(std::string_view stem, std::string_view name, std::string& output);

/** @param error Receives a short reason when the document is refused. */
[[nodiscard]] bool parse_client(std::string_view text, ClientDocument& output, std::string& error);
[[nodiscard]] bool parse_state(std::string_view text, GameState& output, std::string& error);
[[nodiscard]] std::string write_state(const GameState& state);

/** Adds a key to a sorted unique list. @return True when it was not there before. */
bool insert_sorted(std::vector<std::string>& keys, std::string_view key);

/**
 * Binds the state to the client's seed. A different seed is a different multiworld, so the
 * state starts over; an unbound state keeps the milestones it collected.
 * @return True when the state changed.
 */
bool adopt_seed(GameState& state, std::string_view seed);

/** @return A nonzero operation id, the same for the same seed, item and attempt. */
[[nodiscard]] std::uint64_t
operation_id(std::string_view seed, std::uint64_t index, std::uint32_t attempt) noexcept;

/**
 * @return True when a grant refusal will repeat however often it is retried, so the item is
 *         recorded as failed. Other refusals wait on the account, character or a peer.
 */
[[nodiscard]] bool permanent_refusal(std::string_view reason) noexcept;

} // namespace sunrise::server::archipelago
