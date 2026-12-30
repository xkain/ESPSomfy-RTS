// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <Arduino.h>
#include <ArduinoJson.h>
#include <esp_task_wdt.h>
#include "Utils.h"   // wdtReset()
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "Sockets.h"
#include "ConfigSettings.h"
#include "somfy/Somfy.h"
#include "NetManager.h"
#include "FwInfo.h"
// createAPIToken(): the WebSocket handshake auth reuses the exact token computation of the HTTP
// routes.
#include "web/Web.h"

extern ConfigSettings settings;
extern NetManager net;
extern SomfyShadeController somfy;
extern SocketEmitter sockEmit;
extern Web webServer;


static AsyncWebServer wsHttp(8080);
static AsyncWebSocket sockWs("/");
// Slot 0..SOCK_MAX_CLIENTS-1 -> AsyncWebSocket id (0 = free): the rest of the firmware addresses
// clients by slot.
static volatile uint32_t g_slotId[SOCK_MAX_CLIENTS];
static uint8_t g_initStep[SOCK_MAX_CLIENTS];
// Device states waiting for each client, one bit per index in somfy.shades. Written from any task
// under g_deferMux.
static_assert(SOMFY_MAX_SHADES <= 32, "g_shadeDirty holds one bit per device");
static volatile uint32_t g_shadeDirty[SOCK_MAX_CLIENTS];
static uint8_t g_shadeNext[SOCK_MAX_CLIENTS];   // where the next pass starts, main task only

static char g_response[SOCK_MAX_RESPONSE];

// --- Deferred emit off the main task ---
//
// async_tcp emits too (a /shadeCommand calls moveToTarget(), which emits; same for
// addShade/addRoom) while the main task composes into g_response under g_sockMutex: waiting for
// the lock there would pile every lwIP event meanwhile as an individual malloc() in _async_queue.
//
// Only the main task talks to sockWs. Any emit from another task (async_tcp, Arduino/WiFi event
// task via NetManager::setConnected()) is composed in a dedicated slot -- its OWN buffer, nothing
// shared with g_response -- then published and sent by drainDeferred() on the next loop pass.
// Non-main tasks never take g_sockMutex and never do network I/O: their time in beginEmit()/
// endEmit() is bounded to a few microseconds whatever the clients' state.
//
static sock_defer_slot_t g_deferSlots[SOCK_DEFER_SLOTS];

// Fallback when all slots are busy: the caller gets an object that accepts writes and keeps none
// (see JsonSockEvent::beginDiscard). Shared between tasks without a lock, which is safe because in
// sink mode _safecat() returns BEFORE any write: the object is never read or emitted.
static JsonSockEvent g_discardSink;
static uint32_t g_droppedEmits = 0;

// Task allowed to talk to sockWs, captured in begin() (called from setup() via NetManager::setup(),
// so the main task). Everything else goes through the deferred queue.
static TaskHandle_t g_emitTask = nullptr;
static inline bool onEmitTask() { return xTaskGetCurrentTaskHandle() == g_emitTask; }

// Guards the SHORT critical sections of this file (deferred slot allocation, client auth masks):
// a few instructions, never I/O -- not to be confused with g_sockMutex, which covers sockWs and
// g_response on the main task.
static portMUX_TYPE g_deferMux = portMUX_INITIALIZER_UNLOCKED;

// --- WebSocket client authentication ---
//
// Without it, a connection gets initClients() -> somfy.emitState(num), the full state of every
// device including `remoteAddress`, and "join:0" (ROOM_EMIT_FRAME) streams EVERY received RF frame
// decoded with address and rolling code: the HTTP auth model would be bypassed, even with full
// security enabled.
//
// SAME DECISION AS /controller AND /shades (checkAuth with cfg=false), no stricter: those routes
// already expose the same fields. In "config only" mode and with security disabled, the socket
// stays open, like /shades.
//
// THE TOKEN COMES IN THE HANDSHAKE URL ("/?apikey=<token>"): the browser WebSocket API accepts no
// custom header. The token already travels in clear in an HTTP header on every UI request, so the
// URL does not change the threat model. A refused client gets a 401 and never holds a slot.
// Third-party non-browser clients must add "?apikey=<token>" to their socket URL when full security
// is enabled.
//
// volatile + critical section on read-modify-write: both masks are written by async_tcp
// (connection, sockRevokeAllClients() from an HTTP handler) AND by the main task (disconnect,
// loop). g_deferMux is reused: same kind of section (a few instructions, never I/O).
static volatile uint16_t g_authedClients = 0;      // bit per slot: handshake accepted
static volatile uint16_t g_pendingDisconnect = 0;  // bit per slot: session revoked, to close

bool sockClientAuthorized(uint8_t num) {
  if(num >= SOCK_MAX_CLIENTS) return false;
  return (g_authedClients & (1u << num)) != 0;
}

void sockRevokeAllClients() {
  portENTER_CRITICAL(&g_deferMux);
  g_pendingDisconnect |= g_authedClients;
  g_authedClients = 0;
  portEXIT_CRITICAL(&g_deferMux);
}

static AsyncWebSocketClient *sockClient(uint8_t num) {
  if(num >= SOCK_MAX_CLIENTS) return nullptr;
  uint32_t id = g_slotId[num];
  return id ? sockWs.client(id) : nullptr;
}

static int8_t sockSlotOf(uint32_t id) {
  for(uint8_t i = 0; i < SOCK_MAX_CLIENTS; i++)
    if(g_slotId[i] == id) return i;
  return -1;
}

// Same deterministic computation as Web::checkAuth() (HMAC secret+IP+credentials), so no session
// to store. Runs on async_tcp, before the WebSocket upgrade.
static bool sockHandshakeAuthorized(AsyncWebServerRequest *request) {
  if(sockEmit.connectedClients() >= SOCK_MAX_CLIENTS) return false;
  // Security disabled, or "config only" mode (the socket carries state/control, not configuration):
  // nothing to check -- see Web::checkAuth(request, false).
  if(settings.Security.type == security_types::None) return true;
  if((settings.Security.permissions & static_cast<uint8_t>(security_permissions::ConfigOnly)) == 0x01) return true;
  const AsyncWebParameter *key = request->getParam("apikey");
  if(!key) return false;
  char expected[65];
  memset(expected, 0x00, sizeof(expected));
  // Computation failure and empty token refused explicitly, as in Web::checkAuth(): an empty
  // "?apikey=" would match an `expected` left empty by an allocation failure.
  if(!webServer.createAPIToken(request->client()->remoteIP(), expected)) return false;
  if(expected[0] == '\0') return false;
  return secureEquals(key->value().c_str(), expected);
}

void sockSendFrame(uint8_t num, const char *payload) {
  size_t len = payload ? strlen(payload) : 0;
  if(len == 0) return;
  // One buffer shared by all recipients; it lives as long as a send queue holds it.
  AsyncWebSocketSharedBuffer buf;
  for(uint8_t i = 0; i < SOCK_MAX_CLIENTS; i++) {
    if(num != 255 && i != num) continue;
    if(!sockClientAuthorized(i)) continue;
    AsyncWebSocketClient *c = sockClient(i);
    if(!c) continue;
    if(!buf) buf = std::make_shared<std::vector<uint8_t>>((const uint8_t *)payload, (const uint8_t *)payload + len);
    c->text(buf);
  }
}

static sock_defer_slot_t *acquireDeferSlot() {
  sock_defer_slot_t *slot = nullptr;
  portENTER_CRITICAL(&g_deferMux);
  for(uint8_t i = 0; i < SOCK_DEFER_SLOTS; i++) {
    if(g_deferSlots[i].state == SOCK_SLOT_FREE) {
      g_deferSlots[i].state = SOCK_SLOT_COMPOSING;
      g_deferSlots[i].owner = (void *)xTaskGetCurrentTaskHandle();
      slot = &g_deferSlots[i];
      break;
    }
  }
  portEXIT_CRITICAL(&g_deferMux);
  return slot;
}

// Finds the slot the current task is composing. No per-task state: a task never has more than one
// deferred composition in progress (beginEmit -> endEmit is linear, never nested off the main task).
static sock_defer_slot_t *currentDeferSlot() {
  void *self = (void *)xTaskGetCurrentTaskHandle();
  for(uint8_t i = 0; i < SOCK_DEFER_SLOTS; i++) {
    if(g_deferSlots[i].state == SOCK_SLOT_COMPOSING && g_deferSlots[i].owner == self)
      return &g_deferSlots[i];
  }
  return nullptr;
}

// Guards sockWs / g_response / SocketEmitter::json: web handlers run on async_tcp while loop()
// (RF, scheduling) runs on the main task. Recursive because loop() -> initClients() ->
// emitState()/emitSockets() call beginEmit()/endEmit() again from the SAME task. Taken in
// beginEmit() and given back in endEmit()/endEmitRoom(), so held across the caller while it
// composes: every beginEmit() must be matched by an endEmit()/endEmitRoom() on ALL paths.
static SemaphoreHandle_t g_sockMutex = xSemaphoreCreateRecursiveMutex();

bool room_t::isJoined(uint8_t num) {
  for(uint8_t i = 0; i < sizeof(this->clients); i++) { 
    if(this->clients[i] == num) return true; 
  } 
  return false; 
}
bool room_t::join(uint8_t num) {
  if(this->isJoined(num)) return true; 
  for(uint8_t i = 0; i < sizeof(this->clients); i++) { 
    if(this->clients[i] == 255) { 
      this->clients[i] = num; 
      return true; 
    } 
  }
  return false;  
}
bool room_t::leave(uint8_t num) { 
  if(!this->isJoined(num)) return false; 
  for(uint8_t i = 0; i < sizeof(this->clients); i++) { 
    if(this->clients[i] == num) this->clients[i] = 255; 
  } 
  return true;
}
void room_t::clear() {
  memset(this->clients, 255, sizeof(this->clients));
}
uint8_t room_t::activeClients() {
  uint8_t n = 0;
  for(uint8_t i = 0; i < sizeof(this->clients); i++) {
    if(this->clients[i] != 255) n++;
  }
  return n;
}
/*********************************************************************
 * SocketEmitter class members
 ********************************************************************/
void SocketEmitter::openListener() { wsHttp.begin(); }
void SocketEmitter::begin() {
  for(uint8_t i = 0; i < SOCK_MAX_ROOMS; i++) this->rooms[i].clear();
  // Captures the task owning sockWs: begin() is called from setup(), so on the main task. Any emit
  // from elsewhere is deferred (see the top of this file).
  g_emitTask = xTaskGetCurrentTaskHandle();
  sockWs.onEvent(this->wsEvent);
  sockWs.handleHandshake(sockHandshakeAuthorized);
  wsHttp.addHandler(&sockWs);
  Serial.println("Socket Server Started...");
}
void SocketEmitter::loop() {
  // Required guard: also reached from NetManager::setConnected(), which runs on the Arduino/WiFi
  // event task. The main task drains on every pass.
  if(!onEmitTask()) return;
  xSemaphoreTakeRecursive(g_sockMutex, portMAX_DELAY);
  if(g_pendingDisconnect) {
    portENTER_CRITICAL(&g_deferMux);
    uint16_t pending = g_pendingDisconnect;
    g_pendingDisconnect = 0;
    portEXIT_CRITICAL(&g_deferMux);
    for(uint8_t i = 0; i < SOCK_MAX_CLIENTS; i++) {
      if((pending & (1u << i)) == 0) continue;
      AsyncWebSocketClient *c = sockClient(i);
      if(!c) continue;
      Serial.printf("Socket [%u]: session revoked, disconnecting\n", i);
      c->close();
    }
  }
  this->initClients();
  this->drainDeferred();
  this->sendShadeStates();
  // Frees departed clients; WS_EVT_DISCONNECT fires here, so on the main task.
  sockWs.cleanupClients(255);
  xSemaphoreGiveRecursive(g_sockMutex);
}
bool SocketEmitter::isDirectEmit() { return onEmitTask(); }
JsonSockEvent *SocketEmitter::beginEmit(const char *evt) {
  // Off the main task: compose in a dedicated slot, no lock and no I/O (see the top of this file).
  if(!onEmitTask()) {
    sock_defer_slot_t *slot = acquireDeferSlot();
    if(!slot) {
      // All slots busy: the event is dropped rather than waited for (waiting would bring back the
      // blocking this mechanism removes). Acceptable: these are states a later emit refreshes, or
      // event echoes whose loss is cosmetic.
      g_droppedEmits++;
      if((g_droppedEmits % 50) == 1)
        Serial.printf("Deferred socket send dropped (no free slot, total %lu)\n",
          (unsigned long)g_droppedEmits);
      g_discardSink.beginDiscard();
      return &g_discardSink;
    }
    slot->json.beginEvent(evt, slot->buf, sizeof(slot->buf));
    return &slot->json;
  }
  // Given back by endEmit()/endEmitRoom() -- see g_sockMutex.
  xSemaphoreTakeRecursive(g_sockMutex, portMAX_DELAY);
  this->json.beginEvent(evt, g_response, sizeof(g_response));
  return &this->json;
}
void SocketEmitter::endEmit(uint8_t num) {
  if(!onEmitTask()) {
    sock_defer_slot_t *slot = currentDeferSlot();
    // No slot: beginEmit() returned the sink, nothing to publish.
    if(!slot) return;
    slot->json.closeEvent();
    slot->num = num;
    slot->room = -1;
    slot->state = SOCK_SLOT_READY;   // publish: from here on the slot belongs to the drain
    return;
  }
  this->json.endEvent(num);
  xSemaphoreGiveRecursive(g_sockMutex);
}
void SocketEmitter::endEmitRoom(uint8_t room) {
  if(!onEmitTask()) {
    sock_defer_slot_t *slot = currentDeferSlot();
    if(!slot) return;
    slot->json.closeEvent();
    slot->num = 255;
    slot->room = (room < SOCK_MAX_ROOMS) ? (int8_t)room : -1;
    slot->state = SOCK_SLOT_READY;
    return;
  }
  if(room < SOCK_MAX_ROOMS) {
    room_t *r = &this->rooms[room];
    for(uint8_t i = 0; i < sizeof(r->clients); i++) {
      if(r->clients[i] != 255) this->json.endEvent(r->clients[i]);
    }
  }
  xSemaphoreGiveRecursive(g_sockMutex);
}
void SocketEmitter::drainDeferred() {
  // Main task only (called from loop(), under g_sockMutex): the only place where content composed
  // elsewhere reaches sockWs.
  for(uint8_t i = 0; i < SOCK_DEFER_SLOTS; i++) {
    sock_defer_slot_t *slot = &g_deferSlots[i];
    if(slot->state != SOCK_SLOT_READY) continue;
    if(slot->room >= 0 && slot->room < SOCK_MAX_ROOMS) {
      room_t *r = &this->rooms[slot->room];
      for(uint8_t c = 0; c < sizeof(r->clients); c++) {
        if(r->clients[c] != 255) slot->json.sendComposed(r->clients[c]);
      }
    }
    else slot->json.sendComposed(slot->num);
    slot->owner = nullptr;
    slot->state = SOCK_SLOT_FREE;
  }
}
uint8_t SocketEmitter::connectedClients() {
  uint8_t n = 0;
  for(uint8_t i = 0; i < SOCK_MAX_CLIENTS; i++)
    if(g_slotId[i]) n++;
  return n;
}
uint8_t SocketEmitter::activeClients(uint8_t room) {
  if(room < SOCK_MAX_ROOMS) return this->rooms[room].activeClients();
  return 0;
}
// The initial state goes out in small batches: sent at once, it would stay queued until acked
// (~1.5 KB per device with 15 linked remotes) and exceed WS_MAX_QUEUED_MESSAGES, which closes the
// client.
#define SOCK_INIT_QUEUE 4
void SocketEmitter::initClients() {
  for(uint8_t num = 0; num < SOCK_MAX_CLIENTS; num++) {
    while(g_initStep[num]) {
      AsyncWebSocketClient *c = sockClient(num);
      if(!c) { g_initStep[num] = 0; break; }
      if(c->queueLen() >= SOCK_INIT_QUEUE) break;
      uint8_t step = g_initStep[num]++;
      if(step == 1) settings.emitSockets(num);
      else if(step - 2 < SOMFY_MAX_SHADES) {
        SomfyShade *shade = &somfy.shades[step - 2];
        if(shade->getShadeId() != 255) shade->emitState(num);
      }
      else if(step - 2 == SOMFY_MAX_SHADES) FwInfo::emit(num);
      else {
        net.emitSockets(num);
        g_initStep[num] = 0;
      }
      wdtReset();
    }
  }
}
void SocketEmitter::queueShadeState(uint8_t index) {
  if(index >= SOMFY_MAX_SHADES) return;
  portENTER_CRITICAL(&g_deferMux);
  for(uint8_t i = 0; i < SOCK_MAX_CLIENTS; i++)
    if(g_slotId[i]) g_shadeDirty[i] |= (1UL << index);
  portEXIT_CRITICAL(&g_deferMux);
}
// A client takes one message per acknowledgement, about 20 per second for a browser. 15 devices
// moving together change 75 times per second: sent one by one, these states filled the queue and
// the client was closed.
void SocketEmitter::sendShadeStates() {
  for(uint8_t num = 0; num < SOCK_MAX_CLIENTS; num++) {
    if(!g_shadeDirty[num]) continue;
    AsyncWebSocketClient *c = sockClient(num);
    if(!c || !sockClientAuthorized(num)) continue;
    // Round robin, so the last devices are not starved by the first ones.
    for(uint8_t n = 0; n < SOMFY_MAX_SHADES && g_shadeDirty[num]; n++) {
      if(c->queueLen() >= SOCK_INIT_QUEUE) break;
      uint8_t index = g_shadeNext[num];
      g_shadeNext[num] = (index + 1) % SOMFY_MAX_SHADES;
      if(!(g_shadeDirty[num] & (1UL << index))) continue;
      // Cleared before the state is read: a change made meanwhile marks it again.
      portENTER_CRITICAL(&g_deferMux);
      g_shadeDirty[num] &= ~(1UL << index);
      portEXIT_CRITICAL(&g_deferMux);
      SomfyShade *shade = &somfy.shades[index];
      if(shade->getShadeId() != 255) shade->emitState(num);
    }
  }
}
void SocketEmitter::end() {
  xSemaphoreTakeRecursive(g_sockMutex, portMAX_DELAY);
  sockWs.closeAll();
  for(uint8_t i = 0; i < SOCK_MAX_ROOMS; i++)
    this->rooms[i].clear();
  xSemaphoreGiveRecursive(g_sockMutex);
}
void SocketEmitter::disconnect() {
  xSemaphoreTakeRecursive(g_sockMutex, portMAX_DELAY);
  sockWs.closeAll();
  xSemaphoreGiveRecursive(g_sockMutex);
}
void SocketEmitter::wsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  switch(type) {
    case WS_EVT_CONNECT: {
      int8_t num = -1;
      portENTER_CRITICAL(&g_deferMux);
      for(uint8_t i = 0; i < SOCK_MAX_CLIENTS; i++) {
        if(g_slotId[i]) continue;
        g_slotId[i] = client->id();
        g_shadeDirty[i] = 0;
        num = i;
        break;
      }
      portEXIT_CRITICAL(&g_deferMux);
      if(num < 0) { client->close(); break; }
      client->setCloseClientOnQueueFull(true);
      client->keepAlivePeriod(20);
      IPAddress ip = client->remoteIP();
      DBG_PRINTF("Socket [%d] Connected from %d.%d.%d.%d\n", num, ip[0], ip[1], ip[2], ip[3]);
      client->text("Connected");
      portENTER_CRITICAL(&g_deferMux);
      g_authedClients |= (1u << num);
      g_pendingDisconnect &= ~(1u << num);
      g_initStep[num] = 1;
      portEXIT_CRITICAL(&g_deferMux);
      break;
    }
    case WS_EVT_DISCONNECT: {
      int8_t num = sockSlotOf(client->id());
      if(num < 0) break;
      DBG_PRINTF("Socket [%d] Disconnected!\n", num);
      for(uint8_t i = 0; i < SOCK_MAX_ROOMS; i++) sockEmit.rooms[i].leave(num);
      portENTER_CRITICAL(&g_deferMux);
      g_slotId[num] = 0;
      g_initStep[num] = 0;
      g_shadeDirty[num] = 0;
      g_authedClients &= ~(1u << num);
      g_pendingDisconnect &= ~(1u << num);
      portEXIT_CRITICAL(&g_deferMux);
      break;
    }
    case WS_EVT_DATA: {
      AwsFrameInfo *info = (AwsFrameInfo *)arg;
      if(!info->final || info->index != 0 || info->len != len || info->opcode != WS_TEXT) break;
      int8_t num = sockSlotOf(client->id());
      // A revoked slot has no command to give -- especially not "join:0", which opens the raw RF
      // frame stream (address + rolling code).
      if(num < 0 || !sockClientAuthorized(num)) break;
      char msg[16];
      size_t n = len < sizeof(msg) - 1 ? len : sizeof(msg) - 1;
      memcpy(msg, data, n);
      msg[n] = 0x00;
      if(strncmp(msg, "join:", 5) == 0) {
        uint8_t roomNum = atoi(&msg[5]);
        DBG_PRINTF("Client %d joining room %u\n", num, roomNum);
        if(roomNum < SOCK_MAX_ROOMS) sockEmit.rooms[roomNum].join(num);
      }
      else if(strncmp(msg, "leave:", 6) == 0) {
        uint8_t roomNum = atoi(&msg[6]);
        DBG_PRINTF("Client %d leaving room %u\n", num, roomNum);
        if(roomNum < SOCK_MAX_ROOMS) sockEmit.rooms[roomNum].leave(num);
      }
      else if(strcmp(msg, "ping") == 0) client->text("pong");
      break;
    }
    default:
      break;
  }
}
