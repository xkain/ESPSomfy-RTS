// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef webremotes_h
#define webremotes_h
#include <ESPAsyncWebServer.h>

#define REMOTE_PACK_FILE "/remotes/pack.json.gz"

namespace WebRemotes {
  void registerRoutes(AsyncWebServer &server);
}
#endif
