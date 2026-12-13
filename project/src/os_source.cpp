#include "os_source.h"

#include <stdexcept>
#include <string>
#include <utility>

#include "event.h"

namespace {

nano_edr::EventParts ConvertEvent(const os_event& source) {
    nano_edr::EventParts parts;
    parts.ts = std::to_string(source.ts);
    if (source.type != nullptr) {
        parts.type = source.type;
    }
    if (source.pid != 0) {
        parts.pid = std::to_string(source.pid);
    }
    parts.fields.reserve(source.field_count);
    for (std::size_t index = 0; index < source.field_count; ++index) {
        const os_kv& field = source.fields[index];
        parts.fields.push_back(
            {field.key == nullptr ? "" : field.key,
             field.value == nullptr ? "" : field.value});
    }
    return parts;
}

}

namespace nano_edr {

OsSource::OsSource(OsHandle handle) : source_(std::move(handle)) {}

void OsSource::Run(IEventHandler* handler) {
    const auto subscription = source_.Subscribe(Trampoline, handler);
    if (!subscription) {
        throw std::runtime_error(subscription.error().Message());
    }
    const auto start = source_.Start();
    if (!start) {
        throw std::runtime_error(start.error().Message());
    }

    while (true) {
        const auto result = source_.Wait(100);
        if (!result) {
            throw std::runtime_error(result.error().Message());
        }
        if (*result == WaitOutcome::kFinished) {
            return;
        }
        handler->OnTick();
    }
}

void OsSource::Trampoline(const os_event* source,
                          void* raw_context) noexcept {
    IEventHandler* handler = static_cast<IEventHandler*>(raw_context);
    if (handler == nullptr) {
        return;
    }

    try {
        if (source == nullptr) {
            throw std::runtime_error("источник передал пустое событие");
        }
        handler->HandleEvent(Event(ConvertEvent(*source)));
    } catch (...) {
        handler->OnBroken();
    }
}

}
