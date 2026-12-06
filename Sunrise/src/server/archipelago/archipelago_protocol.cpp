#include "archipelago_protocol.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <span>

#include "../../core/json/reader.h"

namespace sunrise::server::archipelago {
namespace {

using core::json::Reader;

/** Reads one string and decodes its escapes, refusing text longer than `capacity`. */
[[nodiscard]] bool read_text(Reader& reader, std::size_t capacity, std::string& output) {
    std::string_view raw;
    if (!reader.string(raw)) {
        return false;
    }
    std::array<char, kMaximumSeedBytes> bytes{};
    std::size_t length = 0;
    if (capacity > bytes.size()
        || !core::json::decode_string(raw, std::span(bytes).first(capacity), length)) {
        return false;
    }
    output.assign(bytes.data(), length);
    return true;
}

[[nodiscard]] bool read_key(Reader& reader, std::string& output) {
    return read_text(reader, kMaximumKeyBytes, output) && valid_key(output);
}

/** Reads `[ value, ... ]`, calling `element` once per value. */
template <typename Element>
[[nodiscard]] bool read_array(Reader& reader, std::size_t limit, Element element) {
    if (!reader.consume('[')) {
        return false;
    }
    if (reader.consume(']')) {
        return true;
    }
    for (std::size_t count = 0;; ++count) {
        if (count == limit || !element()) {
            return false;
        }
        if (reader.consume(']')) {
            return true;
        }
        if (!reader.consume(',')) {
            return false;
        }
    }
}

/** Reads `{ "key": value, ... }`, calling `member` with each key; it reads or skips the value. */
template <typename Member>
[[nodiscard]] bool read_object(Reader& reader, Member member) {
    if (!reader.consume('{')) {
        return false;
    }
    if (reader.consume('}')) {
        return true;
    }
    for (;;) {
        std::string_view key;
        if (!reader.string(key) || !reader.consume(':') || !member(key)) {
            return false;
        }
        if (reader.consume('}')) {
            return true;
        }
        if (!reader.consume(',')) {
            return false;
        }
    }
}

[[nodiscard]] bool read_u32(Reader& reader, std::uint32_t& output) {
    std::uint64_t value = 0;
    if (!reader.unsigned_integer(value) || value > 0xFFFF'FFFFULL) {
        return false;
    }
    output = static_cast<std::uint32_t>(value);
    return true;
}

[[nodiscard]] bool read_action(Reader& reader, Action& output) {
    bool hasKind = false;
    bool hasHash = false;
    std::uint32_t quantity = 1;
    const bool read = read_object(reader, [&](std::string_view key) {
        if (key == "action") {
            std::string_view kind;
            if (hasKind || !reader.string(kind)) {
                return false;
            }
            hasKind = true;
            if (kind == "none") {
                output.kind = ActionKind::none;
            } else if (kind == "grant_item") {
                output.kind = ActionKind::grantItem;
            } else if (kind == "unlock") {
                output.kind = ActionKind::unlock;
            } else {
                return false;
            }
            return true;
        }
        if (key == "item_hash") {
            hasHash = true;
            return read_u32(reader, output.itemHash);
        }
        if (key == "quantity") {
            return read_u32(reader, quantity);
        }
        if (key == "key") {
            return read_key(reader, output.key);
        }
        return reader.skip_value(1);
    });
    if (!read || !hasKind) {
        return false;
    }
    switch (output.kind) {
    case ActionKind::none:
        return true;
    case ActionKind::grantItem:
        output.quantity = quantity;
        return hasHash && output.itemHash != 0 && quantity != 0;
    case ActionKind::unlock:
        return !output.key.empty();
    }
    return false;
}

[[nodiscard]] bool read_protocol(Reader& reader) {
    std::uint64_t version = 0;
    return reader.unsigned_integer(version) && version == kProtocolVersion;
}

void append_escaped(std::string& output, std::string_view text) {
    output.push_back('"');
    for (const char raw : text) {
        const auto byte = static_cast<unsigned char>(raw);
        if (raw == '"' || raw == '\\') {
            output.push_back('\\');
            output.push_back(raw);
        } else if (byte < 0x20) {
            std::array<char, 8> escaped{};
            std::snprintf(escaped.data(), escaped.size(), "\\u%04x", byte);
            output.append(escaped.data());
        } else {
            output.push_back(raw);
        }
    }
    output.push_back('"');
}

void append_keys(std::string& output, const std::vector<std::string>& keys) {
    output.push_back('[');
    for (std::size_t index = 0; index < keys.size(); ++index) {
        output.append(index == 0 ? "\n    " : ",\n    ");
        append_escaped(output, keys[index]);
    }
    output.append(keys.empty() ? "]" : "\n  ]");
}

} // namespace

bool valid_key(std::string_view key) noexcept {
    if (key.empty() || key.size() > kMaximumKeyBytes) {
        return false;
    }
    return std::all_of(key.begin(), key.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '.' || c == '/'
               || c == '-';
    });
}

bool milestone_key(std::string_view stem, std::string_view name, std::string& output) {
    output.clear();
    if (stem.empty() || name.empty() || stem.find('/') != std::string_view::npos) {
        return false;
    }
    std::string key;
    key.reserve(stem.size() + 1 + name.size());
    key.append(stem).push_back('/');
    key.append(name);
    if (!valid_key(key)) {
        return false;
    }
    output = std::move(key);
    return true;
}

bool parse_client(std::string_view text, ClientDocument& output, std::string& error) {
    output = {};
    Reader reader(text);
    bool hasProtocol = false;
    bool hasSeed = false;
    const bool read = read_object(reader, [&](std::string_view key) {
        if (key == "protocol") {
            hasProtocol = true;
            return read_protocol(reader);
        }
        if (key == "seed") {
            hasSeed = true;
            return read_text(reader, kMaximumSeedBytes, output.seed) && !output.seed.empty();
        }
        if (key == "items") {
            return read_array(reader, kMaximumItems, [&] {
                Action action{};
                if (!read_action(reader, action)) {
                    return false;
                }
                output.items.push_back(std::move(action));
                return true;
            });
        }
        return reader.skip_value(1);
    });
    if (!read || !reader.at_end()) {
        error = "malformed at byte " + std::to_string(reader.position());
        output = {};
        return false;
    }
    if (!hasProtocol || !hasSeed) {
        error = hasProtocol ? "no seed" : "no or unsupported protocol";
        output = {};
        return false;
    }
    return true;
}

bool parse_state(std::string_view text, GameState& output, std::string& error) {
    output = {};
    Reader reader(text);
    bool hasProtocol = false;
    const bool read = read_object(reader, [&](std::string_view key) {
        if (key == "protocol") {
            hasProtocol = true;
            return read_protocol(reader);
        }
        if (key == "seed") {
            return read_text(reader, kMaximumSeedBytes, output.seed);
        }
        if (key == "applied") {
            return reader.unsigned_integer(output.applied) && output.applied <= kMaximumItems;
        }
        if (key == "milestones" || key == "unlocks") {
            auto& keys = key == "milestones" ? output.milestones : output.unlocks;
            const std::size_t limit = key == "milestones" ? kMaximumMilestones : kMaximumUnlocks;
            return read_array(reader, limit, [&] {
                std::string value;
                if (!read_key(reader, value)) {
                    return false;
                }
                insert_sorted(keys, value);
                return true;
            });
        }
        if (key == "failures") {
            return read_array(reader, kMaximumItems, [&] {
                Failure failure{};
                bool hasIndex = false;
                const bool member = read_object(reader, [&](std::string_view field) {
                    if (field == "index") {
                        hasIndex = true;
                        return reader.unsigned_integer(failure.index);
                    }
                    if (field == "reason") {
                        return read_text(reader, kMaximumReasonBytes, failure.reason);
                    }
                    return reader.skip_value(2);
                });
                if (!member || !hasIndex) {
                    return false;
                }
                output.failures.push_back(std::move(failure));
                return true;
            });
        }
        return reader.skip_value(1);
    });
    if (!read || !reader.at_end() || !hasProtocol) {
        error = read && !hasProtocol ? "no or unsupported protocol"
                                     : "malformed at byte " + std::to_string(reader.position());
        output = {};
        return false;
    }
    return true;
}

std::string write_state(const GameState& state) {
    std::string output = "{\n  \"protocol\": " + std::to_string(kProtocolVersion) + ",\n  \"seed\": ";
    append_escaped(output, state.seed);
    output.append(",\n  \"applied\": ").append(std::to_string(state.applied));
    output.append(",\n  \"status\": ");
    append_escaped(output, state.status);
    output.append(",\n  \"milestones\": ");
    append_keys(output, state.milestones);
    output.append(",\n  \"unlocks\": ");
    append_keys(output, state.unlocks);
    output.append(",\n  \"failures\": [");
    for (std::size_t index = 0; index < state.failures.size(); ++index) {
        output.append(index == 0 ? "\n    {\"index\": " : ",\n    {\"index\": ");
        output.append(std::to_string(state.failures[index].index)).append(", \"reason\": ");
        append_escaped(output, state.failures[index].reason);
        output.push_back('}');
    }
    output.append(state.failures.empty() ? "]\n}\n" : "\n  ]\n}\n");
    return output;
}

bool insert_sorted(std::vector<std::string>& keys, std::string_view key) {
    const auto found = std::lower_bound(keys.begin(), keys.end(), key);
    if (found != keys.end() && *found == key) {
        return false;
    }
    keys.insert(found, std::string(key));
    return true;
}

bool adopt_seed(GameState& state, std::string_view seed) {
    if (state.seed == seed) {
        return false;
    }
    if (!state.seed.empty()) {
        state = {};
    }
    state.seed = std::string(seed);
    return true;
}

std::uint64_t operation_id(std::string_view seed, std::uint64_t index, std::uint32_t attempt) noexcept {
    // FNV-1a over the seed, then the index and attempt bytes.
    std::uint64_t hash = 0xcbf2'9ce4'8422'2325ULL;
    const auto mix = [&hash](std::uint8_t byte) {
        hash ^= byte;
        hash *= 0x100'0000'01b3ULL;
    };
    for (const char c : seed) {
        mix(static_cast<std::uint8_t>(c));
    }
    for (int shift = 0; shift < 64; shift += 8) {
        mix(static_cast<std::uint8_t>(index >> shift));
    }
    for (int shift = 0; shift < 32; shift += 8) {
        mix(static_cast<std::uint8_t>(attempt >> shift));
    }
    return hash == 0 ? 1 : hash;
}

bool permanent_refusal(std::string_view reason) noexcept {
    // The item or quantity itself is wrong; no later account state changes that.
    return reason == "item_definition" || reason == "item_route" || reason == "quantity"
           || reason == "rewards_unsupported";
}

} // namespace sunrise::server::archipelago
