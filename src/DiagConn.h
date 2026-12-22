// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef diagconn_h
#define diagconn_h
#include <Arduino.h>

// Counts the TCP connections actually open by reading the lwIP PCB lists rather than counting in
// handlers, which would miss speculative browser connections and the TIME_WAIT left by every
// response (ESPAsyncWebServer closes after EACH response).
//
// SAFETY: tcp_active_pcbs/tcp_tw_pcbs belong to the tcpip task, which mutates them WITHOUT a lock
// (CONFIG_LWIP_TCPIP_CORE_LOCKING is off on this core). Walking them from loopTask would read a
// linked list mid-mutation, so the walk runs ON the tcpip task via tcpip_api_call(), as AsyncTCP does.
#define DIAGCONN_PORTS 3

struct conn_census_t {
  // Indexed like DiagConn::ports[].
  uint16_t est[DIAGCONN_PORTS];
  uint16_t transit[DIAGCONN_PORTS];  // SYN_RCVD or closing (FIN_WAIT/CLOSING/LAST_ACK/CLOSE_WAIT)
  uint16_t otherPort;                // established on an unwatched port (outgoing: MQTT, NTP...)
  uint16_t timeWait;                 // tcp_tw_pcbs list: lingers 2*MSL after each response
  uint16_t activeTotal;              // length of tcp_active_pcbs, all ports and states
  uint8_t peers;                     // distinct remote IPs among active PCBs (~= number of machines)
  uint8_t wsClients;                 // used WebSocket pool slots
  bool valid;                        // false = network stack not started yet
};

namespace DiagConn {
  extern const uint16_t ports[DIAGCONN_PORTS];
  // Blocks until the tcpip task has handled the call (a few hundred microseconds in practice):
  // call from the main task only.
  bool snapshot(conn_census_t *census);
  // Prints connections, heap, and peaks since the last resetPeaks().
  void report(const char *label);
  void resetPeaks();
  // Also handles the measurement commands received on the serial link.
  void loop();
}
#endif
