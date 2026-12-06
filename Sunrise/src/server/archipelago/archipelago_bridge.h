#pragma once

#include <cstdint>
#include <string_view>

// Links Sunrise to the Sunrise Archipelago client through two JSON files beside the DLL, in
// `Sunrise\archipelago\`. See archipelago_protocol.h for the documents. Off unless the core
// setting `archipelago` is true.

namespace sunrise::server::archipelago {

/**
 * Records that a script reached a milestone. Safe from any thread; the file is written on the
 * next service slice. Does nothing while the bridge is off.
 * @param stem The controller stem of the activity's script, such as `edz_freeroam`.
 * @param name The milestone, such as `complete` or `lost_sector/32`.
 */
void report_milestone(std::string_view stem, std::string_view name) noexcept;

/** @return True when a received item unlocked this key. */
[[nodiscard]] bool unlocked(std::string_view key) noexcept;

/**
 * Reads the client's document, applies received items one at a time and writes the game's.
 * Runs on the server thread.
 * @param now Monotonic tick count in milliseconds.
 */
void service(std::uint64_t now) noexcept;

/** Writes pending state and forgets it. */
void shutdown() noexcept;

} // namespace sunrise::server::archipelago
