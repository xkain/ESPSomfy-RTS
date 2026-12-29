// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <esp_task_wdt.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <lwip/dns.h>
#include <lwip/sockets.h>
#include <lwip/tcpip.h>
#include "ConfigSettings.h"
#include "MQTT.h"
#include "somfy/Somfy.h"
#include "somfy/RadioJobs.h"
#include "Schedule.h"
#include "Scene.h"
#include "NetManager.h"
#include "Utils.h"

WiFiClient tcpClient;
PubSubClient mqttClient(tcpClient);

#define MQTT_MAX_RESPONSE 2048
static char g_content[MQTT_MAX_RESPONSE];

#define MQTT_RETRY_MS 10000
#define MQTT_DNS_TIMEOUT_MS 15000
#define MQTT_TCP_TIMEOUT_MS 5000
enum : uint8_t { CONN_IDLE, CONN_DNS, CONN_TCP };

static char s_dnsHost[65];
static volatile uint32_t s_dnsIp = 0;
static volatile uint8_t s_dnsGen = 0;
static volatile int8_t s_dnsState = 0;

static void dnsFound(const char *, const ip_addr_t *addr, void *arg) {
  if((uint8_t)(uintptr_t)arg != s_dnsGen) return;
  if(addr && IP_IS_V4(addr)) {
    s_dnsIp = ip_2_ip4(addr)->addr;
    s_dnsState = 1;
  }
  else s_dnsState = -1;
}
static void dnsStart(void *arg) {
  ip_addr_t addr;
  err_t err = dns_gethostbyname(s_dnsHost, &addr, dnsFound, arg);
  if(err == ERR_OK) dnsFound(nullptr, &addr, arg);
  else if(err != ERR_INPROGRESS) dnsFound(nullptr, nullptr, arg);
}

extern ConfigSettings settings;
extern SomfyShadeController somfy;
extern NetManager net;
extern ScheduleController schedule;
extern SceneController scenes;
extern rebootDelay_t rebootDelay;

// Guards mqttClient / g_content / the static buffer of makeTopic(): web handlers call
// mqtt.publish() (via shade->emitCommand()) from async_tcp while net.loop() -> mqtt.loop() runs on
// the main task. Recursive because connect()/publishDisco() and the numeric publish() overloads
// call each other from the SAME task. Unlike SocketEmitter (lock held across the caller), each
// method here is self-contained: an RAII guard (MqttLockGuard) is enough, early returns included.
static SemaphoreHandle_t g_mqttMutex = xSemaphoreCreateRecursiveMutex();
struct MqttLockGuard {
  MqttLockGuard() { xSemaphoreTakeRecursive(g_mqttMutex, portMAX_DELAY); }
  ~MqttLockGuard() { xSemaphoreGiveRecursive(g_mqttMutex); }
};

const char* MQTTClass::makeTopic(const char* topic) {
  static char top[128];
  // An empty root topic would publish AND SUBSCRIBE at the broker root: `shades/+/target/set`
  // would become a global topic any other broker client could write to drive the devices.
  // MQTTSettings guarantees a non-empty root topic (checked on input, filled on save and load);
  // this is only a safety net for a forgotten write path.
  if(settings.MQTT.rootTopic[0] == '\0') settings.MQTT.ensureRootTopic();
  snprintf(top, sizeof(top), "%s/%s", settings.MQTT.rootTopic, topic);
  return top;
}

bool MQTTClass::begin() { MqttLockGuard lock; this->suspended = false; return true; }
bool MQTTClass::end() { MqttLockGuard lock; this->suspended = true; this->disconnect(); return true; }

bool MQTTClass::loop() {
  MqttLockGuard lock;
  if(settings.MQTT.enabled && !rebootDelay.reboot && !this->suspended && !mqttClient.connected()) {
    wdtReset();
    if(net.connected()) this->connect();
  }
  wdtReset();
  if(settings.MQTT.enabled) mqttClient.loop();
  if(settings.MQTT.enabled && mqttClient.connected()) {
    uint32_t ip = (uint32_t)settings.IP.ip;
    if(ip != this->pubIp) {
      this->publish("ipAddress", settings.IP.ip.toString().c_str(), true);
      this->pubIp = ip;
    }
    if((uint32_t)(millis() - this->lastUptimePub) >= 60000) {
      this->lastUptimePub = millis();
      this->publish("uptime", (uint32_t)(millis() / 1000), true);
    }
  }
  return true;
}

void MQTTClass::receive(const char *topic, byte* payload, uint32_t length) {
  wdtReset();

  if(!topic || !payload) return;
  uint16_t len = strlen(topic);
  // Without this check an empty topic gives `ndx = (uint16_t)(0 - 1)` = 65535 and the scan below
  // reads 64 KB past the broker buffer. A PUBLISH without a topic name is invalid MQTT, but the
  // broker (or whatever impersonates it) can still send one.
  if(len == 0) return;
  uint16_t ndx = len - 1;
  uint8_t slashes = 0;
  while(ndx > 0 && slashes < 4) {
    if(topic[ndx] == '/') slashes++;
    if(slashes < 4) ndx--;
  }

  char entityType[10], entityId[5], command[32], value[11];
  auto extract = [&](char* dest, size_t dlen) {
    while(ndx < len && topic[ndx] == '/') ndx++;
    size_t i = 0;
    while(ndx < len && topic[ndx] != '/' && i < dlen - 1) dest[i++] = topic[ndx++];
    dest[i] = '\0';
  };

  extract(entityType, sizeof(entityType));
  extract(entityId, sizeof(entityId));
  extract(command, sizeof(command));

  size_t vlen = (length < sizeof(value) - 1) ? length : sizeof(value) - 1;
  memcpy(value, payload, vlen);
  value[vlen] = '\0';
  // Not atoi(): it silently returns 0 on anything it cannot parse, so "ON", "open" or an empty
  // payload on `shades/N/target/set` would send the device to position 0 (fully open). strtol()
  // plus a check that the WHOLE string was consumed (trailing whitespace tolerated, some MQTT
  // clients add it): anything that is not an integer is ignored.
  char *endp = nullptr;
  long lval = strtol(value, &endp, 10);
  while(*endp == ' ' || *endp == '\t' || *endp == '\r' || *endp == '\n') endp++;
  if(endp == value || *endp != '\0') return;
  // Per-command bounds are applied below; this clamp only keeps an out-of-range value from
  // overflowing the int conversion.
  int val = (int)constrain(lval, -1000L, 1000L);

  if(strcmp(entityType, "shades") == 0) {
    SomfyShade* shade = somfy.getShadeById(atoi(entityId));
    if (shade) {
      // Explicit clamp per command: the value comes from the network and the downstream setters
      // all assume a validated range.
      if(strcmp(command, "target") == 0) radioJobs.shadeTarget(shade->getShadeId(), shade->transformPosition(constrain(val, 0, 100)));
      else if(strcmp(command, "tiltTarget") == 0) radioJobs.shadeTiltTarget(shade->getShadeId(), shade->transformPosition(constrain(val, 0, 100)));
      else if(strcmp(command, "direction") == 0) {
        radioJobs.shadeCommand(shade->getShadeId(), val < 0 ? somfy_commands::Up : val > 0 ? somfy_commands::Down : somfy_commands::My);
      }
      // 0 only closes from the slots: turning every switch off must not lower an open shutter.
      else if(strcmp(command, "slots") == 0) {
        if(!shade->hasSlots()) return;
        if(val > 0) radioJobs.shadeTarget(shade->getShadeId(), 99.0f);
        else if((int)shade->target == 99) radioJobs.shadeCommand(shade->getShadeId(), somfy_commands::Down);
      }
      // -1 clears the favorite. It never reaches setMyPosition(), which would take it as a position to
      // move to. A favorite without the half being set (no lift on a tilt-only device, no slats) is ignored.
      else if(strcmp(command, "mypos") == 0) {
        if(val == -1) shade->clearMyPosition();
        else if(val >= 0 && shade->tiltType != tilt_types::tiltonly)
          shade->setMyPosition(shade->transformPosition(constrain(val, 0, 100)),
            shade->tiltType == tilt_types::none ? -1 : static_cast<int8_t>(shade->myTiltPos));
      }
      else if(strcmp(command, "myTiltPos") == 0) {
        if(shade->tiltType == tilt_types::none) return;
        if(val == -1) shade->clearMyPosition();
        // No height stored yet: the current one.
        else if(val >= 0) shade->setMyPosition(static_cast<int8_t>(shade->myPos >= 0.0f ? shade->myPos : shade->currentPos),
          shade->transformPosition(constrain(val, 0, 100)));
      }
      else if(strcmp(command, "sunFlag") == 0) radioJobs.shadeCommand(shade->getShadeId(), val > 0 ? somfy_commands::SunFlag : somfy_commands::Flag);
      else if(strcmp(command, "position") == 0) {
        shade->target = shade->currentPos = shade->transformPosition((float)constrain(val, 0, 100));
        shade->emitState();
      }
      else if(strcmp(command, "tiltPosition") == 0) {
        shade->tiltTarget = shade->currentTiltPos = shade->transformPosition((float)constrain(val, 0, 100));
        shade->emitState();
      }
      else if(strcmp(command, "sunny") == 0) radioJobs.shadeSensor(shade->getShadeId(), -1, constrain(val, 0, 1), shade->repeats);
      else if(strcmp(command, "windy") == 0) radioJobs.shadeSensor(shade->getShadeId(), constrain(val, 0, 1), -1, shade->repeats);
    }
  }
  else if(strcmp(entityType, "groups") == 0) {
    SomfyGroup* group = somfy.getGroupById(atoi(entityId));
    if (group) {
      if(strcmp(command, "direction") == 0) {
        if(val == 0) radioJobs.groupStop(group->getGroupId());
        else radioJobs.groupCommand(group->getGroupId(), val < 0 ? somfy_commands::Up : somfy_commands::Down);
      }
      else if(strcmp(command, "target") == 0) radioJobs.groupTarget(group->getGroupId(), (float)constrain(val, 0, 100), -1.0f);
      // `Flag` does p_sunFlag(false) and `SunFlag` does p_sunFlag(true) (SomfyDispatch.cpp), and the
      // device PUBLISHES `sunFlag: 1` when the flag is set (SomfyExpose.cpp): 1 must send SunFlag,
      // otherwise a controller writing back the value it read would toggle the group state.
      else if(strcmp(command, "sunFlag") == 0) radioJobs.groupCommand(group->getGroupId(), val > 0 ? somfy_commands::SunFlag : somfy_commands::Flag);
      else if(strcmp(command, "sunny") == 0) radioJobs.groupSensor(group->getGroupId(), -1, constrain(val, 0, 1), group->repeats);
      else if(strcmp(command, "windy") == 0) radioJobs.groupSensor(group->getGroupId(), constrain(val, 0, 1), -1, group->repeats);
    }
  }
  else if(strcmp(entityType, "scenes") == 0) {
    uint8_t id = (uint8_t)atoi(entityId);
    if(strcmp(command, "apply") == 0 && val > 0) {
      scenes.lock();
      bool found = scenes.getSceneById(id) != nullptr;
      scenes.unlock();
      if(found) radioJobs.sceneApply(id);
    }
  }
  else if(strcmp(entityType, "home") == 0) {
    if(strcmp(command, "direction") == 0) {
      uint8_t roomId = (uint8_t)atoi(entityId);
      radioJobs.homeCommand(val < 0 ? somfy_commands::Up : val > 0 ? somfy_commands::Down : somfy_commands::My, roomId == 0 ? 255 : roomId);
    }
  }
  else if(strcmp(entityType, "schedules") == 0) {
    if(strcmp(command, "enabled") == 0) {
      uint8_t id = (uint8_t)atoi(entityId);
      bool found = false;
      schedule.lock();
      ScheduleRule *rule = schedule.getScheduleById(id);
      if(rule) {
        found = true;
        bool en = (val > 0);
        if(rule->enabled != en) {
          rule->enabled = en;
          rule->lastTriggeredMinuteKey = -1;
          rule->verifyAttemptsLeft = 0;
          schedule.isDirty = true;
        }
      }
      schedule.unlock();
      if(found) schedule.markMqttDirty(id);
    }
  }
  wdtReset();
}

bool MQTTClass::connect() {
  MqttLockGuard lock;
  wdtReset();
  if(mqttClient.connected()) return true;
  if(!settings.MQTT.enabled || this->suspended) {
    this->abortConnect();
    return false;
  }
  if(this->connStep == CONN_IDLE) {
    if(millis() - this->lastConnect < MQTT_RETRY_MS) return false;
    // Set BEFORE the attempt, not only on success: otherwise `lastConnect` stays 0 until a first
    // success, the 10 s guard above blocks nothing, and a new attempt starts on EVERY pass.
    this->lastConnect = this->connStepStart = millis();
    IPAddress ip;
    if(ip.fromString(settings.MQTT.hostname)) return this->openSocket((uint32_t)ip);
    strlcpy(s_dnsHost, settings.MQTT.hostname, sizeof(s_dnsHost));
    s_dnsState = 0;
    s_dnsGen = s_dnsGen + 1;
    if(tcpip_try_callback(dnsStart, (void *)(uintptr_t)s_dnsGen) != ERR_OK) return this->failConnect(MQTT_CONNECT_FAILED);
    this->connStep = CONN_DNS;
    return false;
  }
  if(this->connStep == CONN_DNS) {
    if(s_dnsState > 0) return this->openSocket(s_dnsIp);
    if(s_dnsState < 0 || millis() - this->connStepStart >= MQTT_DNS_TIMEOUT_MS) return this->failConnect(MQTT_CONNECT_FAILED);
    return false;
  }
  fd_set wset;
  FD_ZERO(&wset);
  FD_SET(this->connFd, &wset);
  struct timeval tv = {0, 0};
  int res = lwip_select(this->connFd + 1, nullptr, &wset, nullptr, &tv);
  if(res == 0) {
    if(millis() - this->connStepStart >= MQTT_TCP_TIMEOUT_MS) return this->failConnect(MQTT_CONNECT_FAILED);
    return false;
  }
  int sockErr = 0;
  socklen_t len = sizeof(sockErr);
  if(res < 0 || lwip_getsockopt(this->connFd, SOL_SOCKET, SO_ERROR, &sockErr, &len) < 0 || sockErr != 0)
    return this->failConnect(MQTT_CONNECT_FAILED);
  return this->finishConnect();
}

bool MQTTClass::openSocket(uint32_t ip) {
  this->connIp = ip;
  this->connFd = lwip_socket(AF_INET, SOCK_STREAM, 0);
  if(this->connFd < 0) return this->failConnect(MQTT_CONNECT_FAILED);
  lwip_fcntl(this->connFd, F_SETFL, lwip_fcntl(this->connFd, F_GETFL, 0) | O_NONBLOCK);
  struct sockaddr_in addr = {};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = ip;
  addr.sin_port = htons(settings.MQTT.port);
  if(lwip_connect(this->connFd, (struct sockaddr *)&addr, sizeof(addr)) < 0 && errno != EINPROGRESS)
    return this->failConnect(MQTT_CONNECT_FAILED);
  this->connStep = CONN_TCP;
  this->connStepStart = millis();
  return false;
}

bool MQTTClass::finishConnect() {
  struct timeval tv = {3, 0};
  lwip_setsockopt(this->connFd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
  lwip_setsockopt(this->connFd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
  lwip_fcntl(this->connFd, F_SETFL, lwip_fcntl(this->connFd, F_GETFL, 0) & ~O_NONBLOCK);
  tcpClient = WiFiClient(this->connFd);
  this->connFd = -1;
  this->connStep = CONN_IDLE;

  // The user's client id if set (some brokers key their ACLs on it), else one derived from the MAC:
  // unique per device, so two devices on the same broker never kick each other off.
  if(settings.MQTT.clientId[0] != '\0')
    strlcpy(this->clientId, settings.MQTT.clientId, sizeof(this->clientId));
  else {
    uint64_t mac = ESP.getEfuseMac();
    snprintf(this->clientId, sizeof(this->clientId), "client-%08x%08x", (uint32_t)((mac >> 32) & 0xFFFFFFFF), (uint32_t)(mac & 0xFFFFFFFF));
  }

  mqttClient.setServer(IPAddress(this->connIp), settings.MQTT.port);
  // PubSubClient's default MQTT_SOCKET_TIMEOUT is 15 SECONDS -- exactly the task watchdog panic
  // threshold (WDT_TIMEOUT_SEC). mqttClient.connect() below AND mqttClient.loop() (main task, via
  // NetManager::loop()) wait up to that limit without feeding the watchdog, so a broker that stops
  // answering mid-exchange would reboot the device. 2 s is far above a normal LAN round trip and
  // well below the watchdog. Set here rather than in begin() so every reconnection reapplies it.
  mqttClient.setSocketTimeout(2);
  if(mqttClient.connect(this->clientId, settings.MQTT.username, settings.MQTT.password, makeTopic("status"), 0, true, "offline")) {
    this->publish("status", "online", true);
    this->publish("ipAddress", settings.IP.ip.toString().c_str(), true);
    this->publish("host", settings.hostname, true);
    this->publish("firmware", settings.fwVersion.name, true);
    this->publish("serverId", settings.serverId, true);
    this->publish("mac", net.mac, true);
    this->pubIp = (uint32_t)settings.IP.ip;
    this->publish("uptime", (uint32_t)(millis() / 1000), true);
    this->lastUptimePub = millis();
    somfy.publish();
    schedule.markMqttResync();
    scenes.markMqttResync();

    this->subscribe("shades/+/target/set");
    this->subscribe("shades/+/tiltTarget/set");
    this->subscribe("shades/+/direction/set");
    this->subscribe("shades/+/slots/set");
    this->subscribe("shades/+/mypos/set");
    this->subscribe("shades/+/myTiltPos/set");
    this->subscribe("shades/+/sunFlag/set");
    this->subscribe("shades/+/sunny/set");
    this->subscribe("shades/+/windy/set");
    this->subscribe("shades/+/position/set");
    this->subscribe("shades/+/tiltPosition/set");
    this->subscribe("groups/+/direction/set");
    this->subscribe("groups/+/target/set");
    this->subscribe("groups/+/sunFlag/set");
    this->subscribe("groups/+/sunny/set");
    this->subscribe("groups/+/windy/set");
    this->subscribe("schedules/+/enabled/set");
    this->subscribe("scenes/+/apply/set");
    this->subscribe("home/+/direction/set");

    mqttClient.setCallback(MQTTClass::receive);
    // A successful connection re-arms the diagnostic below, otherwise a later failure with the
    // SAME error would stay silent.
    this->lastConnState = MQTT_CONNECTED;
    return true;
  }
  // DIAGNOSED failure: the core's own socket error ("connect(): socket error on fd 51, errno: 104")
  // names neither host, port nor MQTT reason. mqttClient.state() (PubSubClient.h): -2 = TCP connect
  // failed (wrong host/port, broker down, firewall, or a TLS listener -- this firmware only speaks
  // plain MQTT), -4 = broker accepted but did not answer in time, 4 = bad credentials, 5 = not
  // authorized.
  // Logged once per REASON, not on every attempt (one every 10 s), so the serial log is not flooded.
  return this->failConnect(mqttClient.state());
}

bool MQTTClass::failConnect(int st) {
  this->abortConnect();
  if(st != this->lastConnState) {
    this->lastConnState = st;
    Serial.printf("MQTT: connection to %s:%u failed (state=%d)%s\n",
      settings.MQTT.hostname, (unsigned)settings.MQTT.port, st,
      (st == MQTT_CONNECT_FAILED) ? " -- host/port unreachable or broker expecting TLS (not supported)" :
      (st == MQTT_CONNECTION_TIMEOUT) ? " -- no answer from the broker" :
      (st == MQTT_CONNECT_BAD_CREDENTIALS) ? " -- credentials refused" :
      (st == MQTT_CONNECT_UNAUTHORIZED) ? " -- not authorized by the broker" : "");
  }
  return false;
}

void MQTTClass::abortConnect() {
  if(this->connFd >= 0) lwip_close(this->connFd);
  this->connFd = -1;
  this->connStep = CONN_IDLE;
}

bool MQTTClass::disconnect() {
  MqttLockGuard lock;
  if(mqttClient.connected()) {
    this->unsubscribe("shades/+/target/set");
    this->unsubscribe("shades/+/direction/set");
    this->unsubscribe("shades/+/slots/set");
    this->unsubscribe("shades/+/tiltTarget/set");
    this->unsubscribe("shades/+/mypos/set");
    this->unsubscribe("shades/+/myTiltPos/set");
    this->unsubscribe("shades/+/sunFlag/set");
    this->unsubscribe("groups/+/direction/set");
    this->unsubscribe("shades/+/sunny/set");
    this->unsubscribe("shades/+/windy/set");
    this->unsubscribe("shades/+/position/set");
    this->unsubscribe("shades/+/tiltPosition/set");
    this->unsubscribe("groups/+/target/set");
    this->unsubscribe("groups/+/sunFlag/set");
    this->unsubscribe("groups/+/sunny/set");
    this->unsubscribe("groups/+/windy/set");
    this->unsubscribe("schedules/+/enabled/set");
    this->unsubscribe("scenes/+/apply/set");
    this->unsubscribe("home/+/direction/set");
    mqttClient.disconnect();
  }
  this->abortConnect();
  this->pubIp = 0;
  return true;
}

bool MQTTClass::subscribe(const char *topic) {
  MqttLockGuard lock;
  if(!mqttClient.connected()) return false;
  wdtReset();
  return mqttClient.subscribe(makeTopic(topic));
}

bool MQTTClass::unsubscribe(const char *topic) {
  MqttLockGuard lock;
  if(!mqttClient.connected()) return false;
  return mqttClient.unsubscribe(makeTopic(topic));
}

bool MQTTClass::publish(const char *topic, const char *payload, bool retain) {
  MqttLockGuard lock;
  if(!mqttClient.connected()) return false;
  wdtReset();
  return mqttClient.publish(makeTopic(topic), payload, retain);
}

bool MQTTClass::unpublish(const char *topic) {
  MqttLockGuard lock;
  if(!mqttClient.connected()) return false;
  wdtReset();
  return mqttClient.publish(makeTopic(topic), (const uint8_t *)"", 0, true);
}

bool MQTTClass::publish(const char *topic, uint32_t val, bool retain) { MqttLockGuard lock; itoa(val, g_content, 10); return this->publish(topic, g_content, retain); }
bool MQTTClass::publish(const char *topic, uint8_t val, bool retain) { MqttLockGuard lock; itoa(val, g_content, 10); return this->publish(topic, g_content, retain); }
bool MQTTClass::publish(const char *topic, uint16_t val, bool retain) { MqttLockGuard lock; itoa(val, g_content, 10); return this->publish(topic, g_content, retain); }
bool MQTTClass::publish(const char *topic, int8_t val, bool retain) { MqttLockGuard lock; itoa(val, g_content, 10); return this->publish(topic, g_content, retain); }
bool MQTTClass::publish(const char *topic, bool val, bool retain) { return this->publish(topic, val ? "true" : "false", retain); }

bool MQTTClass::publishBuffer(const char *topic, uint8_t *data, uint16_t len, bool retain, bool absolute) {
  MqttLockGuard lock;
  if(!mqttClient.connected()) return false;
  wdtReset();
  mqttClient.beginPublish(absolute ? topic : makeTopic(topic), len, retain);
  mqttClient.write(data, len);
  return mqttClient.endPublish();
}

// Discovery configs are ABSOLUTE: they live under the Home Assistant prefix (`homeassistant/...`),
// not under this device's root topic, so they must not go through makeTopic().
void MQTTClass::discoDevice(JsonObject &obj) {
  char buf[128];
  JsonObject dobj = obj.createNestedObject("device");
  dobj["hw_version"] = settings.fwVersion.name;
  dobj["name"] = settings.hostname;
  dobj["mf"] = "xkain";
  dobj["model"] = "ESPSomfy-RTS MQTT";
  JsonArray arrids = dobj.createNestedArray("identifiers");
  snprintf(buf, sizeof(buf), "mqtt_espsomfyrts_%s", settings.serverId);
  arrids.add(buf);
  snprintf(buf, sizeof(buf), "%s/status", settings.MQTT.rootTopic);
  obj["availability_topic"] = buf;
  obj["payload_available"] = "online";
  obj["payload_not_available"] = "offline";
}
bool MQTTClass::publishDisco(const char *topic, JsonObject &obj, bool retain) {
  MqttLockGuard lock;
  size_t n = serializeJson(obj, g_content, sizeof(g_content));
  // Truncated, the config would be invalid JSON at the broker: publish nothing instead.
  if(n >= sizeof(g_content) - 1) {
    Serial.printf("[MQTT] discovery config %s too large (%u bytes), not published\n", topic, (unsigned)n);
    return false;
  }
  return this->publishBuffer(topic, (uint8_t *)g_content, n, retain, true);
}
bool MQTTClass::unpublishDisco(const char *topic) {
  MqttLockGuard lock;
  if(!mqttClient.connected()) return false;
  wdtReset();
  bool ok = mqttClient.publish(topic, (const uint8_t *)"", 0, true);
  // Also the old root-prefixed form, which updated installs may still carry: nothing else would
  // ever clear it. Same reasoning as the `SunSensor` alias in SomfyExpose.cpp.
  mqttClient.publish(makeTopic(topic), (const uint8_t *)"", 0, true);
  return ok;
}
static void entityDiscoTopic(char *topic, size_t len, const char *component, const char *object, bool withServerId) {
  if(withServerId) snprintf(topic, len, "%s/%s/%s/%s/config", settings.MQTT.discoTopic, component, settings.serverId, object);
  else snprintf(topic, len, "%s/%s/%s/config", settings.MQTT.discoTopic, component, object);
}
bool MQTTClass::publishEntityDisco(const char *component, const char *object, JsonObject &obj) {
  char topic[128];
  // The old form goes FIRST: published after, it would make Home Assistant drop the entity.
  entityDiscoTopic(topic, sizeof(topic), component, object, false);
  this->unpublishDisco(topic);
  entityDiscoTopic(topic, sizeof(topic), component, object, true);
  return this->publishDisco(topic, obj, true);
}
void MQTTClass::unpublishEntityDisco(const char *component, const char *object) {
  MqttLockGuard lock;
  if(!mqttClient.connected()) return;
  char topic[128];
  entityDiscoTopic(topic, sizeof(topic), component, object, true);
  mqttClient.publish(topic, (const uint8_t *)"", 0, true);
  entityDiscoTopic(topic, sizeof(topic), component, object, false);
  this->unpublishDisco(topic);
}

bool MQTTClass::connected() { MqttLockGuard lock; return settings.MQTT.enabled && mqttClient.connected(); }
