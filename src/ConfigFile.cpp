// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <Arduino.h>
#include <LittleFS.h>
#include <Preferences.h>
#include "ConfigFile.h"
#include "Utils.h"
#include "ConfigSettings.h"

// 26 = v2.6.2 (25 + accent color), 27 = v3: every v3-only field goes to the 27 block.
#define SHADE_HDR_VER 27
#define SHADE_HDR_SIZE 76
#define SHADE_REC_SIZE 538
#define GROUP_REC_SIZE 250
#define SCHEDULE_HDR_VER 1
#define SCHEDULE_REC_SIZE 79   // dayMask..enabled (60) + retries (4) + positionMode (4) + timeRef (4) + sunOffset (7)
#define SCENE_HDR_VER 1
#define SCENE_REC_SIZE 581   // id, name, roomId (29) + 32 steps of 17 + flags, sortOrder (8)
#define ROOM_REC_SIZE 29
#define REPEATER_REC_SIZE 77
#define LISTENER_HDR_VER 1
#define LISTENER_REC_SIZE 32   // address (11) + name (21)
#define REPEATER_NAME_HDR_VER 1
#define REPEATER_NAME_REC_SIZE 32   // address (11) + name (21)
#define REMOTE_NAME_HDR_VER 1
#define REMOTE_NAME_REC_SIZE 32     // address (11) + name (21)

extern ConfigSettings settings;
extern ScheduleController schedule;
extern SceneController scenes;

// Mount point distinct from LittleFS ("/littlefs"): the VFS refuses two mounts on one path.
// Paths passed to open()/exists() stay relative ("/shades.cfg").
static fs::LittleFSFS cfgFS;
static bool cfgMounted = false;

bool CfgStore::begin() {
  // formatOnFail: after a full USB erase the partition is blank and will not mount; formatting it
  // is the expected state, not a loss.
  cfgMounted = cfgFS.begin(true, "/cfg", 4, "cfg");
  if(cfgMounted) Serial.printf("Config partition mounted (%u/%u bytes used)\n",
                               (unsigned)cfgFS.usedBytes(), (unsigned)cfgFS.totalBytes());
  else Serial.println("No config partition, configuration stays on the main file system");
  return cfgMounted;
}
bool CfgStore::mounted() { return cfgMounted; }
bool CfgStore::isConfigPath(const char *path) {
  // By prefix: the .bak and .tmp files of ConfigFile::end() must stay on the same file system as
  // the original, rename() does not cross partitions.
  return path && (strncmp(path, "/shades.cfg", 11) == 0 || strncmp(path, "/schedules.cfg", 14) == 0
                  || strncmp(path, "/scenes.cfg", 11) == 0);
}
fs::FS &CfgStore::fsFor(const char *path) {
  if(cfgMounted && isConfigPath(path)) return cfgFS;
  return LittleFS;
}

bool ConfigFile::begin(const char* filename, bool readOnly) {
  this->readOnly = readOnly;
  this->failed = false;
  this->path[0] = '\0';
  fs::FS &fs = CfgStore::fsFor(filename);
  if(readOnly) this->file = fs.open(filename, "r");
  else {
    // Never open the file itself with "w": a power cut would leave a truncated file that
    // validate() rejects, and the next commit would start from an empty model.
    strlcpy(this->path, filename, sizeof(this->path));
    snprintf(this->tmpPath, sizeof(this->tmpPath), "%s.tmp", filename);
    this->file = fs.open(this->tmpPath, "w");
  }
  this->_opened = (bool)this->file;
  if(!this->_opened) {
    this->failed = true;
    Serial.printf("[CFG] opening %s refused\n", filename);
  }
  return this->_opened;
}
bool ConfigFile::end() {
  bool ok = this->_opened && !this->failed;
  if(this->isOpen()) {
    if(!this->readOnly) this->file.flush();
    this->file.close();
  }
  this->_opened = false;
  if(this->readOnly || this->path[0] == '\0') return ok;
  fs::FS &fs = CfgStore::fsFor(this->path);
  if(!ok) {
    fs.remove(this->tmpPath);
    this->path[0] = '\0';
    return false;
  }
  // For the config files the previous copy becomes .bak (metadata-only rename) before
  // the temp file takes its place: a readable file always exists, and the loader tries both.
  if(CfgStore::isConfigPath(this->path)) {
    char bak[36];
    snprintf(bak, sizeof(bak), "%s.bak", this->path);
    if(fs.exists(this->path)) {
      fs.remove(bak);
      fs.rename(this->path, bak);
    }
  }
  else if(fs.exists(this->path)) fs.remove(this->path);
  if(!fs.rename(this->tmpPath, this->path)) {
    Serial.printf("[CFG] renaming %s refused\n", this->path);
    fs.remove(this->tmpPath);
    ok = false;
  }
  this->path[0] = '\0';
  return ok;
}
bool ConfigFile::isOpen() { return this->_opened; }
bool ConfigFile::seekChar(const char val) {
  if(!this->isOpen()) return false;
  char ch;
  do {
    ch = this->readChar('\0');
    if(ch == '\0') return false;
  } while(ch != val);
  return true;
}
bool ConfigFile::writeSeparator() {return this->writeChar(CFG_VALUE_SEP); }
bool ConfigFile::writeRecordEnd() { return this->writeChar(CFG_REC_END); }
bool ConfigFile::writeHeader() { return this->writeHeader(this->header); }
bool ConfigFile::writeHeader(const config_header_t &hdr) {
  if(!this->isOpen()) return false;
  this->writeUInt8(hdr.version);
  this->writeUInt8(hdr.length);
  this->writeUInt16(hdr.roomRecordSize);
  this->writeUInt8(hdr.roomRecords);
  this->writeUInt16(hdr.shadeRecordSize);
  this->writeUInt8(hdr.shadeRecords);
  this->writeUInt16(hdr.groupRecordSize);
  this->writeUInt8(hdr.groupRecords);
  this->writeUInt16(hdr.repeaterRecordSize);
  this->writeUInt8(hdr.repeaterRecords);
  this->writeUInt16(hdr.settingsRecordSize);
  this->writeUInt16(hdr.netRecordSize);
  this->writeUInt16(hdr.transRecordSize);
  this->writeString(settings.serverId, sizeof(hdr.serverId), CFG_REC_END);
  return true;
}
bool ConfigFile::readHeader() {
  if(!this->isOpen()) return false;
  DBG_PRINTF("Reading header at %u\n", this->file.position());
  this->header.version = this->readUInt8(this->header.version);
  this->header.length = this->readUInt8(0);
  if(this->header.version >= 19) {
    this->header.roomRecordSize = this->readUInt16(this->header.roomRecordSize);
    this->header.roomRecords = this->readUInt8(this->header.roomRecords);
  }
  if(this->header.version >= 13) this->header.shadeRecordSize = this->readUInt16(this->header.shadeRecordSize);
  else this->header.shadeRecordSize = this->readUInt8((uint8_t)this->header.shadeRecordSize);
  this->header.shadeRecords = this->readUInt8(this->header.shadeRecords);
  if(this->header.version > 10) {
    if(this->header.version >= 13) this->header.groupRecordSize = this->readUInt16(this->header.groupRecordSize);
    else this->header.groupRecordSize = this->readUInt8(this->header.groupRecordSize);
    this->header.groupRecords = this->readUInt8(this->header.groupRecords);
  }
  if(this->header.version >= 21) {
    this->header.repeaterRecordSize = this->readUInt16(this->header.repeaterRecordSize);
    this->header.repeaterRecords = this->readUInt8(this->header.repeaterRecords);
  }
  if(this->header.version > 13) {
    this->header.settingsRecordSize = this->readUInt16(this->header.settingsRecordSize);
    this->header.netRecordSize = this->readUInt16(this->header.netRecordSize);
    this->header.transRecordSize = this->readUInt16(this->header.transRecordSize);
    this->readString(this->header.serverId, sizeof(this->header.serverId));
  }
  DBG_PRINTF("version:%u len:%u roomSize:%u roomRecs:%u shadeSize:%u shadeRecs:%u groupSize:%u groupRecs: %u pos:%d\n", this->header.version, this->header.length, this->header.roomRecordSize, this->header.roomRecords, this->header.shadeRecordSize, this->header.shadeRecords, this->header.groupRecordSize, this->header.groupRecords, this->file.position());
  return true;
}
// The last buffer byte is RESERVED for the terminator; the loop fills only len-1 bytes. Otherwise
// a field of EXACTLY len bytes overwrites the final zero and `_rtrim()` (Utils.h) reads and writes
// past the buffer on a corrupt or forged file (/updateShadeConfig, backup restore).
//
// WARNING: `writeString()` pads EVERY field to EXACTLY len-1 bytes: that is the NOMINAL case, not
// a malformed one. If the separator is left unread, the rest of the record shifts by one field and
// a correct shades.cfg reads back as "Invalid Shade Record Size" (devices, groups, rooms lost).
// Hence the drain below: buffer full -> consume up to and including the separator. A malformed
// field longer than the buffer is skipped to its separator, not overflowed.
bool ConfigFile::drainToSeparator(uint8_t quotes) {
  if(!this->file) return false;
  uint8_t extra;
  while(this->file.read(&extra, 1) == 1) {
    if(extra == CFG_TOK_QUOTE) { quotes++; continue; }
    if(extra == CFG_REC_END) return true;
    // Same end rule as skipValue(): `quotes == 0` for unquoted fields (writeString),
    // `quotes >= 2` for variable-length fields once closed.
    if(extra == CFG_VALUE_SEP && (quotes >= 2 || quotes == 0)) return true;
  }
  return false;  // end of file: nothing left to realign
}
bool ConfigFile::readString(char *buff, size_t len) {
  if(!this->file) return false;
  // len == 0 would make `len - 1` wrap to SIZE_MAX (size_t).
  if(len == 0) return false;
  memset(buff, 0x00, len);
  uint16_t i = 0;
  while(i < len - 1) {
    uint8_t val;
    if(this->file.read(&val, 1) == 1) {
      switch(val) {
        case CFG_REC_END:
        case CFG_VALUE_SEP:
          // Separator reached before the cap: this read() consumed it, the stream is already on
          // the next field.
          _rtrim(buff);
          return true;
      }
      buff[i++] = val;
      if(i == len - 1) {
        _rtrim(buff);
        // Buffer full: the separator has NOT been read yet. Consume it (and any overflow of a
        // malformed field), or the next field would start on it.
        this->drainToSeparator();
        return true;
      }
    }
    else
      return false;
  }
  _rtrim(buff);
  return true;
}
bool ConfigFile::skipValue(size_t len) {
  if(!this->file) return false;
  uint8_t quotes = 0;
  uint8_t j = 0;
  while(j < len) {
    uint8_t val;
    j++;
    if(this->file.read(&val, 1) == 1) {
      switch(val) {
        case CFG_VALUE_SEP:
          if(quotes >= 2 || quotes == 0) return true;
          break;
        case CFG_REC_END:
          return true;
        case CFG_TOK_QUOTE:
          quotes++;
          break;
      }
    }
    else return false;
  }
  // Bound reached before the separator: drain so the stream ends exactly where a reader would
  // have left it.
  this->drainToSeparator(quotes);
  return true;
}
// Same principle as readString(). `j` bounds bytes READ and `i` bytes STORED (quotes are consumed,
// not stored): i <= j, so `i` is the one to cap.
//
// TWO exits can leave the separator unread: buffer full (`i == len - 1`) and bound `j` reached.
// Both must drain to the separator, or the whole record shifts.
//
// On disk a field is `"` + value + `"` + separator: for N characters the separator is byte N+3,
// while the loop reads only `len`. For `char hostname[65]`, `j` hits at N=63 and `i == len-1` at
// N=64. Same threshold for rootTopic and discoTopic.
bool ConfigFile::readVarString(char *buff, size_t len) {
  if(!this->file) return false;
  if(len == 0) return false;
  memset(buff, 0x00, len);
  uint8_t quotes = 0;
  uint16_t i = 0;
  uint16_t j = 0;
  while(j < len) {
    uint8_t val;
    j++;
    if(this->file.read(&val, 1) == 1) {
      switch(val) {
        case CFG_VALUE_SEP:
          if(quotes >= 2) {
            _rtrim(buff);
            return true;
          }
          break;
        case CFG_REC_END:
          return true;
        case CFG_TOK_QUOTE:
          quotes++;
          continue;
      }
      buff[i++] = val;
      if(i == len - 1) {
        _rtrim(buff);
        // Buffer full before the closing quote: realign on the next field.
        this->drainToSeparator(quotes);
        return true;
      }
    }
    else 
      return false;
  }
  _rtrim(buff);
  // Bound `j` reached without the separator: same realignment.
  this->drainToSeparator(quotes);
  return true;
}

bool ConfigFile::writeString(const char *val, size_t len, const char tok) {
  if(!this->isOpen()) return false;
  // Mirror of the readString() guard: with len == 0 the padding bound would wrap to SIZE_MAX and
  // the loop below would never end.
  if(len == 0) return false;
  int slen = strlen(val);
  // Truncated to the field width: a longer value would shift the whole record.
  if(slen > (int)len - 1) slen = (int)len - 1;
  if(slen > 0)
    if(this->file.write((uint8_t *)val, slen) != slen) { this->failed = true; return false; }
  while(slen < (int)len - 1) {
    if(this->file.write(' ') != 1) { this->failed = true; return false; }
    slen++;
  }
  if(tok != CFG_TOK_NONE)
    return this->writeChar(tok);
  return true;
}
bool ConfigFile::writeVarString(const char *val, const char tok) {
  if(!this->isOpen()) return false;
  int slen = strlen(val);
  this->writeChar(CFG_TOK_QUOTE);
  if(slen > 0) if(this->file.write((uint8_t *)val, slen) != slen) { this->failed = true; return false; }
  this->writeChar(CFG_TOK_QUOTE);
  if(tok != CFG_TOK_NONE) return this->writeChar(tok);
  return true;
}
bool ConfigFile::writeChar(const char val) {
  if(!this->isOpen()) return false;
  if(this->file.write(static_cast<uint8_t>(val)) == 1) return true;
  this->failed = true;
  return false;
}
bool ConfigFile::writeInt8(const int8_t val, const char tok) {
  char buff[5];
  snprintf(buff, sizeof(buff), "%4d", val);
  return this->writeString(buff, sizeof(buff), tok);
}
bool ConfigFile::writeUInt8(const uint8_t val, const char tok) {
  char buff[4];
  snprintf(buff, sizeof(buff), "%3u", val);
  return this->writeString(buff, sizeof(buff), tok); 
}
bool ConfigFile::writeInt16(const int16_t val, const char tok) {
  char buff[7];
  snprintf(buff, sizeof(buff), "%6d", val);
  return this->writeString(buff, sizeof(buff), tok);
}
bool ConfigFile::writeUInt16(const uint16_t val, const char tok) {
  char buff[6];
  snprintf(buff, sizeof(buff), "%5u", val);
  return this->writeString(buff, sizeof(buff), tok);
}
bool ConfigFile::writeUInt32(const uint32_t val, const char tok) {
  char buff[11];
  snprintf(buff, sizeof(buff), "%10u", val);
  return this->writeString(buff, sizeof(buff), tok); 
}
bool ConfigFile::writeFloat(const float val, const uint8_t prec, const char tok) {
  char buff[20];
  snprintf(buff, sizeof(buff), "%*.*f", 7 + prec, prec, val);
  return this->writeString(buff, 8 + prec, tok);
}
bool ConfigFile::writeBool(const bool val, const char tok) {
  return this->writeString(val ? "true" : "false", 6, tok);
}
char ConfigFile::readChar(const char defVal) {
  uint8_t ch;
  if(this->file.read(&ch, 1) == 1) return (char)ch;
  return defVal;
}
int8_t ConfigFile::readInt8(const int8_t defVal) {
  char buff[5];
  if(this->readString(buff, sizeof(buff)))
    return static_cast<int8_t>(atoi(buff));
  return defVal;
}
uint8_t ConfigFile::readUInt8(const uint8_t defVal) {
  char buff[4];
  if(this->readString(buff, sizeof(buff)))
    return static_cast<uint8_t>(atoi(buff));
  return defVal;
}
int16_t ConfigFile::readInt16(const int16_t defVal) {
  char buff[7];
  if(this->readString(buff, sizeof(buff)))
    return static_cast<int16_t>(atoi(buff));
  return defVal;
}
uint16_t ConfigFile::readUInt16(const uint16_t defVal) {
  char buff[6];
  if(this->readString(buff, sizeof(buff)))
    return static_cast<uint16_t>(atoi(buff));
  return defVal;
}
uint32_t ConfigFile::readUInt32(const uint32_t defVal) {
  char buff[11];
  if(this->readString(buff, sizeof(buff)))
    return static_cast<uint32_t>(strtoul(buff, nullptr, 10));
  return defVal;
}
// Fixed-width decimal as written by writeFloat ("%.*f", sign, no exponent): atof would pull in
// strtod and its hex parser, 7.2 KB of libc for this one call.
static float parseFixedFloat(const char *s) {
  while(*s == ' ') s++;
  bool neg = false;
  if(*s == '-' || *s == '+') { neg = (*s == '-'); s++; }
  float v = 0.0f;
  while(*s >= '0' && *s <= '9') { v = v * 10.0f + (float)(*s - '0'); s++; }
  if(*s == '.') {
    s++;
    float scale = 0.1f;
    while(*s >= '0' && *s <= '9') { v += (float)(*s - '0') * scale; scale *= 0.1f; s++; }
  }
  return neg ? -v : v;
}
float ConfigFile::readFloat(const float defVal) {
  char buff[25];
  if(this->readString(buff, sizeof(buff)))
    return parseFixedFloat(buff);
  return defVal;
}
bool ConfigFile::readBool(const bool defVal) {
  char buff[6];
  if(this->readString(buff, sizeof(buff))) {
    switch(buff[0]) {
      case 't':
      case 'T':
      case '1':
        return true;
      default: 
        return false;    
    }
  }
  return defVal;
}
// A field appended to a record is missing from older files; reading it anyway would shift what
// follows. readXxx() already consumed its separator, so look at the byte just read: if it is the
// record terminator, the record ends here and later fields keep their defaults.
bool ConfigFile::atRecordEnd() {
  uint32_t pos = this->file.position();
  if(pos == 0) return true;
  uint8_t term = CFG_REC_END;
  this->file.seek(pos - 1);
  if(this->file.read(&term, 1) != 1) term = CFG_REC_END;
  this->file.seek(pos);
  return term == CFG_REC_END;
}
// Single place for the rolling-code no-rollback guard (ConfigFile.h): restoring an old backup must
// not move a code back, or the motor ignores the remote until it catches up manually.
uint16_t ShadeConfigFile::reconcileRollingCode(Preferences &pref, const char *prefId, uint16_t fromFile) {
  uint16_t rc = pref.getUShort(prefId, 0);
  uint16_t resolved = max(rc, fromFile);
  if(rc < resolved) pref.putUShort(prefId, resolved);
  return resolved;
}
bool ShadeConfigFile::begin(bool readOnly) { return this->begin("/shades.cfg", readOnly); }
bool ShadeConfigFile::begin(const char *filename, bool readOnly) { return ConfigFile::begin(filename, readOnly); }
bool ShadeConfigFile::end() { return ConfigFile::end(); }
bool ShadeConfigFile::save(SomfyShadeController *s) {
  this->header.version = SHADE_HDR_VER;
  this->header.roomRecordSize = ROOM_REC_SIZE;
  this->header.roomRecords = s->roomCount();
  this->header.shadeRecordSize = SHADE_REC_SIZE;
  this->header.length = SHADE_HDR_SIZE;
  this->header.shadeRecords = s->shadeCount();
  this->header.groupRecordSize = GROUP_REC_SIZE;
  this->header.groupRecords = s->groupCount();
  this->header.repeaterRecords = 1;
  this->header.repeaterRecordSize = REPEATER_REC_SIZE;
  this->header.settingsRecordSize = 0;
  this->header.netRecordSize = 0;
  this->header.transRecordSize = 0;
  this->writeHeader();
  for(uint8_t i = 0; i < SOMFY_MAX_ROOMS; i++) {
    SomfyRoom *room = &s->rooms[i];
    if(room->roomId != 0)
      this->writeRoomRecord(room);
  }
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    SomfyShade *shade = &s->shades[i];
    if(shade->getShadeId() != 255)
      this->writeShadeRecord(shade);
  }
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPS; i++) {
    SomfyGroup *group = &s->groups[i];
    if(group->getGroupId() != 255)
      this->writeGroupRecord(group);
  }
  this->writeRepeaterRecord(s);
  this->writeListenerBlock(s);
  this->writeRepeaterNameBlock(s);
  this->writeRemoteNameBlock(s);
  return true;
}
// Backups are NDJSON (ConfigFileNdjson.cpp); shades.cfg (save()) stays positional, and the
// positional readers remain to restore generations 25 to 27.
bool ShadeConfigFile::backup(SomfyShadeController *s) {
  return this->backupNdjson(s);
}
bool ShadeConfigFile::validate() {
  if(!this->readHeader()) return false;
  if(this->header.version < 1) {
    TRACEF("Invalid Header Version:%u\n", (unsigned)this->header.version);
    return false;
  }
  if(this->header.shadeRecordSize < 100) {
    TRACEF("Invalid Shade Record Size:%u\n", (unsigned)this->header.shadeRecordSize);
    return false;
  }
  // These counts come straight from the file (uint8_t, up to 255) and bound loops writing into
  // the fixed-size s->rooms/shades/groups/repeaters: a forged restore file would write out of bounds.
  if(this->header.roomRecords > SOMFY_MAX_ROOMS) {
    TRACEF("Invalid Room Record Count:%u\n", (unsigned)this->header.roomRecords);
    return false;
  }
  if(this->header.shadeRecords > SOMFY_MAX_SHADES) {
    TRACEF("Invalid Shade Record Count:%u\n", (unsigned)this->header.shadeRecords);
    return false;
  }
  if(this->header.repeaterRecords > SOMFY_MAX_REPEATERS) {
    TRACEF("Invalid Repeater Record Count:%u\n", (unsigned)this->header.repeaterRecords);
    return false;
  }
  if(this->header.version > 10) {
    if(this->header.groupRecordSize < 100) {
      TRACEF("Invalid Group Record Size:%u\n", (unsigned)this->header.groupRecordSize);
      return false;
    }
    if(this->header.groupRecords > SOMFY_MAX_GROUPS) {
      TRACEF("Invalid Group Record Count:%u\n", (unsigned)this->header.groupRecords);
      return false;
    }
  }
  if(this->file.position() != this->header.length) {
    TRACEF("File not positioned at %u end of header: %d\n", this->header.length, this->file.position());
    return false;
  }
  
  // We should know the file size based upon the record information in the header
  uint32_t fsize = this->header.length + (this->header.shadeRecordSize * this->header.shadeRecords);
  if(this->header.version > 10) fsize += (this->header.groupRecordSize * this->header.groupRecords);
  if(this->header.version >= 19) fsize += (this->header.roomRecordSize * this->header.roomRecords);
  if(this->header.version > 13) {
    fsize += (this->header.settingsRecordSize);
    fsize += (this->header.netRecordSize);
    fsize += (this->header.transRecordSize);
  }
  if(this->header.version >= 21) {
    fsize += (this->header.repeaterRecordSize * this->header.repeaterRecords);
  }
  if(this->file.size() < fsize) {
    TRACEF("File size is not correct should be %d and got %d\n", fsize, this->file.size());
  }
  // Next check to see if the records match the header length.
  uint8_t recs = 0;
  uint32_t startPos = this->file.position();
  if(this->header.version >= 19) {
    while(recs < this->header.roomRecords) {
      uint32_t pos = this->file.position();
      if(!this->seekChar(CFG_REC_END)) {
        TRACEF("Failed to find the room record end %d\n", recs);
        return false;
      }
      if(this->file.position() - pos != this->header.roomRecordSize) {
        TRACEF("Room record length is %d and should be %d\n", this->file.position() - pos, this->header.roomRecordSize);
        return false;
      }
      recs++;
    }
    recs = 0;
  }
  while(recs < this->header.shadeRecords) {
    uint32_t pos = this->file.position();
    if(!this->seekChar(CFG_REC_END)) {
      TRACEF("Failed to find the shade record end %d\n", recs);
      return false;
    }
    if(this->file.position() - pos != this->header.shadeRecordSize) {
      TRACEF("Shade record length is %d and should be %d\n", this->file.position() - pos, this->header.shadeRecordSize);
      return false;
    }
    recs++;
  }
  if(this->header.version > 10) {
    recs = 0;
    while(recs < this->header.groupRecords) {
      uint32_t pos = this->file.position();
      if(!this->seekChar(CFG_REC_END)) {
        TRACEF("Failed to find the group record end %d\n", recs);
        return false;
      }
      recs++;
      if(this->file.position() - pos != this->header.groupRecordSize) {
        TRACEF("Group record length is %d and should be %d\n", this->file.position() - pos, this->header.groupRecordSize);
        return false;
      }
    }
  }
  if(this->header.version >= 21) {
    recs = 0;
    while(recs < this->header.repeaterRecords) {
      if(!this->seekChar(CFG_REC_END)) {
        TRACEF("Failed to find the repeater record end %d\n", recs);
      }
      recs++;
      
    }
  }
  this->file.seek(startPos, SeekSet);
  return true;  
}
bool ShadeConfigFile::load(SomfyShadeController *s, const char *filename) {
  ShadeConfigFile file;
  bool success = file.begin(filename, true) && file.loadFile(s, filename);
  file.end();
  if(success && s->fixRemoteAddresses()) s->isDirty = true;
  if(success || strcmp(filename, "/shades.cfg") != 0) return success;
  // Missing or rejected: fall back to the previous copy (ConfigFile::end); isDirty rewrites a
  // sound shades.cfg on the next pass.
  Serial.println("[CFG] shades.cfg unreadable, falling back to shades.cfg.bak");
  ShadeConfigFile bak;
  success = bak.begin("/shades.cfg.bak", true) && bak.loadFile(s, "/shades.cfg.bak");
  bak.end();
  if(success) {
    s->fixRemoteAddresses();
    s->isDirty = true;
  }
  return success;
}
bool ShadeConfigFile::restore(SomfyShadeController *s, const char *filename, restore_options_t &opts) {
  ShadeConfigFile file;
  if(file.begin(filename, true)) {
    // The first byte tells the formats apart: `{` = NDJSON (fmt 1), a digit = positional
    // (generations 25 to 27).
    bool ndjson = file.file.peek() == '{';
    bool success = ndjson ? file.restoreNdjson(s, opts) : file.restoreFile(s, filename, opts);
    if(success && !ndjson && opts.shades) {
      scenes.lock();
      for(uint8_t i = 0; i < SOMFY_MAX_SCENES; i++) scenes.scenes[i].clear();
      scenes.isDirty = true;
      scenes.unlock();
      scenes.commit();
    }
    file.end();
    if(success) s->fixRemoteAddresses();
    return success;
  }
  return false;
}
bool ShadeConfigFile::restoreFile(SomfyShadeController *s, const char *filename, restore_options_t &opts) {
  bool opened = false;
  if(!this->isOpen()) {
    DBG_PRINTLN("Opening shade restore file");
    this->begin(filename, true);
    opened = true;
  }
  if(!this->validate()) {
    Serial.println("Shade restore file invalid!");
    if(opened) this->end();
    return false;
  }
  if(opts.shades) {
    DBG_PRINTLN("Restoring Rooms...");
    for(uint8_t i = 0; i < this->header.roomRecords; i++) {
      this->readRoomRecord(&s->rooms[i]);
      if(i > 0) DBG_PRINT(",");
      DBG_PRINT(s->rooms[i].roomId);
    }
    if(this->header.roomRecords < SOMFY_MAX_ROOMS) {
      uint8_t ndx = this->header.roomRecords;
      while(ndx < SOMFY_MAX_ROOMS) {
        ((SomfyRoom *)&s->rooms[ndx++])->clear();
      }
    }
    DBG_PRINTLN("Restoring Shades...");
    for(uint8_t i = 0; i < this->header.shadeRecords; i++) {
      this->readShadeRecord(&s->shades[i]);
      if(i > 0) DBG_PRINT(",");
      DBG_PRINT(s->shades[i].getShadeId());
    }
    DBG_PRINTLN("");
    if(this->header.shadeRecords < SOMFY_MAX_SHADES) {
      uint8_t ndx = this->header.shadeRecords;
      // Clear out any positions that are not in the shade file.
      while(ndx < SOMFY_MAX_SHADES) {
        ((SomfyShade *)&s->shades[ndx++])->clear();
      }
    }
    DBG_PRINTLN("Restoring Groups...");
    for(uint8_t i = 0; i < this->header.groupRecords; i++) {
      if(i > 0) DBG_PRINT(",");
      DBG_PRINT(s->groups[i].getGroupId());
      this->readGroupRecord(&s->groups[i]);
    }
    DBG_PRINTLN("");
    if(this->header.groupRecords < SOMFY_MAX_GROUPS) {
      uint8_t ndx = this->header.groupRecords;
      // Clear out any positions that are not in the shade file.
      while(ndx < SOMFY_MAX_GROUPS) {
        ((SomfyGroup *)&s->groups[ndx++])->clear();
      }
    }
  }
  else {
    DBG_PRINTLN("Shade data ignored");
    // Skip shades and groups. ROOMS come first in the file (save(), validate()) and must be
    // skipped too, or repeaters, settings, network and radio are read at the wrong offset.
    uint32_t skip = (uint32_t)this->header.shadeRecords * this->header.shadeRecordSize
                  + (uint32_t)this->header.groupRecords * this->header.groupRecordSize;
    if(this->header.version >= 19) skip += (uint32_t)this->header.roomRecords * this->header.roomRecordSize;
    this->file.seek(this->file.position() + skip, SeekSet);
  }
  if(opts.repeaters) {
    DBG_PRINTLN("Restoring Repeaters...");
    if(this->header.repeaterRecords > 0) {
      memset(s->repeaters, 0x00, sizeof(uint32_t) * SOMFY_MAX_REPEATERS);
      for(uint8_t i = 0; i < this->header.repeaterRecords; i++) {
        this->readRepeaterRecord(s);
      }
    }
  }
  else {
    this->skipRecord("repeaters", this->header.repeaterRecordSize);
  }
  if(opts.settings) {
    this->readSettingsRecord();
  }
  else {
    this->skipRecord("settings", this->header.settingsRecordSize);
  }
  if(opts.network || opts.mqtt) {
    this->readNetRecord(opts);
  }
  else {
    this->skipRecord("net", this->header.netRecordSize);
  }
  if(opts.shades) s->commit();
  if(opts.transceiver)
  {
    this->readTransRecord(s->transceiver.config);
    s->transceiver.save();
  }
  else {
    this->skipRecord("radio", this->header.transRecordSize);
  }
  // The listened-remotes block comes AFTER the schedules block: skip schedules to reach it.
  if(opts.shades) this->readScheduleBlock();
  else this->skipScheduleBlock();
  if(opts.listeners) this->readListenerBlock(s, true);
  else this->skipListenerBlock();
  // Missing from older backups: linkRepeater() already cleared the names of the repeaters read.
  if(opts.repeaters) this->readRepeaterNameBlock(s);
  if(opts.settings || opts.network) settings.save();
  if(opts.settings) settings.NTP.save();
  if(opts.network) {
    settings.IP.save();
    settings.WIFI.save();
    settings.Ethernet.save();
  }
  if(opts.mqtt) settings.MQTT.save();
  return true;
}
bool ShadeConfigFile::skipRecord(const char *what, uint16_t declaredSize) {
  if(declaredSize == 0) return true;
  uint32_t startPos = this->file.position();
  if(!this->seekChar(CFG_REC_END)) return false;
  uint32_t actual = this->file.position() - startPos;
  if(actual != declaredSize)
    Serial.printf("[CFG] record %s: %u bytes declared, %u actually read -- resynced\n",
      what, (unsigned)declaredSize, (unsigned)actual);
  return true;
}
bool ShadeConfigFile::readNetRecord(restore_options_t &opts) {
  if(this->header.netRecordSize > 0) {
    uint32_t startPos = this->file.position();
    if(opts.network) {
      DBG_PRINTLN("Reading network settings from file...");
      settings.connType = static_cast<conn_types_t>(this->readUInt8(static_cast<uint8_t>(conn_types_t::unset)));
      settings.IP.dhcp = this->readBool(true);
      char ip[24];
      this->readVarString(ip, sizeof(ip));
      settings.IP.ip.fromString(ip);
      this->readVarString(ip, sizeof(ip));
      settings.IP.gateway.fromString(ip);
      this->readVarString(ip, sizeof(ip));
      settings.IP.subnet.fromString(ip);
      this->readVarString(ip, sizeof(ip));
      settings.IP.dns1.fromString(ip);
      this->readVarString(ip, sizeof(ip));
      settings.IP.dns2.fromString(ip);
    }
    else {
      this->skipValue(4); // connType
      this->skipValue(6); // dhcp flag
      this->skipValue(24); // ip
      this->skipValue(24); // gateway
      this->skipValue(24); // subnet
      this->skipValue(24); // dns1
      this->skipValue(24); // dns2
    }
    if(this->header.version >= 22) {
      if(opts.mqtt) {
        // The protocol is a CONSTANT (ConfigSettings.h): the backup value (possibly "mqtts://")
        // is read to keep the positional record aligned, then dropped. Literal size because
        // settings.MQTT.protocol is a `const char *` (sizeof = 4).
        char discardedProtocol[16];
        this->readVarString(discardedProtocol, sizeof(discardedProtocol));
        this->readVarString(settings.MQTT.hostname, sizeof(settings.MQTT.hostname));
        settings.MQTT.port = this->readUInt16(1883);
        settings.MQTT.pubDisco = this->readBool(false);
        this->readVarString(settings.MQTT.rootTopic, sizeof(settings.MQTT.rootTopic));
        this->readVarString(settings.MQTT.discoTopic, sizeof(settings.MQTT.discoTopic));
      }
      else {
        this->skipValue(16); // protocol, a constant (see above)
        this->skipValue(sizeof(settings.MQTT.hostname));
        this->skipValue(6); // Port
        this->skipValue(6); // pubDisco
        this->skipValue(sizeof(settings.MQTT.rootTopic));
        this->skipValue(sizeof(settings.MQTT.discoTopic));
      }
    }
    if(opts.network) {
      if(strncmp(settings.serverId, this->header.serverId, sizeof(settings.serverId)) == 0) {
        DBG_PRINTLN("Restoring Ethernet adapter settings");
        settings.Ethernet.boardType = this->readUInt8(1);
        settings.Ethernet.phyType = this->readUInt8(0);
        settings.Ethernet.CLKMode = this->readUInt8(0);
        settings.Ethernet.phyAddress = this->readInt8(1);
        settings.Ethernet.PWRPin = this->readInt8(1);
        settings.Ethernet.MDCPin = this->readInt8(16);
        settings.Ethernet.MDIOPin = this->readInt8(23);
      }
    }
    if(this->file.position() != startPos + this->header.netRecordSize) {
      DBG_PRINTLN("Reading to end of network record");
      this->seekChar(CFG_REC_END);
    }
  }
  return true;
}
bool ShadeConfigFile::readTransRecord(transceiver_config_t &cfg) {
  if(this->header.transRecordSize > 0) {
    uint32_t startPos = this->file.position();
    DBG_PRINTLN("Reading Transceiver settings from file...");
    cfg.enabled = this->readBool(false);
    cfg.proto = static_cast<radio_proto>(this->readUInt8(0));
    cfg.type = this->readUInt8(56);
    if(this->header.version < 25) {
      cfg.radioBoardType = 0;
    } else {
      cfg.radioBoardType = this->readUInt8(0);
    }
    cfg.SCKPin = this->readUInt8(cfg.SCKPin);
    cfg.CSNPin = this->readUInt8(cfg.CSNPin);
    cfg.MOSIPin = this->readUInt8(cfg.MOSIPin);
    cfg.MISOPin = this->readUInt8(cfg.MISOPin);
    cfg.TXPin = this->readUInt8(cfg.TXPin);
    cfg.RXPin = this->readUInt8(cfg.RXPin);
    cfg.frequency = this->readFloat(cfg.frequency);
    cfg.rxBandwidth = this->readFloat(cfg.rxBandwidth);
    // Deviation field present at sizes 74 (v24) and 78 (v25, early v26); absent at 68 and from 79.
    if(this->header.transRecordSize >= 74 && this->header.transRecordSize <= 78) this->readFloat(0);
    cfg.txPower = this->readInt8(cfg.txPower);
    if(this->header.transRecordSize >= 79) cfg.rxFrequency = this->readFloat(cfg.frequency);
    else cfg.rxFrequency = cfg.frequency;
    if(this->file.position() != startPos + this->header.transRecordSize) {
      DBG_PRINTLN("Reading to end of transceiver record");
      this->seekChar(CFG_REC_END);
    }
    
  }
  return true; 
}
bool ShadeConfigFile::readSettingsRecord() {
  if(this->header.settingsRecordSize > 0) {
    DBG_PRINTLN("Reading settings from file...");
    char ver[24];
    this->readVarString(ver, sizeof(ver));
    this->readVarString(settings.hostname, sizeof(settings.hostname));
    this->readVarString(settings.NTP.ntpServer, sizeof(settings.NTP.ntpServer));
    this->readVarString(settings.NTP.posixZone, sizeof(settings.NTP.posixZone));
    // Some version-25 files (v2.5.1 to v2.6.1) already carry the color: it starts with a quote,
    // which the following uPnP boolean never has.
    if(this->header.version >= 26 ||
       (this->header.version == 25 && this->file.peek() == CFG_TOK_QUOTE)) {
      this->readVarString(settings.accentColor, sizeof(settings.accentColor));
    } else {
      strncpy(settings.accentColor, "#1a5fb4", sizeof(settings.accentColor));
    }
    settings.ssdpBroadcast = this->readBool(false);
    if(this->header.version >= 20) settings.checkForUpdate = this->readBool(true);
    if(this->header.version >= 25) {
      // The file keeps a 1-byte language index; in memory settings.language is the ISO code.
      langIndexToCode(this->readUInt8(0), settings.language, sizeof(settings.language));
    } else {
      strlcpy(settings.language, "en", sizeof(settings.language));
    }
    if(this->header.version >= 27) {
      settings.headerMobileDisplay = this->readUInt8(0);
      this->readBool(false);
      char unusedTab[8];
      this->readVarString(unusedTab, sizeof(unusedTab));
      settings.showRadioActivity = this->readBool(false);
      if(!this->atRecordEnd()) settings.themeMode = this->readUInt8(0);
      if(!this->atRecordEnd()) settings.showMovementIndicator = this->readBool(true);
      // Status LED. An older backup stops before these fields and the current setup is kept.
      // Values get the same bounds as /setgeneral; a clash with a radio or relay pin is caught at
      // the reboot after the restore (StatusLed::_resolve).
      if(!this->atRecordEnd()) {
        int8_t pin = this->readInt8(-1);
        settings.ledPin = (pin < -1 || pin > 48) ? -1 : pin;
      }
      if(!this->atRecordEnd()) settings.ledActiveLow = this->readBool(false);
      if(!this->atRecordEnd()) settings.ledAddressable = this->readBool(false);
      if(!this->atRecordEnd()) {
        uint8_t order = this->readUInt8(0);
        settings.ledColorOrder = (order > 1) ? 0 : order;
      }
      if(!this->atRecordEnd()) {
        char color[sizeof(settings.ledColorActivity)];
        this->readVarString(color, sizeof(color));
        bool hex = color[0] == '#' && strlen(color) == 7;
        for(uint8_t i = 1; hex && i <= 6; i++) hex = isxdigit((unsigned char)color[i]);
        if(hex) strlcpy(settings.ledColorActivity, color, sizeof(settings.ledColorActivity));
      }
      if(!this->atRecordEnd()) settings.ledRfBlink = this->readBool(false);
      // Unused slot (former icon pack id), read to keep the alignment.
      if(!this->atRecordEnd()) { char skip[33]; this->readVarString(skip, sizeof(skip)); }
      if(!this->atRecordEnd()) settings.dashCompact = this->readUInt8(0) & 0x07;
    }
    // v2.5.1 to v2.6.1 declare a size that is too short: drain only if the record end was not read
    // yet, or the network record is swallowed and the radio never read.
    if(!this->atRecordEnd()) {
      DBG_PRINTLN("Reading to end of settings record");
      this->seekChar(CFG_REC_END);
    }
  }
  return true;
}
bool ShadeConfigFile::readGroupRecord(SomfyGroup *group) {
  Preferences pref;  // LOCAL instance, see the invariant in ConfigSettings.h
  pref.begin("ShadeCodes");
  uint32_t startPos = this->file.position();
  group->setGroupId(this->readUInt8(255));
  group->groupType = toGroupType(this->readUInt8(0));
  group->setRemoteAddress(this->readUInt32(0));
  this->readString(group->name, sizeof(group->name));
  group->proto = toRadioProto(this->readUInt8(0));
  group->bitLength = this->readUInt8(56);
  if(this->header.version == 23) group->lastRollingCode = this->readUInt16(0);
  uint8_t lsd = 0;
  memset(group->linkedShades, 0x00, sizeof(group->linkedShades));
  for(uint8_t j = 0; j < SOMFY_MAX_GROUPED_SHADES; j++) {
    uint8_t shadeId = this->readUInt8(0);
    // Do this to eliminate gaps.
    if(shadeId > 0) group->linkedShades[lsd++] = shadeId;
  }
  if(this->header.version >= 12) group->repeats = max(this->readUInt8(1), (uint8_t)1);
  if(this->header.version >= 13) group->sortOrder = this->readUInt8(group->getGroupId() - 1);
  else group->sortOrder = group->getGroupId() - 1;
  
  if(group->getGroupId() == 255) group->clear();
  else group->compressLinkedShadeIds();
  if(this->header.version >= 18) group->flipCommands = this->readBool(false);
  if(this->header.version >= 19) group->roomId = this->readUInt8(0);
  if(this->header.version >= 24) group->lastRollingCode = this->readUInt16(0);
  // Read here, at the exact place it is written: the NVS block below does not touch the file.
  if(this->header.version >= 27) group->ledFeedback = this->readBool(false);
  // Missing from older records: cleared, or a restore would keep the current value.
  if(this->header.version >= 27 && this->header.groupRecordSize >= 239) this->readString(group->remoteModel, sizeof(group->remoteModel));
  else group->remoteModel[0] = '\0';
  group->pairedShades = this->header.version >= 27 && this->header.groupRecordSize >= 250 ? this->readUInt32(0) : 0;
  if(group->getRemoteAddress() != 0)
    group->lastRollingCode = reconcileRollingCode(pref, group->getRemotePrefId(), group->lastRollingCode);
  
  pref.end();
  if(this->file.position() != startPos + this->header.groupRecordSize) {
    DBG_PRINTLN("Reading to end of group record");
    this->seekChar(CFG_REC_END);
  }
  return true;
}
bool ShadeConfigFile::readRepeaterRecord(SomfyShadeController *s) {
  uint32_t startPos = this->file.position();
  
  for(uint8_t i = 0; i < SOMFY_MAX_REPEATERS; i++) {
    s->linkRepeater(this->readUInt32(0));  
  }
  if(this->file.position() != startPos + this->header.repeaterRecordSize) {
    DBG_PRINTLN("Reading to end of repeater record");
    this->seekChar(CFG_REC_END);
  }
  return true;
}
bool ShadeConfigFile::readRoomRecord(SomfyRoom *room) {
  uint32_t startPos = this->file.position();
  room->roomId = this->readUInt8(0);
  this->readString(room->name, sizeof(room->name));
  room->sortOrder = this->readUInt8(room->roomId - 1);
  if(this->file.position() != startPos + this->header.roomRecordSize) {
    DBG_PRINTLN("Reading to end of room record");
    this->seekChar(CFG_REC_END);
  }
  return true;
}

static void cfgFavDecode(SomfyShade *shade, const char *in) {
  if(strlen(in) < SOMFY_MAX_FAVS * 4) return;
  for(uint8_t i = 0; i < SOMFY_MAX_FAVS * 2; i++) {
    char hex[3] = { in[i * 2], in[i * 2 + 1], 0 };
    uint8_t v = static_cast<uint8_t>(strtoul(hex, nullptr, 16));
    (i < SOMFY_MAX_FAVS ? shade->favPos : shade->favTilt)[i % SOMFY_MAX_FAVS] = v > 100 ? 255 : v;
  }
}
bool ShadeConfigFile::readShadeRecord(SomfyShade *shade) {
  Preferences pref;  // LOCAL instance, see the invariant in ConfigSettings.h
  pref.begin("ShadeCodes");
  uint32_t startPos = this->file.position();
  shade->clear();
  shade->setShadeId(this->readUInt8(255));
  shade->paired = this->readBool(false);
  shade->shadeType = toShadeType(this->readUInt8(0));
  shade->setRemoteAddress(this->readUInt32(0));
  this->readString(shade->name, sizeof(shade->name));
  if(this->header.version < 3)
    shade->tiltType = this->readBool(false) ? tilt_types::none : tilt_types::tiltmotor;
  else
    shade->tiltType = toTiltType(this->readUInt8(0));
  if(this->header.version > 6) shade->proto = toRadioProto(this->readUInt8(0));
  if(this->header.version > 1) shade->bitLength = this->readUInt8(56);
  shade->upTime = this->readUInt32(shade->upTime);
  shade->downTime = this->readUInt32(shade->downTime);
  // Legacy slot (< v26): a single tilt time, used for both directions until the v26 fields below
  // replace it.
  uint32_t legacyTiltTime = this->readUInt32(shade->tiltTimeDown);
  shade->tiltTimeUp = legacyTiltTime;
  shade->tiltTimeDown = legacyTiltTime;
  if(this->header.version > 5) shade->stepSize = this->readUInt16(100);
  for(uint8_t j = 0; j < SOMFY_LEGACY_LINKED_REMOTES; j++) {
    shade->linkedRemotes[j].setRemoteAddress(this->readUInt32(0));
    if(this->header.version < 5 && j == 4) break; // Prior to version 5 we only supported 5 linked remotes.
  }
  shade->lastRollingCode = this->readUInt16(0);
  if(this->header.version > 7) shade->flags = this->readUInt8(0);
  if(shade->getRemoteAddress() != 0)
    shade->lastRollingCode = reconcileRollingCode(pref, shade->getRemotePrefId(), shade->lastRollingCode);
  if(this->header.version < 4)
    shade->myPos = static_cast<float>(this->readUInt8(255));
  else {
    shade->myPos = this->readFloat(-1);
    shade->myTiltPos = this->readFloat(-1);
  }
  if(shade->myPos > 100 || shade->myPos < 0) shade->myPos = -1;
  if(shade->myTiltPos > 100 || shade->myTiltPos < 0) shade->myTiltPos = -1;
  shade->currentPos = cfgClampPos(this->readFloat(0));
  shade->currentTiltPos = cfgClampPos(this->readFloat(0));
  if(shade->tiltType == tilt_types::none || shade->shadeType != shade_types::blind) {
    shade->myTiltPos = -1;
    shade->currentTiltPos = 0;
    shade->tiltType = tilt_types::none;
  }
  if(this->header.version < 3) {
    shade->currentPos = shade->currentPos * 100;
    shade->currentTiltPos = shade->currentTiltPos * 100;
  }
  shade->target = floor(shade->currentPos);
  shade->tiltTarget = floor(shade->currentTiltPos);
  if(this->header.version >= 9) shade->flipCommands = this->readBool(false);
  if(this->header.version >= 10) shade->flipPosition = this->readBool(false);
  if(this->header.version >= 12) shade->repeats = max(this->readUInt8(1), (uint8_t)1);
  if(this->header.version >= 13) shade->sortOrder = this->readUInt8(shade->getShadeId() - 1);
  else shade->sortOrder = shade->getShadeId() - 1;
  if(this->header.version > 14) {
    shade->gpioUp = this->readUInt8(shade->gpioUp);
    shade->gpioDown = this->readUInt8(shade->gpioDown);
  }
  if(this->header.version > 15)
    shade->gpioMy = this->readUInt8(shade->gpioMy);
  if(this->header.version > 16)
    shade->gpioFlags = this->readUInt8(shade->gpioFlags);
  if(shade->getShadeId() == 255) shade->clear();
  else if(shade->tiltType == tilt_types::tiltonly) {
    shade->myPos = shade->currentPos = shade->target = 100.0f;
  }
  pref.end();
  shade->applyGpioModes();
  if(this->header.version >= 19) shade->roomId = this->readUInt8(0);
  if(this->header.version >= 27) {
    shade->ledFeedback = this->readBool(false);
    // Separate up/down calibration: overrides the single value read above.
    shade->tiltTimeUp = this->readUInt32(shade->tiltTimeUp);
    shade->tiltTimeDown = this->readUInt32(shade->tiltTimeDown);
    shade->tiltFirstOnOpen = this->readBool(shade->tiltFirstOnOpen);
    shade->tiltFirstOnClose = this->readBool(shade->tiltFirstOnClose);
    shade->slackUp = this->readUInt32(shade->slackUp);
    shade->slackDown = this->readUInt32(shade->slackDown);
    shade->outputMode = static_cast<switch_output_t>(this->readUInt8(static_cast<uint8_t>(switch_output_t::latching)));
    shade->pulseTime = this->readUInt16(shade->pulseTime);
    shade->stateVocab = static_cast<switch_vocab_t>(this->readUInt8(static_cast<uint8_t>(switch_vocab_t::onOff)));
    // Guarded by size, not version: a 352-byte record ends at stateVocab, reading one more field
    // would bite into the next record.
    if(this->header.shadeRecordSize >= 356) shade->setupSteps = this->readUInt8(0);
    // Slots 8..15, same size guard. Loop from 0 with braces: the only form
    // check_config_layout.py can unroll.
    if(this->header.shadeRecordSize >= 444) {
      for(uint8_t j = 0; j < SOMFY_EXTRA_LINKED_REMOTES; j++) {
        shade->linkedRemotes[SOMFY_LEGACY_LINKED_REMOTES + j].setRemoteAddress(this->readUInt32(0));
      }
    }
    if(this->header.shadeRecordSize >= 477) this->readString(shade->remoteModel, sizeof(shade->remoteModel));
    if(this->header.shadeRecordSize >= 499) {
      shade->upMidTime = this->readUInt32(0);
      shade->downMidTime = this->readUInt32(0);
    }
    if(this->header.shadeRecordSize >= 524) {
      char favs[25];
      this->readString(favs, 25);
      cfgFavDecode(shade, favs);
    }
    if(this->header.shadeRecordSize >= 530) shade->tiltDeadTime = this->readUInt16(0);
    if(this->header.shadeRecordSize >= 538) {
      const uint8_t steps = this->readUInt8(0);
      const uint8_t extra = this->readUInt8(0);
      shade->setTiltSteps(steps, extra);
    }
  }
  if(this->file.position() != startPos + this->header.shadeRecordSize) {
    DBG_PRINTLN("Reading to end of shade record");
    this->seekChar(CFG_REC_END);
  }
  return true;
}
bool ShadeConfigFile::loadFile(SomfyShadeController *s, const char *filename) {
  bool opened = false;
  if(!this->isOpen()) {
    DBG_PRINTLN("Opening shade config file");
    this->begin(filename, true);
    opened = true;
  }
  if(!this->validate()) {
    Serial.println("Shade config file invalid!");
    if(opened) this->end();
    return false;
  }
  for(uint8_t i = 0; i < this->header.roomRecords;i++) {
    this->readRoomRecord(&s->rooms[i]);
  }
  if(this->header.roomRecords < SOMFY_MAX_ROOMS) {
    uint8_t ndx = this->header.roomRecords;
    // Clear out any positions that are not in the shade file.
    while(ndx < SOMFY_MAX_ROOMS) {
      ((SomfyRoom *)&s->rooms[ndx++])->clear();
    }
  }
  
  for(uint8_t i = 0; i < this->header.shadeRecords; i++) {
    this->readShadeRecord(&s->shades[i]);
  }
  if(this->header.shadeRecords < SOMFY_MAX_SHADES) {
    uint8_t ndx = this->header.shadeRecords;
    // Clear out any positions that are not in the shade file.
    while(ndx < SOMFY_MAX_SHADES) {
      ((SomfyShade *)&s->shades[ndx++])->clear();
    }
  }
  for(uint8_t i = 0; i < this->header.groupRecords; i++) {
    this->readGroupRecord(&s->groups[i]);
  }
  if(this->header.groupRecords < SOMFY_MAX_GROUPS) {
    uint8_t ndx = this->header.groupRecords;
    // Clear out any positions that are not in the shade file.
    while(ndx < SOMFY_MAX_GROUPS) {
      ((SomfyGroup *)&s->groups[ndx++])->clear();
    }
  }
  if(this->header.repeaterRecords > 0) {
    memset(s->repeaters, 0x00, sizeof(uint32_t) * SOMFY_MAX_REPEATERS);
    for(uint8_t i = 0; i < this->header.repeaterRecords; i++)
      this->readRepeaterRecord(s);
  }
  this->readListenerBlock(s, false);
  this->readRepeaterNameBlock(s);
  this->readRemoteNameBlock(s);
  if(opened) {
    DBG_PRINTLN("Closing shade config file");
    this->end();
  }
  return true;
}
bool ShadeConfigFile::writeGroupRecord(SomfyGroup *group) {
  this->writeUInt8(group->getGroupId());
  this->writeUInt8(static_cast<uint8_t>(group->groupType));
  this->writeUInt32(group->getRemoteAddress());
  this->writeString(group->name, sizeof(group->name));
  this->writeUInt8(static_cast<uint8_t>(group->proto));
  this->writeUInt8(group->bitLength);
  for(uint8_t j = 0; j < SOMFY_MAX_GROUPED_SHADES; j++) {
    this->writeUInt8(group->linkedShades[j]);
  }
  this->writeUInt8(group->repeats);
  this->writeUInt8(group->sortOrder);
  this->writeBool(group->flipCommands);
  this->writeUInt8(group->roomId);
  this->writeUInt16(group->lastRollingCode);
  this->writeBool(group->ledFeedback);
  this->writeString(group->remoteModel, sizeof(group->remoteModel));
  this->writeUInt32(group->pairedShades, CFG_REC_END);
  return true;
}
bool ShadeConfigFile::writeRepeaterRecord(SomfyShadeController *s) {
  for(uint8_t i = 0; i < SOMFY_MAX_REPEATERS; i++) {
    this->writeUInt32(s->repeaters[i], i == SOMFY_MAX_REPEATERS - 1 ? CFG_REC_END : CFG_VALUE_SEP);
  }
  return true;
}
bool ShadeConfigFile::writeRoomRecord(SomfyRoom *room) {
  this->writeUInt8(room->roomId);
  this->writeString(room->name, sizeof(room->name));
  this->writeUInt8(room->sortOrder, CFG_REC_END);
  return true;
}
static void cfgFavEncode(const SomfyShade *shade, char *out) {
  for(uint8_t i = 0; i < SOMFY_MAX_FAVS * 2; i++)
    snprintf(out + i * 2, 3, "%02X", i < SOMFY_MAX_FAVS ? shade->favPos[i] : shade->favTilt[i - SOMFY_MAX_FAVS]);
}
bool ShadeConfigFile::writeShadeRecord(SomfyShade *shade) {
  if(shade->tiltType == tilt_types::none || shade->shadeType != shade_types::blind) {
    shade->myTiltPos = -1;
    shade->currentTiltPos = 0;
    shade->tiltType = tilt_types::none;
  }
  this->writeUInt8(shade->getShadeId());
  this->writeBool(shade->paired);
  this->writeUInt8(static_cast<uint8_t>(shade->shadeType));
  this->writeUInt32(shade->getRemoteAddress());
  this->writeString(shade->name, sizeof(shade->name));
  this->writeUInt8(static_cast<uint8_t>(shade->tiltType));
  this->writeUInt8(static_cast<uint8_t>(shade->proto));
  this->writeUInt8(shade->bitLength);
  this->writeUInt32(shade->upTime);
  this->writeUInt32(shade->downTime);
  this->writeUInt32(shade->tiltTimeDown);
  this->writeUInt16(shade->stepSize);
  for(uint8_t j = 0; j < SOMFY_LEGACY_LINKED_REMOTES; j++) {
    this->writeUInt32(shade->linkedRemotes[j].getRemoteAddress());
  }
  this->writeUInt16(shade->lastRollingCode);
  if(shade->getShadeId() != 255) {
    this->writeUInt8(shade->flags & 0xFF);
    this->writeFloat(shade->myPos, 5);
    this->writeFloat(shade->myTiltPos, 5);
    this->writeFloat(shade->currentPos, 5);
    this->writeFloat(shade->currentTiltPos, 5);
  }
  else {
    // Make sure that we write cleared values when the shade is deleted.
    this->writeUInt8(0);
    this->writeFloat(-1.0f, 5); // MyPos
    this->writeFloat(-1.0f, 5); // MyTiltPos
    this->writeFloat(0.0f, 5);  // currentPos
    this->writeFloat(0.0f, 5); // currentTiltPos
  }
  this->writeBool(shade->flipCommands);
  this->writeBool(shade->flipPosition);
  this->writeUInt8(shade->repeats);
  this->writeUInt8(shade->sortOrder);
  this->writeUInt8(shade->gpioUp);
  this->writeUInt8(shade->gpioDown);
  this->writeUInt8(shade->gpioMy);
  this->writeUInt8(shade->gpioFlags);
  this->writeUInt8(shade->roomId);
  this->writeBool(shade->ledFeedback);
  this->writeUInt32(shade->tiltTimeUp);
  this->writeUInt32(shade->tiltTimeDown);
  this->writeBool(shade->tiltFirstOnOpen);
  this->writeBool(shade->tiltFirstOnClose);
  this->writeUInt32(shade->slackUp);
  this->writeUInt32(shade->slackDown);
  // v3 fields go to the version-27 block rather than a new version: 27 was never released (26 is
  // v2.6.2), so there is no compat boundary inside it. The record-end token moves to the last field.
  this->writeUInt8(static_cast<uint8_t>(shade->outputMode));
  this->writeUInt16(shade->pulseTime);
  this->writeUInt8(static_cast<uint8_t>(shade->stateVocab));
  this->writeUInt8(shade->setupSteps);
  for(uint8_t j = 0; j < SOMFY_EXTRA_LINKED_REMOTES; j++) {
    this->writeUInt32(shade->linkedRemotes[SOMFY_LEGACY_LINKED_REMOTES + j].getRemoteAddress());
  }
  this->writeString(shade->remoteModel, sizeof(shade->remoteModel));
  this->writeUInt32(shade->upMidTime);
  this->writeUInt32(shade->downMidTime);
  char favs[25];
  cfgFavEncode(shade, favs);
  this->writeString(favs, 25);
  this->writeUInt16(shade->tiltDeadTime);
  this->writeUInt8(shade->tiltSteps);
  this->writeUInt8(shade->tiltExtraSteps, CFG_REC_END);
  return true;
}
bool ShadeConfigFile::exists() {
  fs::FS &fs = CfgStore::fsFor("/shades.cfg");
  return fs.exists("/shades.cfg") || fs.exists("/shades.cfg.bak");
}



bool ScheduleConfigFile::begin(bool readOnly) { return this->begin("/schedules.cfg", readOnly); }
bool ScheduleConfigFile::begin(const char *filename, bool readOnly) { return ConfigFile::begin(filename, readOnly); }
bool ScheduleConfigFile::end() { return ConfigFile::end(); }
bool ScheduleConfigFile::exists() {
  fs::FS &fs = CfgStore::fsFor("/schedules.cfg");
  return fs.exists("/schedules.cfg") || fs.exists("/schedules.cfg.bak");
}

bool ConfigFile::writeScheduleRecord(ScheduleRule *rule) {
  this->writeUInt8(rule->getId());
  this->writeString(rule->name, sizeof(rule->name));
  this->writeUInt8(rule->dayMask);
  this->writeUInt8(rule->hour);
  this->writeUInt8(rule->minute);
  this->writeUInt8(static_cast<uint8_t>(rule->targetType));
  this->writeUInt8(rule->targetId);
  this->writeUInt8(rule->targetPos);
  this->writeInt8(rule->targetTilt);
  this->writeBool(rule->enabled);
  this->writeUInt8(rule->retries);
  this->writeUInt8(static_cast<uint8_t>(rule->positionMode));
  this->writeUInt8(static_cast<uint8_t>(rule->timeRef));
  this->writeInt16(rule->sunOffset, CFG_REC_END);
  return true;
}
bool ConfigFile::readScheduleRecord(ScheduleRule *rule) {
  uint32_t startPos = this->file.position();
  rule->setId(this->readUInt8(255));
  this->readString(rule->name, sizeof(rule->name));
  rule->dayMask = this->readUInt8(0);
  rule->hour = this->readUInt8(0);
  rule->minute = this->readUInt8(0);
  rule->targetType = static_cast<schedule_target_t>(this->readUInt8(0));
  rule->targetId = this->readUInt8(255);
  rule->targetPos = this->readUInt8(0);
  rule->targetTilt = this->readInt8(-1);
  rule->enabled = this->readBool(true);
  rule->retries = this->readUInt8(0);
  rule->positionMode = static_cast<schedule_position_mode_t>(this->readUInt8(0));
  rule->timeRef = static_cast<schedule_time_ref_t>(this->readUInt8(0));
  rule->sunOffset = this->readInt16(0);
  rule->sanitize();
  if(this->file.position() != startPos + SCHEDULE_REC_SIZE) {
    DBG_PRINTLN("Reading to end of schedule record");
    this->seekChar(CFG_REC_END);
  }
  return true;
}
bool ScheduleConfigFile::save(ScheduleController *s) {
  this->writeUInt8(SCHEDULE_HDR_VER);
  this->writeUInt16(SCHEDULE_REC_SIZE);
  this->writeUInt8(s->scheduleCount(), CFG_REC_END);
  for(uint8_t i = 0; i < SOMFY_MAX_SCHEDULES; i++) {
    ScheduleRule *rule = &s->schedules[i];
    if(rule->getId() != 255) this->writeScheduleRecord(rule);
  }
  return true;
}
bool ScheduleConfigFile::loadFile(ScheduleController *s, const char *filename) {
  if(!this->begin(filename, true)) return false;
  uint8_t version = this->readUInt8(0);
  uint16_t recSize = this->readUInt16(0);
  uint8_t recCount = this->readUInt8(0);
  // 60 = size of the first format (dayMask..enabled): below that the header is not ours.
  if(version < 1 || recSize < 60) { this->end(); return false; }
  for(uint8_t i = 0; i < recCount && i < SOMFY_MAX_SCHEDULES; i++) {
    this->readScheduleRecord(&s->schedules[i]);
  }
  this->end();
  return true;
}
bool ScheduleConfigFile::load(ScheduleController *s, const char *filename) {
  ScheduleConfigFile file;
  if(file.loadFile(s, filename) || strcmp(filename, "/schedules.cfg") != 0) return true;
  Serial.println("[CFG] schedules.cfg unreadable, falling back to schedules.cfg.bak");
  ScheduleConfigFile bak;
  bool success = bak.loadFile(s, "/schedules.cfg.bak");
  if(success) s->isDirty = true;
  return success;
}

bool SceneConfigFile::begin(bool readOnly) { return ConfigFile::begin("/scenes.cfg", readOnly); }
bool SceneConfigFile::exists() {
  fs::FS &fs = CfgStore::fsFor("/scenes.cfg");
  return fs.exists("/scenes.cfg") || fs.exists("/scenes.cfg.bak");
}
bool ConfigFile::writeSceneRecord(SomfyScene *scene) {
  this->writeUInt8(scene->getId());
  this->writeString(scene->name, sizeof(scene->name));
  this->writeUInt8(scene->roomId);
  for(uint8_t j = 0; j < SCENE_MAX_STEPS; j++) {
    this->writeUInt8(scene->steps[j].shadeId);
    this->writeUInt8(static_cast<uint8_t>(scene->steps[j].mode));
    this->writeUInt8(scene->steps[j].pos);
    this->writeInt8(scene->steps[j].tilt);
  }
  this->writeUInt8(scene->flags);
  this->writeUInt8(scene->sortOrder, CFG_REC_END);
  return true;
}
bool ConfigFile::readSceneRecord(SomfyScene *scene, uint16_t recSize) {
  uint32_t startPos = this->file.position();
  scene->setId(this->readUInt8(255));
  this->readString(scene->name, sizeof(scene->name));
  scene->roomId = this->readUInt8(0);
  for(uint8_t j = 0; j < SCENE_MAX_STEPS; j++) {
    scene->steps[j].shadeId = this->readUInt8(0);
    scene->steps[j].mode = static_cast<scene_step_mode_t>(this->readUInt8(0));
    scene->steps[j].pos = this->readUInt8(0);
    scene->steps[j].tilt = this->readInt8(-1);
  }
  scene->flags = this->readUInt8(SCENE_FLAG_DASH);
  if(!this->atRecordEnd()) scene->sortOrder = this->readUInt8(0);
  if(this->file.position() != startPos + recSize) this->seekChar(CFG_REC_END);
  if(scene->getId() == 0 || scene->getId() >= SOMFY_MAX_SCENES) scene->clear();
  else scene->sanitize();
  return true;
}
bool SceneConfigFile::save(SceneController *s) {
  this->writeUInt8(SCENE_HDR_VER);
  this->writeUInt16(SCENE_REC_SIZE);
  this->writeUInt8(s->sceneCount(), CFG_REC_END);
  for(uint8_t i = 0; i < SOMFY_MAX_SCENES; i++) {
    if(s->scenes[i].getId() != 255) this->writeSceneRecord(&s->scenes[i]);
  }
  return true;
}
bool SceneConfigFile::loadFile(SceneController *s, const char *filename) {
  if(!ConfigFile::begin(filename, true)) return false;
  uint8_t version = this->readUInt8(0);
  uint16_t recSize = this->readUInt16(0);
  uint8_t recCount = this->readUInt8(0);
  if(version < 1 || version > SCENE_HDR_VER) { this->end(); return false; }
  for(uint8_t i = 0; i < recCount && i < SOMFY_MAX_SCENES; i++) this->readSceneRecord(&s->scenes[i], recSize);
  this->end();
  return true;
}
bool SceneConfigFile::load(SceneController *s, const char *filename) {
  SceneConfigFile file;
  if(file.loadFile(s, filename)) return true;
  Serial.println("[CFG] scenes.cfg unreadable, falling back to scenes.cfg.bak");
  for(uint8_t i = 0; i < SOMFY_MAX_SCENES; i++) s->scenes[i].clear();
  SceneConfigFile bak;
  bool success = bak.loadFile(s, "/scenes.cfg.bak");
  if(success) s->isDirty = true;
  return success;
}

bool ShadeConfigFile::readScheduleBlock() {
  uint32_t pos = this->file.position();
  uint32_t size = this->file.size();
  bool present = false;
  uint8_t count = 0;
  if(size >= pos + 14) {
    uint8_t version = this->readUInt8(0);
    uint16_t recSize = this->readUInt16(0);
    uint8_t recCount = this->readUInt8(255);
    if(version > 0 && version <= SCHEDULE_HDR_VER && recSize > 0 && recSize <= 255 && recCount <= SOMFY_MAX_SCHEDULES) {
      present = true;
      count = recCount;
    }
    else {
      Serial.printf("[CFG] schedules block unreadable (version %u, size %u, count %u) -- skipped\n",
        (unsigned)version, (unsigned)recSize, (unsigned)recCount);
      this->file.seek(pos, SeekSet);
    }
  }
  schedule.lock();
  for(uint8_t i = 0; i < SOMFY_MAX_SCHEDULES; i++) schedule.schedules[i].clear();
  if(present) {
    for(uint8_t i = 0; i < count; i++) this->readScheduleRecord(&schedule.schedules[i]);
  }
  else {
    Serial.println("[CFG] backup has no schedules block -- device schedules cleared");
  }
  schedule.isDirty = true;
  schedule.unlock();
  schedule.commit();
  DBG_PRINTF("Restored %u schedule(s)\n", (unsigned)count);
  return true;
}
// Same header as the schedules block (version, size, count: 14 bytes); each schedule line is
// then skipped by its delimiter, not by the declared size.
bool ShadeConfigFile::skipScheduleBlock() {
  uint32_t pos = this->file.position();
  if(this->file.size() < pos + 14) return true;
  uint8_t version = this->readUInt8(0);
  uint16_t recSize = this->readUInt16(0);
  uint8_t recCount = this->readUInt8(255);
  if(version == 0 || version > SCHEDULE_HDR_VER || recSize == 0 || recSize > 255 || recCount > SOMFY_MAX_SCHEDULES) {
    this->file.seek(pos, SeekSet);
    return false;
  }
  for(uint8_t i = 0; i < recCount; i++) {
    if(!this->seekChar(CFG_REC_END)) return false;
  }
  return true;
}
// Standalone block at the END of the file rather than header fields: SHADE_HDR_SIZE and the
// validate() position check stay intact, and a reader unaware of it stops before it. In shades.cfg
// it follows the repeater record; in a positional backup, the schedules block.
bool ShadeConfigFile::writeListenerBlock(SomfyShadeController *s) {
  this->writeUInt8(LISTENER_HDR_VER);
  this->writeUInt16(LISTENER_REC_SIZE);
  this->writeUInt8(s->listenerCount(), CFG_REC_END);
  for(uint8_t i = 0; i < SOMFY_MAX_LISTENERS; i++) {
    somfy_listener_t *l = &s->listeners[i];
    if(l->address == 0) continue;
    this->writeUInt32(l->address);
    this->writeString(l->name, sizeof(l->name), CFG_REC_END);
  }
  return true;
}
// `restoring` false (loading shades.cfg): the file wins, a missing block means an empty list.
// True (restore): an older backup has no block, and the device list is kept.
bool ShadeConfigFile::readListenerBlock(SomfyShadeController *s, bool restoring) {
  uint32_t pos = this->file.position();
  bool present = false;
  uint8_t count = 0;
  uint16_t recSize = 0;
  if(this->header.version >= 27 && this->file.size() >= pos + 14) {
    uint8_t version = this->readUInt8(0);
    recSize = this->readUInt16(0);
    uint8_t recCount = this->readUInt8(255);
    if(version > 0 && version <= LISTENER_HDR_VER && recSize > 0 && recSize <= 255 && recCount <= SOMFY_MAX_LISTENERS) {
      present = true;
      count = recCount;
    }
    else {
      Serial.printf("[CFG] listened-remotes block unreadable (version %u, size %u, count %u) -- skipped\n",
        (unsigned)version, (unsigned)recSize, (unsigned)recCount);
      this->file.seek(pos, SeekSet);
    }
  }
  if(!present && restoring) {
    Serial.println("[CFG] backup has no listened-remotes block -- device list kept");
    return true;
  }
  // linkListener() marks the config dirty: pointless on a plain load of what is already in flash.
  bool wasDirty = s->isDirty;
  for(uint8_t i = 0; i < SOMFY_MAX_LISTENERS; i++) s->listeners[i] = somfy_listener_t();
  for(uint8_t i = 0; i < count; i++) {
    uint32_t startPos = this->file.position();
    uint32_t address = this->readUInt32(0);
    char name[sizeof(somfy_listener_t::name)];
    this->readString(name, sizeof(name));
    if(this->file.position() != startPos + recSize) this->seekChar(CFG_REC_END);
    // Through linkListener() so its rejections (duplicate, repeater, a device's own address) also
    // apply to a forged file or a backup from another device.
    if(address != 0) s->linkListener(address, name);
  }
  s->isDirty = restoring ? true : wasDirty;
  DBG_PRINTF("Loaded %u listener(s)\n", (unsigned)s->listenerCount());
  return true;
}
bool ShadeConfigFile::skipListenerBlock() {
  uint32_t pos = this->file.position();
  if(this->header.version < 27 || this->file.size() < pos + 14) return true;
  uint8_t version = this->readUInt8(0);
  uint16_t recSize = this->readUInt16(0);
  uint8_t recCount = this->readUInt8(255);
  if(version == 0 || version > LISTENER_HDR_VER || recSize == 0 || recSize > 255 || recCount > SOMFY_MAX_LISTENERS) {
    this->file.seek(pos, SeekSet);
    return false;
  }
  for(uint8_t i = 0; i < recCount; i++) {
    if(!this->seekChar(CFG_REC_END)) return false;
  }
  return true;
}
// Repeater names: separate block after the listened remotes, not a field in the fixed-size
// repeater record. Only named repeaters are written; names match by address, not by index.
bool ShadeConfigFile::writeRepeaterNameBlock(SomfyShadeController *s) {
  uint8_t count = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_REPEATERS; i++)
    if(s->repeaters[i] != 0 && s->repeaterNames[i][0]) count++;
  this->writeUInt8(REPEATER_NAME_HDR_VER);
  this->writeUInt16(REPEATER_NAME_REC_SIZE);
  this->writeUInt8(count, CFG_REC_END);
  for(uint8_t i = 0; i < SOMFY_MAX_REPEATERS; i++) {
    if(s->repeaters[i] == 0 || !s->repeaterNames[i][0]) continue;
    this->writeUInt32(s->repeaters[i]);
    this->writeString(s->repeaterNames[i], sizeof(s->repeaterNames[i]), CFG_REC_END);
  }
  return true;
}
// Linked remote names: last block, same shape as the repeater names. Not read by restoreFile():
// positional backups (generations 25 to 27) lack it, and a skipped earlier block would shift it.
bool ShadeConfigFile::writeRemoteNameBlock(SomfyShadeController *s) {
  uint8_t count = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_REMOTE_NAMES; i++)
    if(s->remoteNames[i].address != 0 && s->remoteNames[i].name[0] && s->isLinkedRemote(s->remoteNames[i].address)) count++;
  this->writeUInt8(REMOTE_NAME_HDR_VER);
  this->writeUInt16(REMOTE_NAME_REC_SIZE);
  this->writeUInt8(count, CFG_REC_END);
  for(uint8_t i = 0; i < SOMFY_MAX_REMOTE_NAMES; i++) {
    somfy_remote_name_t *r = &s->remoteNames[i];
    if(r->address == 0 || !r->name[0] || !s->isLinkedRemote(r->address)) continue;
    this->writeUInt32(r->address);
    this->writeString(r->name, sizeof(r->name), CFG_REC_END);
  }
  return true;
}
bool ShadeConfigFile::readRemoteNameBlock(SomfyShadeController *s) {
  for(uint8_t i = 0; i < SOMFY_MAX_REMOTE_NAMES; i++) s->remoteNames[i] = somfy_remote_name_t();
  uint32_t pos = this->file.position();
  if(this->header.version < 27 || this->file.size() < pos + 14) return true;
  uint8_t version = this->readUInt8(0);
  uint16_t recSize = this->readUInt16(0);
  uint8_t recCount = this->readUInt8(255);
  if(version == 0 || version > REMOTE_NAME_HDR_VER || recSize == 0 || recSize > 255 || recCount > SOMFY_MAX_REMOTE_NAMES) {
    Serial.printf("[CFG] remote names block unreadable (version %u, size %u, count %u) -- skipped\n",
      (unsigned)version, (unsigned)recSize, (unsigned)recCount);
    this->file.seek(pos, SeekSet);
    return false;
  }
  bool wasDirty = s->isDirty;
  for(uint8_t i = 0; i < recCount; i++) {
    uint32_t startPos = this->file.position();
    uint32_t address = this->readUInt32(0);
    char name[sizeof(s->remoteNames[0].name)];
    this->readString(name, sizeof(name));
    if(this->file.position() != startPos + recSize) this->seekChar(CFG_REC_END);
    s->renameRemote(address, name);
  }
  s->isDirty = wasDirty;
  return true;
}
bool ShadeConfigFile::readRepeaterNameBlock(SomfyShadeController *s) {
  uint32_t pos = this->file.position();
  if(this->header.version < 27 || this->file.size() < pos + 14) return true;
  uint8_t version = this->readUInt8(0);
  uint16_t recSize = this->readUInt16(0);
  uint8_t recCount = this->readUInt8(255);
  if(version == 0 || version > REPEATER_NAME_HDR_VER || recSize == 0 || recSize > 255 || recCount > SOMFY_MAX_REPEATERS) {
    Serial.printf("[CFG] repeater names block unreadable (version %u, size %u, count %u) -- skipped\n",
      (unsigned)version, (unsigned)recSize, (unsigned)recCount);
    this->file.seek(pos, SeekSet);
    return false;
  }
  bool wasDirty = s->isDirty;
  for(uint8_t i = 0; i < recCount; i++) {
    uint32_t startPos = this->file.position();
    uint32_t address = this->readUInt32(0);
    char name[sizeof(s->repeaterNames[0])];
    this->readString(name, sizeof(name));
    if(this->file.position() != startPos + recSize) this->seekChar(CFG_REC_END);
    s->renameRepeater(address, name);
  }
  // On restore, opts.repeaters already marked the config dirty; on load there is nothing to write.
  s->isDirty = wasDirty;
  return true;
}
