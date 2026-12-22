// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef webshadesrest_h
#define webshadesrest_h
#include <ESPAsyncWebServer.h>

// CRUD for rooms, shades, groups and schedules: lists, get/save/add/delete by id, sort order,
// group options, device<->group linking.
// The handlers declared below are those Web::begin() also mounts on apiServer (8081), in addition
// to registerRoutes() on the main server. There /room, /shade, /group and /schedule are GET only,
// while port 80 also accepts PUT/POST. /saveRoom, /saveShade and /saveGroup stay internal.
namespace WebShadesRest {
  void handleGetRooms(AsyncWebServerRequest *request);
  void handleGetShades(AsyncWebServerRequest *request);
  void handleGetGroups(AsyncWebServerRequest *request);
  void handleGetSchedules(AsyncWebServerRequest *request);
  void handleRoom(AsyncWebServerRequest *request);
  void handleShade(AsyncWebServerRequest *request);
  void handleGroup(AsyncWebServerRequest *request);
  void handleSchedule(AsyncWebServerRequest *request);
  void handleSaveSchedule(AsyncWebServerRequest *request);
  void registerRoutes(AsyncWebServer &server);
}
#endif
