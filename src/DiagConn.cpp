// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_task_wdt.h>
#include "Utils.h"   // wdtReset()
#include "lwip/priv/tcp_priv.h"
#include "lwip/priv/tcpip_priv.h"
#include "ConfigSettings.h"
#include "Sockets.h"
#include "DiagConn.h"

extern ConfigSettings settings;
extern SocketEmitter sockEmit;

// 80 = UI, 8081 = REST API (second AsyncWebServer), 8080 = WebSocket (Sockets.cpp). An open UI
// tab uses several of them, a total SOCK_MAX_CLIENTS does not show.
const uint16_t DiagConn::ports[DIAGCONN_PORTS] = {80, 8081, 8080};

// 1 s: fine enough to catch the connection burst of a page load (1-3 s), coarse enough for the
// round trip to the tcpip task to stay negligible.
#define DIAGCONN_TICK_MS 1000
// Minimum gap between "change" lines: during a page load the census changes on every packet.
#define DIAGCONN_MIN_GAP_MS 500
// Heartbeat so a stable plateau still leaves a timestamped baseline in the log.
#define DIAGCONN_HEARTBEAT_MS 30000
// Counting stops beyond this: the goal is to tell "one machine with four tabs" from "four
// machines", not to inventory the network.
#define DIAGCONN_MAX_PEERS 8

typedef struct {
  struct tcpip_api_call_data call;
  conn_census_t *out;
} census_call_t;

// Runs ON the tcpip task (see DiagConn.h): the only safe way to walk these lists without lwIP core
// locking. Counts only.
static err_t diagCensusApi(struct tcpip_api_call_data *msg) {
  census_call_t *c = (census_call_t *)msg;
  conn_census_t *out = c->out;
  ip_addr_t seen[DIAGCONN_MAX_PEERS];
  for(struct tcp_pcb *pcb = tcp_active_pcbs; pcb != NULL; pcb = pcb->next) {
    out->activeTotal++;
    int8_t idx = -1;
    for(uint8_t i = 0; i < DIAGCONN_PORTS; i++)
      if(pcb->local_port == DiagConn::ports[i]) { idx = (int8_t)i; break; }
    if(idx < 0) {
      // Unwatched local port = our OUTGOING connections, counted because they cost memory too.
      if(pcb->state == ESTABLISHED) out->otherPort++;
    }
    else if(pcb->state == ESTABLISHED) out->est[idx]++;
    else out->transit[idx]++;
    if(out->peers < DIAGCONN_MAX_PEERS) {
      bool known = false;
      for(uint8_t i = 0; i < out->peers; i++)
        if(ip_addr_cmp(&seen[i], &pcb->remote_ip)) { known = true; break; }
      if(!known) { seen[out->peers] = pcb->remote_ip; out->peers++; }
    }
  }
  // A separate lwIP list, not a state of tcp_active_pcbs. Since ESPAsyncWebServer closes after
  // each response, it tracks the number of requests served and lingers 2*MSL after the page loads.
  for(struct tcp_pcb *pcb = tcp_tw_pcbs; pcb != NULL; pcb = pcb->next) out->timeWait++;
  return ERR_OK;
}

bool DiagConn::snapshot(conn_census_t *census) {
  memset(census, 0, sizeof(conn_census_t));
  // Network stack not up: no tcpip task to answer tcpip_api_call().
  if(xTaskGetHandle("tiT") == NULL) return false;
  census_call_t msg;
  msg.out = census;
  // Watchdog reset on both sides: tcpip_api_call() waits on a semaphore with no timeout. The wait
  // is microseconds in practice but not bounded by construction.
  wdtReset();
  err_t err = tcpip_api_call(diagCensusApi, (struct tcpip_api_call_data *)&msg);
  wdtReset();
  if(err != ERR_OK) return false;
  census->wsClients = sockEmit.connectedClients();
  census->valid = true;
  return true;
}

// Peaks since boot or the last resetPeaks(). A client's cost shows at the WORST instant of a page
// load (when the largest free block bottoms out), not at rest when everything is closed.
static uint16_t s_peakEst = 0;
static uint16_t s_peakActive = 0;
static uint16_t s_peakTimeWait = 0;
static uint32_t s_peakAt = 0;
static uint32_t s_minLargest = 0xFFFFFFFF;
static uint32_t s_minLargestAt = 0;
static uint32_t s_maxAllocBlocks = 0;

void DiagConn::resetPeaks() {
  s_peakEst = 0;
  s_peakActive = 0;
  s_peakTimeWait = 0;
  s_peakAt = 0;
  s_minLargest = 0xFFFFFFFF;
  s_minLargestAt = 0;
  s_maxAllocBlocks = 0;
  Serial.printf("[CONN] peaks reset at t=%lums\n", (unsigned long)millis());
}

static uint16_t censusEstTotal(const conn_census_t *c) {
  uint16_t total = 0;
  for(uint8_t i = 0; i < DIAGCONN_PORTS; i++) total = (uint16_t)(total + c->est[i]);
  return total;
}

static void printCensus(const char *label, const conn_census_t *c) {
  Serial.printf("[CONN] %s t=%lums ws=%u |", label, (unsigned long)millis(), (unsigned)c->wsClients);
  for(uint8_t i = 0; i < DIAGCONN_PORTS; i++)
    Serial.printf(" :%u=%u+%u", (unsigned)DiagConn::ports[i], (unsigned)c->est[i], (unsigned)c->transit[i]);
  Serial.printf(" | outgoing=%u TW=%u active=%u peers=%u\n",
    (unsigned)c->otherPort, (unsigned)c->timeWait, (unsigned)c->activeTotal, (unsigned)c->peers);
}

// Heap read here on the main task, not inside the census: the two are not simultaneous. Both lines
// carry the same timestamp, enough to pair them.
static void printHeapLine(const char *label) {
  multi_heap_info_t info;
  heap_caps_get_info(&info, MALLOC_CAP_8BIT);
  if(info.largest_free_block < s_minLargest) {
    s_minLargest = info.largest_free_block;
    s_minLargestAt = millis();
  }
  if(info.allocated_blocks > s_maxAllocBlocks) s_maxAllocBlocks = info.allocated_blocks;
  Serial.printf("[CONN] %s heap: largest=%u free=%u alloc_blocks=%u free_blocks=%u\n",
    label, (unsigned)info.largest_free_block, (unsigned)info.total_free_bytes,
    (unsigned)info.allocated_blocks, (unsigned)info.free_blocks);
}

void DiagConn::report(const char *label) {
  conn_census_t c;
  if(!DiagConn::snapshot(&c)) {
    Serial.printf("[CONN] %s: network stack not started, nothing to report\n", label);
    return;
  }
  printCensus(label, &c);
  printHeapLine(label);
  Serial.printf("[CONN] %s peaks: established_max=%u active_max=%u TW_max=%u (at t=%lums) -- largest_min=%u (at t=%lums) alloc_blocks_max=%u\n",
    label, (unsigned)s_peakEst, (unsigned)s_peakActive, (unsigned)s_peakTimeWait,
    (unsigned long)s_peakAt, (unsigned)(s_minLargest == 0xFFFFFFFF ? 0 : s_minLargest),
    (unsigned long)s_minLargestAt, (unsigned)s_maxAllocBlocks);
}

// Serial rather than an HTTP route: a route would add a connection and skew the measurement.
static void handleSerialCommands() {
  while(Serial.available()) {
    int ch = Serial.read();
    switch(ch) {
      case 'm':
        DiagConn::report("MARK");
        break;
      case 'M':
        DiagConn::report("MARK+DUMP");
        // ~140 lines; gated by enableDebugLogs inside.
        ConfigSettings::dumpHeapBlocks("step mark");
        break;
      case 'r':
        DiagConn::resetPeaks();
        break;
      default:
        break;
    }
  }
}

void DiagConn::loop() {
  handleSerialCommands();
  if(!settings.enableDebugLogs) return;
  static uint32_t lastTick = 0;
  static uint32_t lastPrint = 0;
  static uint16_t lastEstTotal = 0xFFFF;
  static uint8_t lastWs = 0xFF;
  if((uint32_t)(millis() - lastTick) < DIAGCONN_TICK_MS) return;
  lastTick = millis();
  conn_census_t c;
  if(!DiagConn::snapshot(&c)) return;
  uint16_t estTotal = censusEstTotal(&c);
  if(estTotal > s_peakEst || c.activeTotal > s_peakActive) {
    if(estTotal > s_peakEst) s_peakEst = estTotal;
    if(c.activeTotal > s_peakActive) s_peakActive = c.activeTotal;
    s_peakAt = millis();
  }
  if(c.timeWait > s_peakTimeWait) s_peakTimeWait = c.timeWait;
  // Tracked on EVERY tick, not only when printing: the minimum falls during the opening burst,
  // which a printed sample can miss.
  multi_heap_info_t info;
  heap_caps_get_info(&info, MALLOC_CAP_8BIT);
  if(info.largest_free_block < s_minLargest) {
    s_minLargest = info.largest_free_block;
    s_minLargestAt = millis();
  }
  if(info.allocated_blocks > s_maxAllocBlocks) s_maxAllocBlocks = info.allocated_blocks;
  bool changed = (estTotal != lastEstTotal) || (c.wsClients != lastWs);
  bool heartbeat = (uint32_t)(millis() - lastPrint) >= DIAGCONN_HEARTBEAT_MS;
  if(!heartbeat && (!changed || (uint32_t)(millis() - lastPrint) < DIAGCONN_MIN_GAP_MS)) return;
  lastEstTotal = estTotal;
  lastWs = c.wsClients;
  lastPrint = millis();
  printCensus(changed ? "change" : "heartbeat", &c);
  printHeapLine(changed ? "change" : "heartbeat");
}
