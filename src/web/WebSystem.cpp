// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <LittleFS.h>
#include <esp_ota_ops.h>
#include <esp_image_format.h>
#if __has_include(<spi_flash_mmap.h>)
#include <spi_flash_mmap.h>   // SPI_FLASH_SEC_SIZE on IDF 5 (C6); IDF 4 already has it
#endif
#include "mbedtls/sha256.h"
#include "mbedtls/version.h"
#include <memory>            // std::make_shared
#include <esp_task_wdt.h>
#include "ConfigSettings.h"
#include "ConfigFile.h"
#include "Utils.h"
#include "SSDP.h"
#include "somfy/Somfy.h"
#include "WResp.h"
#include "Web.h"
#include "MQTT.h"
#include "FwInfo.h"
#include "NetManager.h"
#include "Schedule.h"
#include "Scene.h"
#include "WebCommon.h"
#include "WebChunkedJson.h"
#include "WebSystem.h"
#include "LogTee.h"
#include "SysDiag.h"
#include <esp_core_dump.h>
#include <esp_flash.h>

extern ConfigSettings settings;
extern SSDPClass SSDP;
extern rebootDelay_t rebootDelay;
extern SomfyShadeController somfy;
extern Web webServer;
extern MQTTClass mqtt;
extern NetManager net;
extern ScheduleController schedule;
extern SceneController scenes;

namespace WebSystem {
  // Sub-phases of a group being emitted. A group does NOT fit in one item (WebChunkedJson.h): its
  // header, each linked device and its closing are separate items. Shared by /controller and
  // /discovery.
  enum grp_sub_t : uint8_t {
    GRP_HEAD = 0,   // "{" + group scalars + ,"linkedShades":[
    GRP_SHADES,     // one device reference per item
    GRP_CLOSE       // "]}"
  };

  // Most common abort closing (see abortTail): the current section's array, then the root.
  static const char ABORT_IN_ARRAY[] = "],\"truncated\":true}";

  // --- Chunked /controller serialization (see WebChunkedJson.h) ---
  // The phase order defines the JSON key order the front end consumes.
  enum ctl_phase_t : uint8_t {
    CTL_HEAD = 0,     // "{" + scalars + "transceiver"
    CTL_VERSION,      // ,"version":{...}   -- split from CTL_HEAD so two nested objects do not
                      // share one item buffer
    CTL_ROOMS, CTL_SHADES, CTL_GROUPS, CTL_REPEATERS, CTL_SCHEDULES, CTL_SCENES,
    CTL_LISTENERS,
    CTL_REPEATER_NAMES, // same indexes as `repeaters` (same reps[] snapshot)
    CTL_EPILOGUE,     // "}"
    CTL_DONE
  };

  // Snapshot of valid indexes, taken once when the response opens. The chunked response spans
  // several ACK cycles (tens of ms): without it a device added or removed meanwhile could appear
  // twice or be missing. It also lets the ScheduleController lock be taken per item instead of for
  // a whole network transfer.
  struct ControllerChunkState {
    ChunkedJsonEmitter em;
    uint8_t phase = CTL_HEAD;
    uint8_t idx = 0;
    bool openEmitted = false;
    bool firstItem = true;
    // Frozen at reception: the chunked response outlives `request` (see ShadesChunkState).
    bool secrets = true;
    // Closing to emit if the item being composed is DROPPED on overflow: each case composing an item
    // stores what would remain open without it (see the end of controllerProduceNext()).
    const char *abortTail = "}";
    // Position in the current group, see grp_sub_t.
    uint8_t gsub = GRP_HEAD;
    uint8_t gshade = 0;
    bool gfirstShade = true;
    uint8_t rooms[SOMFY_MAX_ROOMS];       uint8_t nRooms = 0;
    uint8_t shades[SOMFY_MAX_SHADES];     uint8_t nShades = 0;
    uint8_t groups[SOMFY_MAX_GROUPS];     uint8_t nGroups = 0;
    uint8_t reps[SOMFY_MAX_REPEATERS];    uint8_t nReps = 0;
    uint8_t scheds[SOMFY_MAX_SCHEDULES];  uint8_t nScheds = 0;
    uint8_t scns[SOMFY_MAX_SCENES];  uint8_t nScns = 0;
    uint8_t lsts[SOMFY_MAX_LISTENERS];    uint8_t nLsts = 0;
  };

  // Produces a section opening, one item, or a section closing; false when everything is produced.
  // One emission per call is what bounds peak memory to one item.
  static bool controllerProduceNext(ControllerChunkState *st) {
    switch(st->phase) {
      case CTL_HEAD: {
        JsonFormatter *j = st->em.beginItem(false);
        j->beginObject();
        j->addElem("maxRooms", (uint8_t)SOMFY_MAX_ROOMS);
        j->addElem("maxShades", (uint8_t)SOMFY_MAX_SHADES);
        j->addElem("maxGroups", (uint8_t)SOMFY_MAX_GROUPS);
        j->addElem("maxGroupedShades", (uint8_t)SOMFY_MAX_GROUPED_SHADES);
        j->addElem("maxLinkedRemotes", (uint8_t)SOMFY_MAX_LINKED_REMOTES);
        j->addElem("maxRemoteNames", (uint8_t)SOMFY_MAX_REMOTE_NAMES);
        j->addElem("maxListeners", (uint8_t)SOMFY_MAX_LISTENERS);
        j->addElem("maxRepeaters", (uint8_t)SOMFY_MAX_REPEATERS);
        j->addElem("maxSchedules", (uint8_t)SOMFY_MAX_SCHEDULES);
        j->addElem("maxScenes", (uint8_t)SOMFY_MAX_SCENES);
        j->addElem("startingAddress", (uint32_t)somfy.startingAddress);
        j->beginObject("transceiver");
        somfy.transceiver.toJSON(*j);
        j->endObject();
        // Dropped item = not even the root brace was emitted.
        st->abortTail = "{\"truncated\":true}";
        st->phase = CTL_VERSION;
        break;
      }
      case CTL_VERSION: {
        JsonFormatter *j = st->em.beginItem(true);
        j->beginObject("version");
        FwInfo::toJSON(*j);
        j->endObject();
        // Root open and already holding at least one field.
        st->abortTail = ",\"truncated\":true}";
        st->phase = CTL_ROOMS;
        break;
      }
      case CTL_ROOMS:
        if(!st->openEmitted) { st->em.emitRaw(",\"rooms\":["); st->openEmitted = true; return true; }
        if(st->idx < st->nRooms) {
          JsonFormatter *j = st->em.beginItem(!st->firstItem);
          j->beginObject();
          somfy.rooms[st->rooms[st->idx]].toJSON(*j);
          j->endObject();
          st->idx++; st->firstItem = false;
          st->abortTail = ABORT_IN_ARRAY;
          break;
        }
        st->em.emitRaw("]");
        st->phase = CTL_SHADES; st->openEmitted = false; st->firstItem = true; st->idx = 0;
        return true;
      case CTL_SHADES:
        if(!st->openEmitted) { st->em.emitRaw(",\"shades\":["); st->openEmitted = true; return true; }
        if(st->idx < st->nShades) {
          JsonFormatter *j = st->em.beginItem(!st->firstItem);
          j->beginObject();
          somfy.shades[st->shades[st->idx]].toJSON(*j, st->secrets);
          j->endObject();
          st->idx++; st->firstItem = false;
          st->abortTail = ABORT_IN_ARRAY;
          break;
        }
        st->em.emitRaw("]");
        st->phase = CTL_GROUPS; st->openEmitted = false; st->firstItem = true; st->idx = 0;
        return true;
      // Only section whose model element does NOT fit the buffer (~6.9 KB full group, see
      // WebChunkedJson.h): emitted as header, one linked device per item, then closing.
      // Field order stays SomfyGroup::toJSON's: `linkedShades` comes last, so the header can leave
      // the array open across items.
      case CTL_GROUPS: {
        if(!st->openEmitted) { st->em.emitRaw(",\"groups\":["); st->openEmitted = true; return true; }
        if(st->idx >= st->nGroups) {
          st->em.emitRaw("]");
          st->phase = CTL_REPEATERS; st->openEmitted = false; st->firstItem = true; st->idx = 0;
          return true;
        }
        SomfyGroup &group = somfy.groups[st->groups[st->idx]];
        if(st->gsub == GRP_HEAD) {
          JsonFormatter *j = st->em.beginItem(!st->firstItem);
          j->beginObject();
          group.toJSONHead(*j, st->secrets);
          // No endObject()/endArray(): the group object AND its linked devices array stay open
          // until GRP_CLOSE.
          st->em.appendRaw(",\"linkedShades\":[");
          // Dropped header: neither the group object nor its array exist, only `groups` is open,
          // despite the switch to GRP_SHADES below.
          st->abortTail = ABORT_IN_ARRAY;
          st->gsub = GRP_SHADES; st->gshade = 0; st->gfirstShade = true;
          break;
        }
        if(st->gsub == GRP_CLOSE) {
          st->em.emitRaw("]}");
          st->idx++; st->firstItem = false; st->gsub = GRP_HEAD;
          return true;
        }
        // GRP_SHADES: one slot per call. An empty slot or orphan id emits nothing and must
        // `return true` (not `break`), otherwise the truncation check at the end would resend the
        // previous item. Same sentinel filter as SomfyGroup::toJSON.
        if(st->gshade >= SOMFY_MAX_GROUPED_SHADES) { st->gsub = GRP_CLOSE; return true; }
        uint8_t shadeId = group.linkedShades[st->gshade++];
        SomfyShade *shade = (shadeId > 0 && shadeId < 255) ? somfy.getShadeById(shadeId) : nullptr;
        if(!shade) return true;
        JsonFormatter *js = st->em.beginItem(!st->gfirstShade);
        js->beginObject();
        shade->toJSONRef(*js, st->secrets);
        js->endObject();
        st->gfirstShade = false;
        // `linkedShades` + the group object + `groups`.
        st->abortTail = "]}],\"truncated\":true}";
        break;
      }
      case CTL_REPEATERS:
        if(!st->openEmitted) { st->em.emitRaw(",\"repeaters\":["); st->openEmitted = true; return true; }
        if(st->idx < st->nReps) {
          // Scalar items, not objects: see SomfyShadeController::toJSONRepeaters.
          JsonFormatter *j = st->em.beginItem(!st->firstItem);
          j->addElem((uint32_t)somfy.repeaters[st->reps[st->idx]]);
          st->idx++; st->firstItem = false;
          st->abortTail = ABORT_IN_ARRAY;
          break;
        }
        st->em.emitRaw("]");
        st->phase = CTL_SCHEDULES; st->openEmitted = false; st->firstItem = true; st->idx = 0;
        return true;
      case CTL_SCHEDULES:
        if(!st->openEmitted) { st->em.emitRaw(",\"schedules\":["); st->openEmitted = true; return true; }
        if(st->idx < st->nScheds) {
          JsonFormatter *j = st->em.beginItem(!st->firstItem);
          j->beginObject();
          // Lock taken per ITEM, not for the whole collection (unlike
          // ScheduleController::toJSONSchedules): holding it across a network transfer would freeze
          // the schedule routes. Safe thanks to the index snapshot, slots are fixed.
          schedule.lock();
          schedule.schedules[st->scheds[st->idx]].toJSON(*j);
          schedule.unlock();
          j->endObject();
          st->idx++; st->firstItem = false;
          st->abortTail = ABORT_IN_ARRAY;
          break;
        }
        st->em.emitRaw("]");
        st->phase = CTL_SCENES; st->openEmitted = false; st->firstItem = true; st->idx = 0;
        return true;
      case CTL_SCENES:
        if(!st->openEmitted) { st->em.emitRaw(",\"scenes\":["); st->openEmitted = true; return true; }
        if(st->idx < st->nScns) {
          scenes.lock();
          SomfyScene &scene = scenes.scenes[st->scns[st->idx]];
          if(scene.getId() == 255) { scenes.unlock(); st->idx++; return true; }
          JsonFormatter *j = st->em.beginItem(!st->firstItem);
          j->beginObject();
          scene.toJSON(*j);
          j->endObject();
          scenes.unlock();
          st->idx++; st->firstItem = false;
          st->abortTail = ABORT_IN_ARRAY;
          break;
        }
        st->em.emitRaw("]");
        st->phase = CTL_LISTENERS; st->openEmitted = false; st->firstItem = true; st->idx = 0;
        return true;
      case CTL_LISTENERS:
        if(!st->openEmitted) { st->em.emitRaw(",\"listeners\":["); st->openEmitted = true; return true; }
        if(st->idx < st->nLsts) {
          // Removed since the snapshot (compressListeners shifts the list): skip the emptied slot
          // rather than emit an entry without an address.
          if(somfy.listeners[st->lsts[st->idx]].address == 0) { st->idx++; return true; }
          JsonFormatter *j = st->em.beginItem(!st->firstItem);
          j->beginObject();
          somfy.toJSONListener(*j, &somfy.listeners[st->lsts[st->idx]], st->secrets);
          j->endObject();
          st->idx++; st->firstItem = false;
          st->abortTail = ABORT_IN_ARRAY;
          break;
        }
        st->em.emitRaw("]");
        st->phase = CTL_REPEATER_NAMES; st->openEmitted = false; st->firstItem = true; st->idx = 0;
        return true;
      case CTL_REPEATER_NAMES:
        if(!st->openEmitted) { st->em.emitRaw(",\"repeaterNames\":["); st->openEmitted = true; return true; }
        if(st->idx < st->nReps) {
          JsonFormatter *j = st->em.beginItem(!st->firstItem);
          j->addElem(somfy.repeaterNames[st->reps[st->idx]]);
          st->idx++; st->firstItem = false;
          st->abortTail = ABORT_IN_ARRAY;
          break;
        }
        st->em.emitRaw("]");
        st->phase = CTL_EPILOGUE;
        return true;
      case CTL_EPILOGUE:
        st->em.emitRaw("}");
        st->phase = CTL_DONE;
        return true;
      default:
        return false;
    }
    // Paths through beginItem(): check for silent truncation. A truncated item is NOT sent: nothing
    // of it has been copied to the library yet (copy happens after this returns), so it is replaced
    // by the closing of everything still open (abortTail) plus a `truncated` flag. The body stays
    // PARSABLE JSON; sending the truncation as is gave the browser a bare `null`.
    if(!st->em.endItem()) {
      Serial.printf("[CHUNKED] /controller: item truncated in phase %u (%u-byte buffer exceeded), response cut short\n",
        (unsigned)st->phase, (unsigned)CHUNKED_ITEM_BUF);
      st->em.emitRaw(st->abortTail);
      st->phase = CTL_DONE;
    }
    return true;
  }

  void handleController(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, false)) return;
    WebRequestMethodComposite method = request->method();
    settings.printAvailHeap();
    if (method == AsyncHttp::POST || method == AsyncHttp::GET) {
      if(webServer.refuseIfLowMemory(request)) return;
      auto st = std::make_shared<ControllerChunkState>();
      // Remote address and rolling code only at CONFIG level (as /shades). Route access is
      // unchanged; only the secrets require the higher level.
      st->secrets = webServer.checkAuth(request, true);
      // Index snapshot (see ControllerChunkState), same sentinel filters as the toJSON*() methods.
      for(uint8_t i = 0; i < SOMFY_MAX_ROOMS; i++)
        if(somfy.rooms[i].roomId != 0) st->rooms[st->nRooms++] = i;
      for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++)
        if(somfy.shades[i].getShadeId() != 255) st->shades[st->nShades++] = i;
      for(uint8_t i = 0; i < SOMFY_MAX_GROUPS; i++)
        if(somfy.groups[i].getGroupId() != 255) st->groups[st->nGroups++] = i;
      for(uint8_t i = 0; i < SOMFY_MAX_REPEATERS; i++)
        if(somfy.repeaters[i] != 0) st->reps[st->nReps++] = i;
      for(uint8_t i = 0; i < SOMFY_MAX_LISTENERS; i++)
        if(somfy.listeners[i].address != 0) st->lsts[st->nLsts++] = i;
      schedule.lock();
      for(uint8_t i = 0; i < SOMFY_MAX_SCHEDULES; i++)
        if(schedule.schedules[i].getId() != 255) st->scheds[st->nScheds++] = i;
      schedule.unlock();
      scenes.lock();
      for(uint8_t i = 0; i < SOMFY_MAX_SCENES; i++)
        if(scenes.scenes[i].getId() != 255) st->scns[st->nScns++] = i;
      scenes.unlock();

      // State captured by shared_ptr: lives exactly as long as the filler std::function, i.e. the
      // response.
      request->send(request->beginChunkedResponse(_encoding_json,
        [st](uint8_t *buffer, size_t maxLen, size_t index) -> size_t {
          size_t written = 0;
          while(written < maxLen) {
            if(st->em.pending()) {
              written += st->em.flush(buffer + written, maxLen - written);
              continue;
            }
            // Nothing left: returning 0 tells the library the response is over.
            if(!controllerProduceNext(st.get())) {
              // Stack check HERE, not in the handler: serialization runs in this callback, called
              // by the library on ACKs (still async_tcp, but much deeper in its call stack).
              ConfigSettings::reportAsyncTcpStackLow("/controller (chunked serialization)");
              break;
            }
          }
          return written;
        }));
    }
    else {
      request->send(404, _encoding_text, _response_404);
      return;
    }
  }

  // --- Chunked /discovery serialization, same pattern as /controller ---
  enum disc_phase_t : uint8_t {
    DISC_HEAD = 0,   // "{" + scalars + "memory"
    DISC_ROOMS, DISC_SHADES, DISC_GROUPS,
    DISC_EPILOGUE, DISC_DONE
  };
  struct DiscoveryChunkState {
    ChunkedJsonEmitter em;
    uint8_t phase = DISC_HEAD;
    uint8_t idx = 0;
    bool openEmitted = false;
    bool firstItem = true;
    // Captured at reception: net.connType may change before serialization.
    char connType[10] = "Unknown";
    // See ControllerChunkState.
    const char *abortTail = "}";
    uint8_t gsub = GRP_HEAD;
    uint8_t gshade = 0;
    bool gfirstShade = true;
    uint8_t rooms[SOMFY_MAX_ROOMS];   uint8_t nRooms = 0;
    uint8_t shades[SOMFY_MAX_SHADES]; uint8_t nShades = 0;
    uint8_t groups[SOMFY_MAX_GROUPS]; uint8_t nGroups = 0;
  };

  static bool discoveryProduceNext(DiscoveryChunkState *st) {
    switch(st->phase) {
      case DISC_HEAD: {
        JsonFormatter *j = st->em.beginItem(false);
        j->beginObject();
        j->addElem("serverId", settings.serverId);
        j->addElem("version", settings.fwVersion.name);
        j->addElem("model", "ESPSomfyRTS");
        j->addElem("hostname", settings.hostname);
        j->addElem("authType", static_cast<uint8_t>(settings.Security.type));
        j->addElem("permissions", settings.Security.permissions);
        // An older firmware ignores `target` on /groupCommand and sends My: clients must check this
        // flag before using it.
        j->addElem("groupTarget", true);
        j->addElem("freeGroups", true);
        j->addElem("slotsTarget", true);
        j->addElem("homeCommand", true);
        j->addElem("homeName", settings.homeName);
        j->addElem("chipModel", settings.chipModel);
        j->addElem("connType", st->connType);
        j->addElem("checkForUpdate", settings.checkForUpdate);
        j->beginObject("memory");
        // Sampled at SERIALIZATION time, not at request reception.
        j->addElem("max", ESP.getMaxAllocHeap());
        j->addElem("free", ESP.getFreeHeap());
        j->addElem("min", ESP.getMinFreeHeap());
        j->addElem("total", ESP.getHeapSize());
        j->endObject();
        // See CTL_HEAD: the root brace goes with the item.
        st->abortTail = "{\"truncated\":true}";
        st->phase = DISC_ROOMS;
        break;
      }
      case DISC_ROOMS:
        if(!st->openEmitted) { st->em.emitRaw(",\"rooms\":["); st->openEmitted = true; return true; }
        if(st->idx < st->nRooms) {
          JsonFormatter *j = st->em.beginItem(!st->firstItem);
          j->beginObject();
          somfy.rooms[st->rooms[st->idx]].toJSON(*j);
          j->endObject();
          st->idx++; st->firstItem = false;
          st->abortTail = ABORT_IN_ARRAY;
          break;
        }
        st->em.emitRaw("]");
        st->phase = DISC_SHADES; st->openEmitted = false; st->firstItem = true; st->idx = 0;
        return true;
      case DISC_SHADES:
        if(!st->openEmitted) { st->em.emitRaw(",\"shades\":["); st->openEmitted = true; return true; }
        if(st->idx < st->nShades) {
          JsonFormatter *j = st->em.beginItem(!st->firstItem);
          j->beginObject();
          // `secrets = false`: `remoteAddress` and `lastRollingCode` go out as 0 and `linkedRemotes`
          // empty (keys stay, see SomfySerialize.cpp). That pair is enough to forge a valid RTS
          // frame and bypass the PIN; a discovery document does not need it, clients use /shades.
          somfy.shades[st->shades[st->idx]].toJSON(*j, false);
          j->endObject();
          st->idx++; st->firstItem = false;
          st->abortTail = ABORT_IN_ARRAY;
          break;
        }
        st->em.emitRaw("]");
        st->phase = DISC_GROUPS; st->openEmitted = false; st->firstItem = true; st->idx = 0;
        return true;
      // Split into sub-items like CTL_GROUPS.
      case DISC_GROUPS: {
        if(!st->openEmitted) { st->em.emitRaw(",\"groups\":["); st->openEmitted = true; return true; }
        if(st->idx >= st->nGroups) {
          st->em.emitRaw("]");
          st->phase = DISC_EPILOGUE;
          return true;
        }
        SomfyGroup &group = somfy.groups[st->groups[st->idx]];
        if(st->gsub == GRP_HEAD) {
          JsonFormatter *j = st->em.beginItem(!st->firstItem);
          j->beginObject();
          group.toJSONHead(*j, false); // see DISC_SHADES above
          st->em.appendRaw(",\"linkedShades\":[");
          st->abortTail = ABORT_IN_ARRAY; // see CTL_GROUPS
          st->gsub = GRP_SHADES; st->gshade = 0; st->gfirstShade = true;
          break;
        }
        if(st->gsub == GRP_CLOSE) {
          st->em.emitRaw("]}");
          st->idx++; st->firstItem = false; st->gsub = GRP_HEAD;
          return true;
        }
        if(st->gshade >= SOMFY_MAX_GROUPED_SHADES) { st->gsub = GRP_CLOSE; return true; }
        uint8_t shadeId = group.linkedShades[st->gshade++];
        SomfyShade *shade = (shadeId > 0 && shadeId < 255) ? somfy.getShadeById(shadeId) : nullptr;
        if(!shade) return true;
        JsonFormatter *js = st->em.beginItem(!st->gfirstShade);
        js->beginObject();
        shade->toJSONRef(*js, false);
        js->endObject();
        st->gfirstShade = false;
        st->abortTail = "]}],\"truncated\":true}";
        break;
      }
      case DISC_EPILOGUE:
        st->em.emitRaw("}");
        st->phase = DISC_DONE;
        return true;
      default:
        return false;
    }
    // Same safety net as controllerProduceNext().
    if(!st->em.endItem()) {
      Serial.printf("[CHUNKED] /discovery: item truncated in phase %u (%u-byte buffer exceeded), response cut short\n",
        (unsigned)st->phase, (unsigned)CHUNKED_ITEM_BUF);
      st->em.emitRaw(st->abortTail);
      st->phase = DISC_DONE;
    }
    return true;
  }

  void handleDiscovery(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    // Serves the full configuration, so it needs auth: cfg=false, same level as /controller and
    // /shades. Config-only mode still serves it without a key, which is why the address/rolling
    // code pair is also masked (`toJSON(*j, false)` below) whatever the mode.
    if(!webServer.isAuthenticated(request, false)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::POST || method == AsyncHttp::GET) {
      DBG_PRINTLN("Discovery Requested");
      if(webServer.refuseIfLowMemory(request)) return;
      auto st = std::make_shared<DiscoveryChunkState>();
      if(net.connType == conn_types_t::ethernet) strcpy(st->connType, "Ethernet");
      else if(net.connType == conn_types_t::wifi) strcpy(st->connType, "Wifi");
      // Same sentinel filters as the toJSON*() methods (see ControllerChunkState for the snapshot).
      for(uint8_t i = 0; i < SOMFY_MAX_ROOMS; i++)
        if(somfy.rooms[i].roomId != 0) st->rooms[st->nRooms++] = i;
      for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++)
        if(somfy.shades[i].getShadeId() != 255) st->shades[st->nShades++] = i;
      for(uint8_t i = 0; i < SOMFY_MAX_GROUPS; i++)
        if(somfy.groups[i].getGroupId() != 255) st->groups[st->nGroups++] = i;

      request->send(request->beginChunkedResponse(_encoding_json,
        [st](uint8_t *buffer, size_t maxLen, size_t index) -> size_t {
          size_t written = 0;
          while(written < maxLen) {
            if(st->em.pending()) {
              written += st->em.flush(buffer + written, maxLen - written);
              continue;
            }
            if(!discoveryProduceNext(st.get())) {
              ConfigSettings::reportAsyncTcpStackLow("/discovery (chunked serialization)");
              break;
            }
          }
          return written;
        }));
      // Do NOT call request->client()->stop(): send() only queues the response, closing now could
      // truncate it before AsyncTCP has written it.
      net.needsBroadcast = true;
    }
    else
      request->send(500, _encoding_text, "Invalid http method");
  }

  // The File stays open for the whole transfer: a second /backup rewriting /controller.backup under
  // this reader would serve a mix of both files. Counted to refuse it during the download.
  static std::atomic<uint8_t> g_backupReaders{0};
  class BackupFileResponse : public AsyncFileResponse {
    public:
      BackupFileResponse(fs::FS &fs, const String &path, const char *contentType)
        : AsyncFileResponse(fs, path, contentType) { g_backupReaders++; }
      ~BackupFileResponse() { g_backupReaders--; }
  };

  void handleBackup(AsyncWebServerRequest *request, bool attach) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    if(request->hasArg("attach")) attach = toBoolean(request->arg("attach").c_str(), attach);

    DBG_PRINTLN(F("Backup..."));
    // LittleFS writer on async_tcp: takes the lock itself, and gives up if a download or another
    // writer is in progress rather than serve a mixed file.
    if(g_backupReaders > 0 || !fsLockTake()) {
      webServer.sendError(request, 503, "Filesystem busy, please retry.");
      return;
    }
    bool ok = somfy.writeBackup();
    fsLockGive();
    if(!ok || !LittleFS.exists("/controller.backup")) {
      webServer.sendError(request, 500, "Backup could not be written.");
      return;
    }
    AsyncWebServerResponse *response = new BackupFileResponse(LittleFS, "/controller.backup", _encoding_text);
    if(attach) {
      Timestamp ts;
      char * iso = ts.getISOTime();
      for(char *p = iso; *p; p++) {
        if(*p == '.') { *p = '\0'; break; }
        if(*p == ':') *p = '_';
      }
      String disposition = String("attachment; filename=\"ESPSomfyRTS ") + iso + ".backup\"";
      response->addHeader("Content-Disposition", disposition.c_str());
      response->addHeader("Access-Control-Expose-Headers", "Content-Disposition");
    }
    request->send(response);
  }

  void handleLog(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    uint32_t first = 0;
    uint32_t end = LogRing::span(&first);
    uint32_t from = first;
    if(request->hasArg("from")) {
      uint32_t asked = strtoul(request->arg("from").c_str(), nullptr, 10);
      if(asked > first && asked <= end) from = asked;
    }
    auto pos = std::make_shared<uint32_t>(from);
    AsyncWebServerResponse *response = request->beginChunkedResponse(_encoding_text,
      [pos, end](uint8_t *buffer, size_t maxLen, size_t index) -> size_t {
        return LogRing::read(pos.get(), end, (char *)buffer, maxLen);
      });
    response->addHeader("Cache-Control", "no-store");
    response->addHeader("X-Log-Start", String(from).c_str());
    response->addHeader("X-Log-End", String(end).c_str());
    response->addHeader("Access-Control-Expose-Headers", "X-Log-Start, X-Log-End");
    request->send(response);
  }

  static void handleCrash(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if(method == AsyncHttp::GET && request->hasParam("raw")) {
      size_t addr = 0, size = 0;
      if(esp_core_dump_image_get(&addr, &size) != ESP_OK) { request->send(404, "text/plain", "No core dump"); return; }
      AsyncWebServerResponse *r = request->beginResponse("application/octet-stream", size, [addr, size](uint8_t *out, size_t maxLen, size_t index) -> size_t {
        size_t n = std::min(std::min(size - index, maxLen), (size_t)1024);
        return esp_flash_read(NULL, out, addr + index, n) == ESP_OK ? n : 0;
      });
      request->send(r);
      return;
    }
    if(method == AsyncHttp::POST || method == AsyncHttp::PUT) SysDiag::eraseCrash();
    char buf[384];
    SysDiag::crashJSON(buf, sizeof(buf));
    request->send(200, "application/json", buf);
  }
  void handleReboot(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::POST || method == AsyncHttp::PUT) {
      DBG_PRINTLN("Rebooting ESP...");
      rebootDelay.rebootTime = millis() + 500;
      rebootDelay.reboot = true;
      request->send(200, "application/json", "{\"status\":\"OK\",\"desc\":\"Successfully started reboot\"}");
    }
    else {
      webServer.sendError(request, 405, "Invalid HTTP Method: ");
    }
  }

  // The firmware never writes itself: an image is installed from install mode (factory partition),
  // which receives it on its own /updateFirmware. Refused if that mode is missing or damaged,
  // otherwise the reboot would land on an empty partition.
  void handleRebootInstall(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    if(request->method() != AsyncHttp::POST && request->method() != AsyncHttp::PUT) { webServer.rejectMethod(request); return; }
    if(!FwInfo::selectInstallMode()) {
      webServer.sendError(request, 409, "Install mode is missing on this device.", "INSTALL_MODE_MISSING");
      return;
    }
    rebootDelay.rebootTime = millis() + 500;
    rebootDelay.reboot = true;
    request->send(200, "application/json", "{\"status\":\"OK\",\"desc\":\"Rebooting into install mode\"}");
  }

  // Replaces install mode from the main firmware, which keeps running during the write: a power cut
  // only damages the install partition and the upload can be retried. The image must carry an
  // install mode id AND this table's marker, otherwise a main firmware or an install mode of
  // another generation would take its place.
  #if MBEDTLS_VERSION_MAJOR >= 3
    #define IN_SHA_STARTS mbedtls_sha256_starts
    #define IN_SHA_UPDATE mbedtls_sha256_update
    #define IN_SHA_FINISH mbedtls_sha256_finish
  #else
    #define IN_SHA_STARTS mbedtls_sha256_starts_ret
    #define IN_SHA_UPDATE mbedtls_sha256_update_ret
    #define IN_SHA_FINISH mbedtls_sha256_finish_ret
  #endif
  // `hex` hex characters required after the pattern: the main firmware contains the bare
  // FW_INSTALL_TAG prefix (it searches for it), only an install mode follows it with its id.
  struct InScan {
    const char *pat; size_t len; size_t hex; size_t matched = 0, tail = 0; bool found = false;
    InScan(const char *p, size_t l, size_t h = 0) : pat(p), len(l), hex(h) {}
    void feed(const uint8_t *d, size_t n) {
      for(size_t i = 0; i < n && !found; i++) {
        if(matched == len) {
          bool isHex = (d[i] >= '0' && d[i] <= '9') || (d[i] >= 'a' && d[i] <= 'f');
          if(isHex && ++tail == hex) found = true;
          else if(!isHex) { matched = d[i] == (uint8_t)pat[0] ? 1 : 0; tail = 0; }
        }
        else if(d[i] == (uint8_t)pat[matched]) { if(++matched == len && hex == 0) found = true; }
        else matched = d[i] == (uint8_t)pat[0] ? 1 : 0;
      }
    }
  };
  std::atomic<bool> installUploading{false};
  struct InstallUpload {
    const esp_partition_t *part = nullptr;
    const char *error = nullptr;
    uint32_t written = 0, erased = 0;
    bool hasDigest = false;
    uint8_t expected[32];
    mbedtls_sha256_context sha;
    InScan tag{FW_INSTALL_TAG, sizeof(FW_INSTALL_TAG) - 1, 12};
    InScan marker{FW_IMAGE_MARKER, sizeof(FW_IMAGE_MARKER) - 1};
  };
  static bool parseSha(const String &hex, uint8_t out[32]) {
    if(hex.length() != 64) return false;
    for(uint8_t i = 0; i < 64; i++) {
      char c = hex[i];
      uint8_t v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 16;
      if(v > 15) return false;
      out[i / 2] = (i & 1) ? (out[i / 2] | v) : (uint8_t)(v << 4);
    }
    return true;
  }
  static void handleUpdateInstallBody(AsyncWebServerRequest *request, const String &, size_t index, uint8_t *data, size_t len, bool final) {
    InstallUpload *st = (InstallUpload *)request->_tempObject;
    if(index == 0) {
      void *mem = malloc(sizeof(InstallUpload));
      if(!mem) return;
      st = new (mem) InstallUpload();
      request->_tempObject = st;
      if(!webServer.checkAuth(request, true)) { st->error = "auth"; return; }
      // The following reboot could come before the 60 s validation of a freshly installed firmware,
      // and the bootloader would fall back to install mode: a firmware receiving an authenticated
      // upload has proven itself.
      esp_ota_mark_app_valid_cancel_rollback();
      st->part = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
      if(!st->part) { st->error = "no install partition"; return; }
      // Refused BEFORE any erase: a main firmware does not fit, and the partition stays intact.
      if(request->contentLength() > st->part->size) { st->error = "size"; return; }
      uint16_t chipId = len >= 16 ? (data[12] | ((uint16_t)data[13] << 8)) : 0xFFFF;
      uint32_t declared = len >= 16 ? 1UL << (20 + (data[3] >> 4)) : 0;
      if(len < 16 || data[0] != 0xE9 || chipId != CONFIG_IDF_FIRMWARE_CHIP_ID || declared > ESP.getFlashChipSize()) { st->error = "header"; return; }
      if(request->hasHeader("X-Firmware-SHA256")) {
        if(!parseSha(request->header("X-Firmware-SHA256"), st->expected)) { st->error = "sha256"; return; }
        st->hasDigest = true;
        mbedtls_sha256_init(&st->sha);
        IN_SHA_STARTS(&st->sha, 0);
      }
      installUploading = true;
      somfy.transceiver.end();
      mqtt.end();
      // Radio and MQTT only come back on reboot, including when the client drops mid-upload.
      request->onDisconnect([]() {
        rebootDelay.rebootTime = millis() + 500;
        rebootDelay.reboot = true;
      });
    }
    if(!st || st->error) {
      if(st && st->part && st->written > 0 && final) esp_partition_erase_range(st->part, 0, SPI_FLASH_SEC_SIZE);
      return;
    }
    if(st->written + len > st->part->size) { st->error = "size"; return; }
    while(st->erased < st->written + len) {
      if(esp_partition_erase_range(st->part, st->erased, SPI_FLASH_SEC_SIZE) != ESP_OK) { st->error = "erase"; return; }
      st->erased += SPI_FLASH_SEC_SIZE;
    }
    if(esp_partition_write(st->part, st->written, data, len) != ESP_OK) { st->error = "write"; return; }
    st->written += len;
    st->tag.feed(data, len);
    st->marker.feed(data, len);
    if(st->hasDigest) IN_SHA_UPDATE(&st->sha, data, len);
    wdtReset();
    if(final) {
      if(!st->tag.found) st->error = "not an install mode";
      else if(!st->marker.found) st->error = "marker";
      else if(st->hasDigest) {
        uint8_t got[32];
        IN_SHA_FINISH(&st->sha, got);
        if(memcmp(got, st->expected, sizeof(got)) != 0) st->error = "sha256";
      }
      if(!st->error) {
        const esp_partition_pos_t pos = {st->part->address, st->part->size};
        esp_image_metadata_t meta;
        if(esp_image_verify(ESP_IMAGE_VERIFY_SILENT, &pos, &meta) != ESP_OK) st->error = "verify";
      }
      // A rejected image must not stay bootable, even if complete: erase its header.
      if(st->error) esp_partition_erase_range(st->part, 0, SPI_FLASH_SEC_SIZE);
      FwInfo::inspectInstall();
    }
  }
  static void handleUpdateInstall(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    InstallUpload *st = (InstallUpload *)request->_tempObject;
    installUploading = false;
    const char *err = !st ? "no upload" : st->error;
    if(err && strcmp(err, "auth") == 0) { free(st); request->_tempObject = nullptr; webServer.isAuthenticated(request, true); return; }
    bool touched = st && st->written > 0;
    if(st && st->hasDigest) mbedtls_sha256_free(&st->sha);
    free(st);
    request->_tempObject = nullptr;
    if(err) {
      char desc[64];
      snprintf(desc, sizeof(desc), "Install mode rejected: %s", err);
      webServer.sendError(request, 400, desc);
    }
    else request->send(200, "application/json", "{\"status\":\"SUCCESS\",\"desc\":\"Install mode updated\"}");
    // Radio and MQTT were stopped on the first packet: restart cleanly, as after an update. A
    // refusal before any write stops nothing and does not reboot.
    if(touched || (err == nullptr)) {
      rebootDelay.rebootTime = millis() + 500;
      rebootDelay.reboot = true;
    }
  }

  // The confirmation word is required: a call without a body (script, integration) erases nothing.
  void handleFactoryReset(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    if(request->method() != AsyncHttp::POST && request->method() != AsyncHttp::PUT) { webServer.rejectMethod(request); return; }
    StaticJsonDocument<64> doc;
    if(!asyncHasBody(request) || deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request))
       || strcmp(doc["confirm"] | "", "factory") != 0) {
      webServer.sendError(request, 400, "Confirmation missing");
      return;
    }
    if(fsLocked) { webServer.sendError(request, 409, "File system busy"); return; }
    rebootDelay.wipe = (doc["keepNetwork"] | false) ? 1 : 2;
    rebootDelay.rebootTime = millis() + 500;
    rebootDelay.reboot = true;
    request->send(200, "application/json", "{\"status\":\"OK\"}");
  }

  // Upload state in request->_tempObject (freed by ~AsyncWebServerRequest), not a global flag, so
  // two concurrent uploads do not share one boolean.
  // `rejected`: set when the filesystem was busy or auth failed at upload start; nothing is written
  // and the handler falls back to "Upload failed".
  // `writeFailed`: EVERY LittleFS write result must be kept, otherwise a short or refused write
  // (full partition, bad sector, lost handle) would truncate the file unnoticed.
  struct UploadState { bool success = false; bool rejected = false; bool writeFailed = false; };


  static void handleRestore(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    UploadState *state = (UploadState *)request->_tempObject;
    if(!state || !state->success) {
      webServer.sendError(request, 500, "Upload failed");
      return;
    }
    // Options validated BEFORE responding: an invalid JSON must not produce a second response.
    restore_options_t opts;
    if(request->hasArg("data")) {
      if(settings.enableDebugLogs) Serial.println(request->arg("data"));
      StaticJsonDocument<256> doc;
      String data = request->arg("data");
      DeserializationError err = deserializeJson(doc, data.begin(), data.length());
      if(err) {
        webServer.handleDeserializationError(request, err);
        return;
      }
      JsonObject obj = doc.as<JsonObject>();
      opts.fromJSON(obj);
    }
    else {
      DBG_PRINTLN("No restore options sent.  Using defaults...");
      opts.shades = true;
    }
    if(somfy.restorePending) {
      webServer.sendError(request, 503, "A restore is already in progress.");
      return;
    }
    // Restore rewrites the whole model: it runs on loopTask (SomfyShadeController::loop), which
    // commits then reboots.
    somfy.requestRestore(opts);
    request->send(200, _encoding_json, "{\"status\":\"Success\",\"desc\":\"Restoring Shade settings\"}");
  }

  static void handleRestoreBody(AsyncWebServerRequest *request, const String &filename, size_t index, uint8_t *data, size_t len, bool final) {
    wdtReset();
    if (index == 0) {
      UploadState *state = (UploadState *)malloc(sizeof(UploadState));
      // This allocation happens while the heap is under pressure (upload in progress): a null
      // dereference would reboot instead of a clean "Upload failed".
      if(!state) return;
      state->success = false;
      state->writeFailed = false;
      // Refused BEFORE any write. This callback runs while the request is parsed, BEFORE the
      // handler's isAuthenticated(): otherwise an unauthenticated POST would set fsLocked and write
      // its whole body to /shades.tmp. checkAuth() because no response can be sent mid-reception;
      // `rejected` makes the handler fail normally, nothing written.
      state->rejected = fsLocked || !webServer.checkAuth(request, true);
      request->_tempObject = state;
      if(state->rejected) return;
      // Chunked LittleFS writer on async_tcp: a concurrent write from loopTask (scheduling, Somfy
      // registry) trips the fatal "lfs_mlist_isopen" assert, so it must take fsLocked itself.
      // Released on the final chunk; onDisconnect() is the safety net for a dropped transfer.
      // fsUploadLockAcquire()/fsUploadLockRelease() rather than writing fsLocked (see WebCommon.h):
      // onDisconnect fires on CONNECTION close, possibly long after this upload.
      // The acquisition is CHECKED: loopTask may have taken the lock since the fsLocked test above.
      // It also opens the file once.
      if(!fsUploadLockAcquire("/shades.tmp")) { state->rejected = true; return; }
      request->onDisconnect([]() { fsUploadLockRelease(); });
      DBG_PRINTF("Restore: %s\n", filename.c_str());
    }
    UploadState *state = (UploadState *)request->_tempObject;
    if(!state || state->rejected) return;
    if(!fsUploadWrite(data, len)) state->writeFailed = true;
    if (final) {
      state->success = !state->writeFailed;
      fsUploadLockRelease();
      // async_tcp stack check on the upload path (multipart parser + chunked LittleFS writes).
      // See CONFIG_ASYNC_TCP_STACK_SIZE in platformio.ini.
      ConfigSettings::reportAsyncTcpStackLow("upload /restore");
    }
  }

  // No `fsLocked` test here: this handler runs AFTER the whole body was received;
  // handleUpdateShadeConfigBody() tests it before writing the first byte.
  static void handleUpdateShadeConfig(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    UploadState *state = (UploadState *)request->_tempObject;
    if(!state || !state->success) {
      // No LittleFS.remove("/shades.tmp") here, unlike /uploadLang with its temp file: this path
      // is shared (/restore uses it, and the /shades.tmp route serves it). Removing it on a failed
      // upload could destroy another operation's work; the next upload truncates it anyway ("w").
      webServer.sendError(request, 500, "Upload failed");
      return;
    }
    // Read back by SomfyShadeController::loop(), not here: the model is only rewritten on
    // loopTask. The verdict on the file therefore goes to the serial log, not this response.
    somfy.requestLoadShadesFile();
    request->send(200, _encoding_json, "{\"status\":\"Success\",\"desc\":\"Shade configuration queued\"}");
  }

  static void handleUpdateShadeConfigBody(AsyncWebServerRequest *request, const String &filename, size_t index, uint8_t *data, size_t len, bool final) {
    wdtReset();
    if (index == 0) {
      UploadState *state = (UploadState *)malloc(sizeof(UploadState));
      if(!state) return;
      state->success = false;
      state->writeFailed = false;
      // Refused BEFORE any write. This callback runs while the request is parsed, BEFORE the
      // handler's isAuthenticated(): otherwise an unauthenticated POST would set fsLocked and write
      // its whole body to /shades.tmp. checkAuth() because no response can be sent mid-reception;
      // `rejected` makes the handler fail normally, nothing written.
      state->rejected = fsLocked || !webServer.checkAuth(request, true);
      request->_tempObject = state;
      if(state->rejected) return;
      // Same FS critical section as handleRestoreBody(). Released on the final chunk, so before
      // the file is read back, which needs the filesystem free.
      if(!fsUploadLockAcquire("/shades.tmp")) { state->rejected = true; return; }
      request->onDisconnect([]() { fsUploadLockRelease(); });
      DBG_PRINTF("Update: shades.cfg\n");
    }
    UploadState *state = (UploadState *)request->_tempObject;
    if(!state || state->rejected) return;
    // These bytes go to a FILE (/shades.tmp): this route flashes nothing.
    if(!fsUploadWrite(data, len)) state->writeFailed = true;
    if (final) {
      state->success = !state->writeFailed;
      fsUploadLockRelease();
    }
  }

  void registerRoutes(AsyncWebServer &server) {
    // SSDP.schema(Print&) needs a Print: AsyncClient is not one, BodyStream is.
    server.on("/upnp.xml", AsyncHttp::ANY, [](AsyncWebServerRequest *request) {
      // Same boundary as /loginContext: version, host and serial go out without a key only for SSDP.
      if(!settings.ssdpBroadcast) { request->send(404, _encoding_text, _response_404); return; }
      BodyStream *stream = new BodyStream("text/xml", 1460);
      SSDP.schema(*stream);
      stream->sendTo(request);
    });
    server.on("/controller", AsyncHttp::ANY, handleController);
    server.on("/backup", AsyncHttp::ANY, [](AsyncWebServerRequest *request) { handleBackup(request, true); });
    // Upload callbacks wrapped in a lambda: their signature does not match the std::function on()
    // expects without this explicit conversion.
    server.on("/restore", AsyncHttp::POST, handleRestore,
      [](AsyncWebServerRequest *request, const String &filename, size_t index, uint8_t *data, size_t len, bool final) { handleRestoreBody(request, filename, index, data, len, final); });
    server.on("/rebootInstall", AsyncHttp::ANY, handleRebootInstall);
    server.on("/updateInstall", AsyncHttp::POST, handleUpdateInstall,
      [](AsyncWebServerRequest *request, const String &filename, size_t index, uint8_t *data, size_t len, bool final) { handleUpdateInstallBody(request, filename, index, data, len, final); });
    server.on("/updateShadeConfig", AsyncHttp::POST, handleUpdateShadeConfig,
      [](AsyncWebServerRequest *request, const String &filename, size_t index, uint8_t *data, size_t len, bool final) { handleUpdateShadeConfigBody(request, filename, index, data, len, final); });
    server.on("/log", AsyncHttp::ANY, handleLog);
    server.on("/crash", AsyncHttp::ANY, handleCrash);
    server.on("/reboot", AsyncHttp::ANY, handleReboot);
    server.on("/factoryReset", AsyncHttp::ANY, handleFactoryReset, nullptr, asyncBodyHandler);
  }
}
