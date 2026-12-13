#ifndef NANO_EDR_OSSOURCE_H
#define NANO_EDR_OSSOURCE_H

#include "event_source.h"
#include "os_handle.h"

namespace nano_edr {

class OsSource : public IEventSource {
 public:
    explicit OsSource(OsHandle handle);

    void Run(IEventHandler* handler) override;
    OsHandle* os() override { return &source_; }

 private:
    static void Trampoline(const os_event* source,
                           void* raw_context) noexcept;

    OsHandle source_;
};

}

#endif
