#include <cstdint>
#include <print>
#include <string>

#include "event.h"
#include "field_traits.h"
#include "fields.h"
#include "os_error.h"
#include "os_handle.h"
#include "response.h"

namespace nano_edr {
namespace {

uint32_t PidNumber(const std::string& text) {
    uint64_t value = 0;
    if (!FieldTraits<uint64_t>::Parse(text, &value)) {
        return 0;
    }
    if (value > 0xFFFFFFFFull) {
        return 0;
    }
    return static_cast<uint32_t>(value);
}

void CountFileError(OsErrorKind kind, ResponseStats* stats) {
    if (kind == OsErrorKind::kBusy) {
        ++stats->file_busy;
    } else if (kind == OsErrorKind::kNoSuchFile) {
        ++stats->file_gone;
    } else {
        ++stats->file_denied;
    }
}

}

bool Responder::ResolveStart(const std::string& pid, Timestamp planned,
                             uint64_t* out) {
    if (planned.ms != 0) {
        *out = planned.ms;
        return true;
    }

    ++stats_.queries;
    const auto info = os_->QueryProcess(PidNumber(pid));
    if (!info) {
        return false;
    }
    *out = info->start_time;
    return true;
}

void Responder::Kill(const Action& action) {
    uint64_t start = 0;
    if (!ResolveStart(action.pid, action.expected_start, &start)) {
        ++stats_.kill_gone;
        std::print("[ACT] kill pid={} — процесса уже нет\n", action.pid);
        return;
    }

    const auto result = os_->Kill(PidNumber(action.pid), start);
    if (result) {
        ++stats_.killed;
    } else if (result.error().kind == OsErrorKind::kNoSuchProcess) {
        ++stats_.kill_gone;
    } else if (result.error().kind == OsErrorKind::kPidReused) {
        ++stats_.kill_reused;
    } else {
        ++stats_.kill_denied;
    }
    std::print("[ACT] kill pid={} start={} {}\n", action.pid, start,
               OutcomeText(result));
}

void Responder::MoveToQuarantine(const Action& action) {
    const auto result = os_->MoveFile(action.path, action.to);
    if (result) {
        ++stats_.quarantined;
    } else {
        CountFileError(result.error().kind, &stats_);
    }
    std::print("[ACT] quarantine {} -> {} {}\n", action.path, action.to,
               OutcomeText(result));
}

void Responder::Delete(const Action& action) {
    const auto result = os_->DeleteFile(action.path);
    if (result) {
        ++stats_.deleted;
    } else {
        CountFileError(result.error().kind, &stats_);
    }
    std::print("[ACT] delete {} {}\n", action.path, OutcomeText(result));
}

bool Responder::Recognize(const Event& event) {
    const std::string* actor = FindField(event, "actor");
    if (actor != nullptr && !actor->empty()) {
        if (self_pid_.empty()) {
            self_pid_ = *actor;
        }
        ++stats_.own_events;
        return true;
    }

    if (!self_pid_.empty() && event.pid() == self_pid_) {
        ++stats_.own_events;
        return true;
    }

    return false;
}

}
