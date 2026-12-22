// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef jsonhelpers_h
#define jsonhelpers_h
#include <ArduinoJson.h>
#include "Utils.h"   // strlcpyUtf8

// "If the key exists, assign" in ONE lookup instead of containsKey() + operator[] (two lookups,
// key literal loaded twice, 300+ call sites). A present but null key is ignored: the UI never
// sends null. Not static, so instantiations fold across units.
template<typename TObj, typename T> inline bool jget(TObj &obj, const char *key, T &dst) {
  auto v = obj[key];
  if(v.isNull()) return false;
  dst = v.template as<T>();
  return true;
}
// "If the key holds a string, copy it": another type (number, null) converts to a nullptr
// const char*, which strlcpy would dereference -- a reboot on {"name": 5}.
template<typename TObj> inline bool jgetStr(TObj &obj, const char *key, char *dst, size_t size) {
  const char *v = obj[key] | (const char *)nullptr;
  if(!v) return false;
  strlcpyUtf8(dst, v, size);
  return true;
}
#endif
