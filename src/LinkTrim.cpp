// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
//
// Two link-time overrides, no functionality:
// 1. Even with -fno-exceptions, operator new and libstdc++ std::__throw_* pull in the whole
//    exception stage (eh_alloc, cow-stdexcept, string-inst...) only to end in terminate(). Defining
//    them here with abort() gives the same result without it. A missing symbol brings functexcept.o
//    back and the link fails on a duplicate: add that symbol here. Arduino core 2.x (GCC 8) only:
//    with core 3.x (GCC 14, ESP32-C6) functexcept.o is linked anyway and duplicates break the link.
// 2. The core's WiFiGeneric.cpp references WIFI_PROV_EVENT and wifi_prov_mgr_deinit(), which links
//    the whole Wi-Fi provisioning library this firmware never uses. Local definitions keep it out;
//    the handler the core registers on that base is never called.
#include <cstdlib>
#include <cstddef>
#include <new>
#include <esp_event.h>
#include <esp_arduino_version.h>

#if ESP_ARDUINO_VERSION_MAJOR < 3
void *operator new(size_t n) { void *p = malloc(n ? n : 1); if(!p) abort(); return p; }
void *operator new[](size_t n) { void *p = malloc(n ? n : 1); if(!p) abort(); return p; }
void *operator new(size_t n, const std::nothrow_t &) noexcept { return malloc(n ? n : 1); }
void *operator new[](size_t n, const std::nothrow_t &) noexcept { return malloc(n ? n : 1); }
void operator delete(void *p) noexcept { free(p); }
void operator delete[](void *p) noexcept { free(p); }
void operator delete(void *p, size_t) noexcept { free(p); }
void operator delete[](void *p, size_t) noexcept { free(p); }

namespace std {
  void __throw_bad_alloc() { abort(); }
  void __throw_bad_cast() { abort(); }
  void __throw_bad_typeid() { abort(); }
  void __throw_bad_exception() { abort(); }
  void __throw_bad_function_call() { abort(); }
  void __throw_logic_error(const char *) { abort(); }
  void __throw_domain_error(const char *) { abort(); }
  void __throw_invalid_argument(const char *) { abort(); }
  void __throw_length_error(const char *) { abort(); }
  void __throw_out_of_range(const char *) { abort(); }
  void __throw_out_of_range_fmt(const char *, ...) { abort(); }
  void __throw_runtime_error(const char *) { abort(); }
  void __throw_range_error(const char *) { abort(); }
  void __throw_overflow_error(const char *) { abort(); }
  void __throw_underflow_error(const char *) { abort(); }
  void __throw_system_error(int) { abort(); }
}
#endif

extern "C" {
  ESP_EVENT_DEFINE_BASE(WIFI_PROV_EVENT);
  void wifi_prov_mgr_deinit(void) {}
}
