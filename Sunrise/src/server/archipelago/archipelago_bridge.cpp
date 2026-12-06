#include "archipelago_bridge.h"

#include <Windows.h>

#include <cstdint>
#include <new>
#include <string>
#include <string_view>
#include <vector>

#include "../../core/filesystem/path.h"
#include "../../core/filesystem/temporary_sibling.h"
#include "../../core/logging/log.h"
#include "../../core/settings/settings.h"
#include "../bap/investment_operations.h"
#include "archipelago_protocol.h"

namespace sunrise::server::archipelago {
namespace {

constexpr std::wstring_view kClientFile = L"archipelago\\client.json";
constexpr std::wstring_view kGameFile = L"archipelago\\game.json";
/** How often the client's document is checked for a change. */
constexpr std::uint64_t kPollIntervalMs = 1'000;
/** How long a grant waits after a refusal that a later account state can lift. */
constexpr std::uint64_t kRetryDelayMs = 5'000;
/** The client's document is small; a larger file is refused rather than read. */
constexpr DWORD kMaximumFileBytes = 8U * 1024U * 1024U;

/** The grant currently submitted, if any. */
struct InFlight {
    bool active{};
    std::uint64_t operationId{};
    std::uint64_t index{};
};

// Milestones arrive from mission callbacks; everything else is touched by the server thread only.
SRWLOCK g_reportLock = SRWLOCK_INIT;
std::vector<std::string> g_reported{};
std::vector<std::string> g_unlockedView{};

bool g_loaded{};
bool g_dirty{};
GameState g_state{};
ClientDocument g_client{};
bool g_hasClient{};
FILETIME g_clientWritten{};
std::uint64_t g_nextPoll{};
std::uint64_t g_retryAt{};
std::uint32_t g_attempt{};
InFlight g_inFlight{};

void log_info(const char* format, const char* detail) noexcept {
    core::log::writef(core::log::Channel::server, core::log::Level::info, format, detail);
}

[[nodiscard]] bool resolve(std::wstring_view relative, core::path::Buffer& output) noexcept {
    return core::path::artifact_file(relative, output);
}

/** @return False when the file is missing or unreadable; output is then empty. */
[[nodiscard]] bool read_file(const core::path::Buffer& path, std::string& output) {
    output.clear();
    HANDLE file = CreateFileW(path.chars.data(),
                              GENERIC_READ,
                              FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                              nullptr,
                              OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL,
                              nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return false;
    }
    LARGE_INTEGER size{};
    bool ok = GetFileSizeEx(file, &size) != FALSE && size.QuadPart >= 0
              && size.QuadPart <= kMaximumFileBytes;
    if (ok) {
        output.resize(static_cast<std::size_t>(size.QuadPart));
        DWORD read = 0;
        ok = output.empty()
             || (ReadFile(file, output.data(), static_cast<DWORD>(output.size()), &read, nullptr)
                     != FALSE
                 && read == output.size());
    }
    CloseHandle(file);
    if (!ok) {
        output.clear();
    }
    return ok;
}

/** @return True when the file's last write time differs from `last`, which it then updates. */
[[nodiscard]] bool changed(const core::path::Buffer& path, FILETIME& last) noexcept {
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (GetFileAttributesExW(path.chars.data(), GetFileExInfoStandard, &data) == FALSE) {
        return false;
    }
    if (CompareFileTime(&data.ftLastWriteTime, &last) == 0) {
        return false;
    }
    last = data.ftLastWriteTime;
    return true;
}

void load_state() {
    g_loaded = true;
    core::path::Buffer path{};
    std::string text;
    if (!resolve(kGameFile, path) || !read_file(path, text)) {
        return;
    }
    std::string error;
    if (!parse_state(text, g_state, error)) {
        // Keep the unreadable file's milestones out of a fresh state rather than guess at them.
        log_info("ev=archipelago stage=load result=refused reason=%s", error.c_str());
        g_state = {};
    }
}

void save_state() {
    core::path::Buffer path{};
    if (!resolve(kGameFile, path) || !core::path::replace_file(
                                         {path.chars.data(), path.length}, write_state(g_state))) {
        log_info("ev=archipelago stage=save result=failed%s", "");
        return;
    }
    g_dirty = false;
}

void set_status(std::string_view status) {
    if (g_state.status != status) {
        g_state.status = std::string(status);
        g_dirty = true;
    }
}

void publish_unlocks() {
    AcquireSRWLockExclusive(&g_reportLock);
    g_unlockedView = g_state.unlocks;
    ReleaseSRWLockExclusive(&g_reportLock);
}

void drain_reports() {
    std::vector<std::string> reported;
    AcquireSRWLockExclusive(&g_reportLock);
    reported.swap(g_reported);
    ReleaseSRWLockExclusive(&g_reportLock);
    for (const std::string& key : reported) {
        if (g_state.milestones.size() < kMaximumMilestones && insert_sorted(g_state.milestones, key)) {
            log_info("ev=archipelago stage=milestone key=%s", key.c_str());
            g_dirty = true;
        }
    }
}

void poll_client(std::uint64_t now) {
    if (now < g_nextPoll) {
        return;
    }
    g_nextPoll = now + kPollIntervalMs;
    core::path::Buffer path{};
    if (!resolve(kClientFile, path) || !changed(path, g_clientWritten)) {
        return;
    }
    std::string text;
    ClientDocument document{};
    std::string error;
    if (!read_file(path, text) || !parse_client(text, document, error)) {
        // The client may be mid-write; the next change is read again.
        g_clientWritten = {};
        log_info("ev=archipelago stage=client result=refused reason=%s", error.c_str());
        return;
    }
    if (adopt_seed(g_state, document.seed)) {
        log_info("ev=archipelago stage=client result=seed seed=%s", document.seed.c_str());
        g_inFlight = {};
        g_attempt = 0;
        g_dirty = true;
        publish_unlocks();
    }
    g_client = std::move(document);
    g_hasClient = true;
}

void advance(std::string_view failure) {
    if (!failure.empty()) {
        g_state.failures.push_back({g_state.applied, std::string(failure)});
        core::log::writef(core::log::Channel::server,
                          core::log::Level::warn,
                          "ev=archipelago stage=grant result=failed index=%llu reason=%.*s",
                          static_cast<unsigned long long>(g_state.applied),
                          static_cast<int>(failure.size()),
                          failure.data());
    }
    ++g_state.applied;
    g_attempt = 0;
    g_inFlight = {};
    g_dirty = true;
}

/** Follows the submitted grant to its end. */
void follow_grant(std::uint64_t now) {
    bap::InvestmentReceipt receipt{};
    if (!bap::investment_receipt(g_inFlight.operationId, receipt)) {
        // The receipt was dropped, such as by an editor disconnect; submit again.
        g_inFlight = {};
        ++g_attempt;
        return;
    }
    switch (receipt.state) {
    case bap::InvestmentReceiptState::queued:
    case bap::InvestmentReceiptState::deferred:
        set_status(receipt.wait == bap::InvestmentWait::publicationPeer ? "waiting_for_peer"
                                                                        : "granting");
        return;
    case bap::InvestmentReceiptState::published:
    case bap::InvestmentReceiptState::committedUnpublished:
        static_cast<void>(bap::acknowledge_investment_receipt(g_inFlight.operationId, receipt));
        advance({});
        return;
    case bap::InvestmentReceiptState::refused: {
        const std::string_view reason(receipt.reason != nullptr ? receipt.reason : "refused");
        static_cast<void>(bap::acknowledge_investment_receipt(g_inFlight.operationId, receipt));
        if (permanent_refusal(reason)) {
            advance(reason);
            return;
        }
        g_inFlight = {};
        ++g_attempt;
        g_retryAt = now + kRetryDelayMs;
        set_status("waiting_for_character");
        return;
    }
    }
}

void submit_grant(std::uint64_t now, const Action& action) {
    bap::InvestmentContext context{};
    if (!bap::investment_context(context) || context.live.characterSoid == 0) {
        g_retryAt = now + kRetryDelayMs;
        set_status("waiting_for_character");
        return;
    }
    bap::InvestmentOperation operation{};
    operation.id = operation_id(g_state.seed, g_state.applied, g_attempt);
    operation.target = context.live;
    operation.request = bap::GrantItemOperation{action.itemHash, action.quantity};
    bap::InvestmentReceipt receipt{};
    switch (bap::submit_investment_operation(operation, GetCurrentProcessId(), receipt)) {
    case bap::InvestmentSubmission::accepted:
        g_inFlight = {true, operation.id, g_state.applied};
        set_status("granting");
        return;
    case bap::InvestmentSubmission::reused:
        ++g_attempt;
        return;
    case bap::InvestmentSubmission::refused:
        g_retryAt = now + kRetryDelayMs;
        return;
    }
}

void apply_items(std::uint64_t now) {
    if (g_inFlight.active) {
        follow_grant(now);
        return;
    }
    if (!g_hasClient || g_state.applied >= g_client.items.size()) {
        set_status(g_hasClient ? "ready" : "waiting_for_client");
        return;
    }
    if (now < g_retryAt) {
        return;
    }
    const Action& action = g_client.items[static_cast<std::size_t>(g_state.applied)];
    switch (action.kind) {
    case ActionKind::none:
        advance({});
        return;
    case ActionKind::unlock:
        if (g_state.unlocks.size() >= kMaximumUnlocks) {
            advance("unlock_capacity");
            return;
        }
        insert_sorted(g_state.unlocks, action.key);
        publish_unlocks();
        advance({});
        return;
    case ActionKind::grantItem:
        submit_grant(now, action);
        return;
    }
}

} // namespace

void report_milestone(std::string_view stem, std::string_view name) noexcept {
    if (!core::settings::get().archipelago) {
        return;
    }
    try {
        std::string key;
        if (!milestone_key(stem, name, key)) {
            core::log::writef(core::log::Channel::server,
                              core::log::Level::warn,
                              "ev=archipelago stage=milestone result=invalid stem=%.*s name=%.*s",
                              static_cast<int>(stem.size()),
                              stem.data(),
                              static_cast<int>(name.size()),
                              name.data());
            return;
        }
        AcquireSRWLockExclusive(&g_reportLock);
        g_reported.push_back(std::move(key));
        ReleaseSRWLockExclusive(&g_reportLock);
    } catch (const std::bad_alloc&) {
    }
}

bool unlocked(std::string_view key) noexcept {
    AcquireSRWLockShared(&g_reportLock);
    bool found = false;
    for (const std::string& unlock : g_unlockedView) {
        if (unlock == key) {
            found = true;
            break;
        }
    }
    ReleaseSRWLockShared(&g_reportLock);
    return found;
}

void service(std::uint64_t now) noexcept {
    if (!core::settings::get().archipelago) {
        return;
    }
    try {
        if (!g_loaded) {
            load_state();
            publish_unlocks();
            g_dirty = true;
        }
        drain_reports();
        poll_client(now);
        apply_items(now);
        if (g_dirty) {
            save_state();
        }
    } catch (const std::bad_alloc&) {
        log_info("ev=archipelago stage=service result=out_of_memory%s", "");
    }
}

void shutdown() noexcept {
    try {
        if (g_loaded) {
            drain_reports();
            if (g_dirty) {
                save_state();
            }
        }
    } catch (const std::bad_alloc&) {
    }
    g_loaded = false;
    g_dirty = false;
    g_state = {};
    g_client = {};
    g_hasClient = false;
    g_clientWritten = {};
    g_inFlight = {};
    AcquireSRWLockExclusive(&g_reportLock);
    g_reported.clear();
    g_unlockedView.clear();
    ReleaseSRWLockExclusive(&g_reportLock);
}

} // namespace sunrise::server::archipelago
