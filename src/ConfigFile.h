// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <ArduinoJson.h>
#include <LittleFS.h>
#include "somfy/Somfy.h"
#include "ConfigSettings.h"
#include "Schedule.h"
#include "Scene.h"

#ifndef configfile_h
#define configfile_h

class JsonFormatter;   // web/WResp.h -- signature only, so this header does not pull in the server
class Preferences;

#define CFG_VALUE_SEP ','
#define CFG_REC_END '\n'
#define CFG_TOK_NONE 0x00
#define CFG_TOK_QUOTE '"'

// "cfg" partition (partitions_common_4mb.csv) holds shades.cfg, schedules.cfg and scenes.cfg, apart from the
// main filesystem where language packs and /controller.backup are written, so a language pack
// cannot eat the space commit() needs. No update writes either partition.
// Without a cfg partition (older table), fsFor() returns the main filesystem for every path.
namespace CfgStore {
  bool begin();
  bool mounted();
  bool isConfigPath(const char *path);
  fs::FS &fsFor(const char *path);
}


// Position read from a file: [0,100], NaN -> 0. Out of range, it would overflow writeFloat's
// fixed width on the next commit and validate() would reject the whole file.
static inline float cfgClampPos(float v) { if(!(v >= 0.0f)) return 0.0f; return v > 100.0f ? 100.0f : v; }

struct config_header_t {
  uint8_t version = 1;
  uint8_t repeaterRecords = 0;
  uint8_t repeaterRecordSize = 0;
  uint8_t roomRecords = 0;
  uint16_t roomRecordSize = 0;
  uint16_t shadeRecordSize = 0;
  uint8_t shadeRecords = 0;
  uint16_t groupRecordSize = 0;
  uint8_t groupRecords = 0;
  uint16_t settingsRecordSize = 0;
  uint16_t netRecordSize = 0;
  uint16_t transRecordSize = 0;
  char serverId[10] = ""; // Must match the size of ConfigSettings::serverId.
  int8_t length = 0;
};
class ConfigFile {
  protected:
    File file;
    bool readOnly = false;
    bool begin(const char *filename, bool readOnly = false);
    uint32_t startRecPos = 0;
    bool _opened = false;
    // Writes go to <path>.tmp, renamed in end(); `failed` records any short write.
    char path[32] = "";
    char tmpPath[36] = "";
    bool failed = false;
    // Consumes up to and including the field separator, for readers that stop BEFORE it (buffer
    // full or limit reached) -- otherwise the next field starts on the separator and the whole
    // record shifts. Shared by the three readers so they cannot diverge.
    // `quotes` = quotes the caller ALREADY saw in this field: a variable-length field only ends at
    // the separator after its closing quote (a comma inside quotes is part of the value). The
    // default, 2, suits unquoted fields (readString): the first comma ends them.
    bool drainToSeparator(uint8_t quotes = 2);
    bool writeScheduleRecord(ScheduleRule *rule);
    bool readScheduleRecord(ScheduleRule *rule);
    bool writeSceneRecord(SomfyScene *scene);
    bool readSceneRecord(SomfyScene *scene, uint16_t recSize);
  public:
    config_header_t header;
    // True if everything was written and, when writing, the temp file replaced the target.
    bool end();
    bool isOpen();
    bool readHeader();
    bool seekChar(const char val);
    bool writeHeader(const config_header_t &header);
    bool writeHeader();
    bool writeSeparator();
    bool writeRecordEnd();
    bool writeChar(const char val);
    bool writeInt8(const int8_t val, const char tok = CFG_VALUE_SEP);
    bool writeUInt8(const uint8_t val, const char tok = CFG_VALUE_SEP);
    bool writeInt16(const int16_t val, const char tok = CFG_VALUE_SEP);
    bool writeUInt16(const uint16_t val, const char tok = CFG_VALUE_SEP);
    bool writeUInt32(const uint32_t val, const char tok = CFG_VALUE_SEP);
    bool writeBool(const bool val, const char tok = CFG_VALUE_SEP);
    bool writeFloat(const float val, const uint8_t prec, const char tok = CFG_VALUE_SEP);
    bool readString(char *buff, size_t len);
    bool readVarString(char *buff, size_t len);
    bool skipValue(size_t len);
    bool writeString(const char *val, size_t len, const char tok = CFG_VALUE_SEP);
    bool writeVarString(const char *val, const char tok = CFG_VALUE_SEP);
    char readChar(const char defVal = '\0');
    int8_t readInt8(const int8_t defVal = 0);
    uint8_t readUInt8(const uint8_t defVal = 0);
    int16_t readInt16(const int16_t defVal = 0);
    uint16_t readUInt16(const uint16_t defVal = 0);
    uint32_t readUInt32(const uint32_t defVal = 0);
    bool readBool(const bool defVal = false);
    float readFloat(const float defVal = 0.00);
    bool atRecordEnd();
};
class ShadeConfigFile : public ConfigFile {
  protected:
    bool writeRepeaterRecord(SomfyShadeController *s);
    bool writeRoomRecord(SomfyRoom *room);
    bool writeShadeRecord(SomfyShade *shade);
    bool writeGroupRecord(SomfyGroup *group);
    bool readRepeaterRecord(SomfyShadeController *s);
    bool readRoomRecord(SomfyRoom *room);
    bool readShadeRecord(SomfyShade *shade);
    bool readGroupRecord(SomfyGroup *group);
    bool readSettingsRecord();
    // Skips a whole record by seeking its end delimiter, NOT by the size declared in the header:
    // that size is a computation that can be wrong (and existing backups carry wrong ones). The
    // delimiter is in the file and no field can contain it (readString and readVarString treat
    // it as an unconditional terminator). Logs any mismatch.
    bool skipRecord(const char *what, uint16_t declaredSize);
    bool readNetRecord(restore_options_t &opts);
    bool readTransRecord(transceiver_config_t &cfg);
    bool readScheduleBlock();
    bool skipScheduleBlock();
    bool writeListenerBlock(SomfyShadeController *s);
    bool readListenerBlock(SomfyShadeController *s, bool restoring);
    bool skipListenerBlock();
    bool writeRepeaterNameBlock(SomfyShadeController *s);
    bool readRepeaterNameBlock(SomfyShadeController *s);
    bool writeRemoteNameBlock(SomfyShadeController *s);
    bool readRemoteNameBlock(SomfyShadeController *s);
    // NDJSON backup (ConfigFileNdjson.cpp): backup() always writes it, restore() picks it when the
    // first byte is '{'. The positional format remains for shades.cfg and backups 25 to 27.
    bool writeNdjsonLine(JsonFormatter &fmt, char *buff, const char *what);
    bool backupNdjson(SomfyShadeController *s);
    bool restoreNdjson(SomfyShadeController *s, restore_options_t &opts);
  public:
    // Single rolling-code anti-rollback guard: takes the code read from a file, returns the max
    // with NVS and rewrites NVS if the file is ahead. Shared by the positional and NDJSON readers
    // so the two paths cannot diverge.
    static uint16_t reconcileRollingCode(Preferences &pref, const char *prefId, uint16_t fromFile);
    static bool exists();
    static bool load(SomfyShadeController *somfy, const char *filename = "/shades.cfg");
    static bool restore(SomfyShadeController *somfy, const char *filename, restore_options_t &opts);
    bool begin(const char *filename, bool readOnly = false);
    bool begin(bool readOnly = false);
    bool save(SomfyShadeController *somfy);
    bool backup(SomfyShadeController *somfy);
    bool loadFile(SomfyShadeController *somfy, const char *filename = "/shades.cfg");
    bool restoreFile(SomfyShadeController *somfy, const char *filename, restore_options_t &opts);
    bool end();
    bool validate();
};
// Schedules file (/schedules.cfg), kept apart from shades.cfg so it does not add to SHADE_HDR_VER.
// Same low-level primitives as ConfigFile, with its own header (version, record count, size).
class ScheduleConfigFile : public ConfigFile {
  public:
    static bool exists();
    static bool load(ScheduleController *schedule, const char *filename = "/schedules.cfg");
    bool begin(const char *filename, bool readOnly = false);
    bool begin(bool readOnly = false);
    bool save(ScheduleController *schedule);
    bool loadFile(ScheduleController *schedule, const char *filename = "/schedules.cfg");
    bool end();
};
class SceneConfigFile : public ConfigFile {
  public:
    static bool exists();
    static bool load(SceneController *scenes, const char *filename = "/scenes.cfg");
    bool begin(bool readOnly = false);
    bool save(SceneController *scenes);
    bool loadFile(SceneController *scenes, const char *filename = "/scenes.cfg");
};
#endif
