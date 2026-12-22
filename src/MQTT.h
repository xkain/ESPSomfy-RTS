// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef MQTT_H
#define MQTT_H
#include <Arduino.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

class MQTTClass {
private:
  const char* makeTopic(const char* topic);
  uint8_t connStep = 0;
  int connFd = -1;
  uint32_t connIp = 0;
  uint32_t connStepStart = 0;
  bool openSocket(uint32_t ip);
  bool finishConnect();
  bool failConnect(int st);
  void abortConnect();

public:
  uint32_t lastConnect = 0;
  // Last mqttClient.state() already logged, so the failure diagnostic is only printed when the
  // reason CHANGES. MQTT_DISCONNECTED (-1) is never returned by state() on a connect failure, so
  // the very first failure is always logged.
  int lastConnState = -1;
  bool suspended = false;
  // Same size as MQTTSettings::clientId: a silently truncated id would give the broker a different
  // name from the one shown in the UI.
  char clientId[65] = {'\0'};
  uint32_t pubIp = 0;
  uint32_t lastUptimePub = 0;

  bool begin();
  bool loop();
  bool end();
  bool connect();
  bool disconnect();
  bool connected();
  bool unpublish(const char *topic);
  bool publish(const char *topic, const char *payload, bool retain = false);
  bool publish(const char *topic, uint8_t val, bool retain = false);
  bool publish(const char *topic, int8_t val, bool retain = false);
  bool publish(const char *topic, uint32_t val, bool retain = false);
  bool publish(const char *topic, uint16_t val, bool retain = false);
  bool publish(const char *topic, bool val, bool retain = false);
  // `absolute`: publish on the topic as is, WITHOUT the root topic prefix. Only for discovery
  // configs, which live in the Home Assistant namespace (see publishDisco/unpublishDisco).
  bool publishBuffer(const char *topic, uint8_t *data, uint16_t len, bool retain = false, bool absolute = false);
  void discoDevice(JsonObject &obj);
  bool publishDisco(const char *topic, JsonObject &obj, bool retain = false);
  // Counterpart of publishDisco(): clears a discovery config on the ABSOLUTE topic, and on its old
  // root-prefixed form to clean up installs that still carry it.
  bool unpublishDisco(const char *topic);
  // Entities of this device: <discoTopic>/<component>/<serverId>/<object>/config, as v2.6.1+ does.
  // Each call also clears the form without serverId (v2.6.0 and older, v3 betas): it carries the
  // same unique_id, and while it stays retained Home Assistant ignores the new entry.
  bool publishEntityDisco(const char *component, const char *object, JsonObject &obj);
  void unpublishEntityDisco(const char *component, const char *object);
  bool subscribe(const char *topic);
  bool unsubscribe(const char *topic);
  static void receive(const char *topic, byte *payload, uint32_t length);
};
#endif
