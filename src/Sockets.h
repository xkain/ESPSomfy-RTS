// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <ESPAsyncWebServer.h>
#include "web/WResp.h"
#ifndef sockets_h
#define sockets_h

#define SOCK_MAX_ROOMS 1
#define ROOM_EMIT_FRAME 0

struct room_t {
  // Sized on SOCK_MAX_CLIENTS (platformio.ini) so room membership is never capped below the real
  // connection pool. No inline initializer (a fixed {255,...} would leave the extra bytes at 0 --
  // false "already joined" for client 0): SocketEmitter::begin() clears it with memset(255).
  uint8_t clients[SOCK_MAX_CLIENTS];
  uint8_t activeClients();
  bool isJoined(uint8_t num);
  bool join(uint8_t num);
  bool leave(uint8_t num);
  void clear();
};
// Number of deferred emits that can be in flight at once (see the top of Sockets.cpp). Each slot
// has its OWN composition buffer, hence the static RAM cost (SOCK_DEFER_SLOTS x SOCK_DEFER_BUF).
// Sized on the longest sequential BURST off the main task, not on the task count:
// NetManager::setConnected() (Arduino/WiFi event task) chains up to 4 emits before the main task
// can drain -- "ethernet", then emitSockets(255) with wifiStrength/ethernet + emitHeap. 6 leaves a
// margin plus one concurrent async_tcp emit. Beyond that, events are dropped (counted and logged),
// never waited for.
#define SOCK_DEFER_SLOTS 6
// Buffer of the DIRECT path (g_response, main task). Sized by the largest event of the firmware:
// "remoteFrame" and its pulse array (see Transceiver::emitFrame).
#define SOCK_MAX_RESPONSE 2048
// Buffer of a DEFERRED slot -- much smaller than SOCK_MAX_RESPONSE on purpose: the large events
// (remoteFrame, frequencyScan) are all emitted from the main task, hence on the direct path.
// SomfyShade::emitState (~340 bytes) adds its linked remotes (~1240 bytes for 15) only on the
// direct path, see isDirectEmit. An overflow is not silent: JsonSockEvent sets _overflowed, the
// event is dropped and reported on serial, never corrupted. Costs SOCK_DEFER_SLOTS x SOCK_DEFER_BUF
// of static RAM: 2048 would cost 12 KB and shrink the largest free block.
#define SOCK_DEFER_BUF 768

// Deferred slot states. Written by the composing task, read by the draining main task --
// `volatile` because the COMPOSING -> READY transition is the publication signal between them.
enum sock_defer_state_t : uint8_t { SOCK_SLOT_FREE = 0, SOCK_SLOT_COMPOSING = 1, SOCK_SLOT_READY = 2 };

struct sock_defer_slot_t {
  char buf[SOCK_DEFER_BUF];
  JsonSockEvent json;
  // Owner task while composing: lets endEmit()/endEmitRoom() find the caller's slot without
  // per-task state, each task composing only one at a time.
  void *owner = nullptr;
  uint8_t num = 255;      // target client (255 = broadcast)
  int8_t room = -1;       // >= 0: emit to a room, `num` ignored
  volatile uint8_t state = SOCK_SLOT_FREE;
};

class SocketEmitter {
  protected:
    // Drains the ready slots. Called only from loop(), on the main task: the only task that talks
    // to sockWs.
    void drainDeferred();
  public:
    JsonSockEvent json;
    room_t rooms[SOCK_MAX_ROOMS];
    uint8_t activeClients(uint8_t room);
    // Pool slots ACTUALLY in use, regardless of the room membership counted by activeClients() --
    // a client that has not sent "join:0" yet, or a zombie session waiting for the heartbeat to
    // expire, holds a slot without being in any room. This is the number to compare with
    // SOCK_MAX_CLIENTS (see DiagConn.h).
    uint8_t connectedClients();
    void initClients();
    // Marks a device state to be sent to every client, from any task. loop() sends the latest state
    // once the client's queue has room: changes made meanwhile are merged, the last one always goes.
    void queueShadeState(uint8_t index);
    void sendShadeStates();
    void begin();
    void openListener();
    void loop();
    void end();
    void disconnect();
    // True when beginEmit() composes into SOCK_MAX_RESPONSE rather than a SOCK_DEFER_BUF.
    bool isDirectEmit();
    JsonSockEvent * beginEmit(const char *evt);
    void endEmit(uint8_t num = 255);
    void endEmitRoom(uint8_t num);
    static void wsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len);
};
#endif
