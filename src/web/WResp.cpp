// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <esp_task_wdt.h>
#include "Utils.h"
#include <math.h>
#include "WResp.h"

// Renders a float into _numbuff (25 bytes), see addElem(float) below.
// An unbounded "%.4f" yields up to ~44 chars (3.4e38) and _numbuff lives on the caller's stack;
// some floats come from the network (radio frequency), so snprintf is mandatory. Two more traps:
//   - NaN/inf render "nan"/"inf", which are not JSON numbers: JSON.parse throws and the whole UI
//     goes down.
//   - a TRUNCATING snprintf leaves a valid but wrong number (1e30 -> "100000000000000001988462"),
//     so fall back to %g when the decimal form does not fit.
static void _fmtFloat(char *buff, size_t size, float fval) {
  if(isnan(fval) || isinf(fval)) { strlcpy(buff, "0", size); return; }
  // %f goes through _dtoa_r, which creates a never-freed per-task cache (176 B) on first use: on
  // async_tcp it was allocated at the top of the heap and split the largest block (~25 KB) until
  // reboot.
  double a = fabs((double)fval);
  if(a < 4.0e5) {
    uint32_t v = (uint32_t)rint(a * 10000.0);
    snprintf(buff, size, "%s%lu.%04lu", fval < 0 && v ? "-" : "", (unsigned long)(v / 10000), (unsigned long)(v % 10000));
    return;
  }
  int n = snprintf(buff, size, "%.4f", fval);
  if(n < 0 || (size_t)n >= size) snprintf(buff, size, "%.6g", fval);
}

void JsonSockEvent::beginEvent(const char *evt, char *buff, size_t buffSize) {
  this->buff = buff;
  this->buffSize = buffSize;
  this->_nocomma = true;
  this->_closed = false;
  this->_overflowed = false;
  this->_discard = false;
  snprintf(this->buff, buffSize, "42[%s,", evt);
  this->_cursor = strlen(this->buff);
}
void JsonSockEvent::beginDiscard() {
  this->buff = nullptr;
  this->buffSize = 0;
  this->_nocomma = true;
  this->_closed = false;
  this->_overflowed = false;
  this->_discard = true;
  this->_cursor = 0;
}
void JsonSockEvent::sendComposed(uint8_t clientNum) {
  // Content already composed and closed by the sending task; only send it. No closeEvent() here:
  // it was done during composition, before the slot was published.
  if(this->_discard || this->_overflowed || !this->buff) return;
  sockSendFrame(clientNum, this->buff);
}
void JsonSockEvent::closeEvent() {
  if(this->_discard) { this->_closed = true; return; }
  if(!this->_closed && !this->_overflowed) {
    if(this->_cursor + 1 < this->buffSize) {
      this->buff[this->_cursor] = ']';
      this->_cursor++;
      this->buff[this->_cursor] = 0x00;
    }
    else {
      // No room left for both the closing bracket and its NUL terminator: sacrifice the
      // last content byte rather than leave the buffer unterminated.
      this->_cursor = this->buffSize - 2;
      this->buff[this->_cursor] = ']';
      this->buff[this->_cursor + 1] = 0x00;
    }
  }
  this->_nocomma = true;
  this->_closed = true;
}
void JsonSockEvent::endEvent(uint8_t num) {
  // Sink mode: no buffer, no server, nothing to close or send, and no error to log (the caller
  // already counts the drop).
  if(this->_discard) return;
  this->closeEvent();
  if(this->_overflowed) {
    // The event payload would not fit in the buffer: sending it would produce truncated/invalid
    // JSON on the client. Drop the whole event instead of corrupting the socket stream.
    Serial.printf("Dropping WebSocket event: exceeded buffer size %u\n", (unsigned)this->buffSize);
    return;
  }
  sockSendFrame(num, this->buff);
}
void JsonSockEvent::_safecat(const char *val, bool escape) {
  // Sink mode: write nothing. This is what makes the shared fallback instance harmless (see
  // g_discardSink in Sockets.cpp).
  if(this->_discard) return;
  if(this->_overflowed) return;
  size_t len = (escape ? this->calcEscapedLength(val) : strlen(val)) + this->_cursor;
  if(escape) len += 2;
  if(len >= this->buffSize) {
    Serial.printf("Socket exceeded buffer size %u - %u\n", (unsigned)this->buffSize, (unsigned)len);
    this->_overflowed = true;
    return;
  }
  if(escape) {
    this->buff[this->_cursor++] = '"';
    this->buff[this->_cursor] = 0x00;
    this->escapeString(val, &this->buff[this->_cursor]);
    this->_cursor += strlen(&this->buff[this->_cursor]);
    this->buff[this->_cursor++] = '"';
    this->buff[this->_cursor] = 0x00;
  }
  else {
    strcpy(&this->buff[this->_cursor], val);
    this->_cursor += strlen(val);
  }
}
BodyStream::BodyStream(const char *contentType, size_t expectedSize) {
  this->_code = 200;
  this->_contentType = contentType;
  this->reserve(expectedSize);
}
size_t BodyStream::_fillBuffer(uint8_t *buf, size_t maxLen) {
  size_t n = min(maxLen, (size_t)this->length() - this->_sentLength);
  memcpy(buf, this->c_str() + this->_sentLength, n);
  return n;
}
void BodyStream::sendTo(AsyncWebServerRequest *request) {
  this->setContentLength(this->length());
  request->send(this);
}
void JsonAsyncResponse::beginResponse(AsyncWebServerRequest *request, size_t expectedSize) {
  this->request = request;
  // See expectedSize in WResp.h: reserved in one block to avoid fragmentation by repeated small
  // realloc() of the underlying StreamString.
  this->stream = new BodyStream("application/json", expectedSize);
  this->_nocomma = true;
}
void JsonAsyncResponse::endResponse() {
  if(this->request && this->stream) this->stream->sendTo(this->request);
}
void JsonAsyncResponse::_safecat(const char *val, bool escape) {
  if(!this->stream) return;
  if(escape) {
    // Exact size (calcEscapedLength), no fixed buffer to overflow; short alloc/free per field.
    uint32_t len = this->calcEscapedLength(val);
    char *escaped = (char *)malloc(len + 1);
    if(!escaped) return;
    escaped[0] = 0x00;
    this->escapeString(val, escaped);
    this->stream->print('"');
    this->stream->print(escaped);
    this->stream->print('"');
    free(escaped);
  }
  else {
    this->stream->print(val);
  }
}

void JsonFormatter::beginObject(const char *name) {
  if(name && strlen(name) > 0) this->appendElem(name);
  else if(!this->_nocomma) this->_safecat(",");
  this->_safecat("{");
  this->_objects++;
  this->_nocomma = true;
}
void JsonFormatter::endObject() {
  this->_safecat("}");
  this->_objects--;
  this->_nocomma = false;
}
void JsonFormatter::beginArray(const char *name) {
  if(name && strlen(name) > 0) this->appendElem(name);
  else if(!this->_nocomma) this->_safecat(",");
  this->_safecat("[");
  this->_arrays++;
  this->_nocomma = true;
}
void JsonFormatter::endArray() {
  this->_safecat("]");
  this->_arrays--;
  this->_nocomma = false;
}

void JsonFormatter::appendElem(const char *name) {
  if(!this->_nocomma) this->_safecat(",");
  if(name && strlen(name) > 0) {
    this->_safecat(name, true);
    this->_safecat(":");
  }
  this->_nocomma = false;
}

void JsonFormatter::addElem(const char *name, const char *val) {
  if(!val) return;
  this->appendElem(name);
  this->_safecat(val, true);
}
void JsonFormatter::addElem(const char *val) { this->addElem(nullptr, val); }
void JsonFormatter::addElem(float fval) { _fmtFloat(this->_numbuff, sizeof(this->_numbuff), fval); this->_appendNumber(nullptr); }
void JsonFormatter::addElem(int8_t nval) { snprintf(this->_numbuff, sizeof(this->_numbuff), "%d", nval); this->_appendNumber(nullptr); }
void JsonFormatter::addElem(uint8_t nval) { snprintf(this->_numbuff, sizeof(this->_numbuff), "%u", nval); this->_appendNumber(nullptr); }
void JsonFormatter::addElem(int32_t nval) { snprintf(this->_numbuff, sizeof(this->_numbuff), "%ld", (long)nval); this->_appendNumber(nullptr); }
void JsonFormatter::addElem(uint32_t nval) { snprintf(this->_numbuff, sizeof(this->_numbuff), "%lu", (unsigned long)nval); this->_appendNumber(nullptr); }

void JsonFormatter::addElem(bool bval) { strcpy(this->_numbuff, bval ? "true" : "false"); this->_appendNumber(nullptr); }

void JsonFormatter::addElem(const char *name, float fval) { _fmtFloat(this->_numbuff, sizeof(this->_numbuff), fval); this->_appendNumber(name); }
void JsonFormatter::addElem(const char *name, int8_t nval) { snprintf(this->_numbuff, sizeof(this->_numbuff), "%d", nval); this->_appendNumber(name); }
void JsonFormatter::addElem(const char *name, uint8_t nval) { snprintf(this->_numbuff, sizeof(this->_numbuff), "%u", nval); this->_appendNumber(name); }
void JsonFormatter::addElem(const char *name, int32_t nval) { snprintf(this->_numbuff, sizeof(this->_numbuff), "%ld", (long)nval); this->_appendNumber(name); }
void JsonFormatter::addElem(const char *name, uint32_t nval) { snprintf(this->_numbuff, sizeof(this->_numbuff), "%lu", (unsigned long)nval); this->_appendNumber(name); }

void JsonFormatter::addElem(const char *name, bool bval) { strcpy(this->_numbuff, bval ? "true" : "false"); this->_appendNumber(name); }

void JsonFormatter::_safecat(const char *val, bool escape) {
  // See _overflowed in WResp.h. Once set, stop writing too: further fragments would only hide a
  // structure that is already broken.
  if(this->_overflowed) return;
  size_t len = (escape ? this->calcEscapedLength(val) : strlen(val)) + this->_cursor;
  if(escape) len += 2;
  if(len >= this->buffSize) {
    this->_overflowed = true;
    Serial.printf("JsonFormatter: buffer overflow (%u bytes), response dropped\n",
      (unsigned)this->buffSize);
    return;
  }
  if(escape) {
    this->buff[this->_cursor++] = '"';
    this->buff[this->_cursor] = 0x00;
    this->escapeString(val, &this->buff[this->_cursor]);
    this->_cursor += strlen(&this->buff[this->_cursor]);
    this->buff[this->_cursor++] = '"';
    this->buff[this->_cursor] = 0x00;
  }
  else {
    strcpy(&this->buff[this->_cursor], val);
    this->_cursor += strlen(val);
  }
}
void JsonFormatter::_appendNumber(const char *name) { this->appendElem(name); this->_safecat(this->_numbuff); } 
// --- INVARIANT: calcEscapedLength() and escapeString() MUST agree to the character.
// The three _safecat() size with the first THEN write with the second, with no further bounds
// check: any divergence is a buffer overflow. Keep them side by side, same test structure, and
// change them together.
//
// Control characters 0x00-0x1F other than \b \f \n \r \t must be escaped (\u00XX, 6 chars):
// otherwise the JSON is invalid (RFC 8259), `JSON.parse()` throws and the whole UI goes down.
// Device/room/group names, scanned SSIDs and MQTT topics are not filtered upstream.
//
// The `unsigned char` cast matters: `char` is SIGNED on xtensa, so every UTF-8 continuation byte
// (0x80-0xBF) is negative and would match a naive `raw[i] < 0x20`, turning every accented
// character into \u00XX sequences.
uint32_t JsonFormatter::calcEscapedLength(const char *raw) {
  uint32_t len = 0;
  const size_t rawLen = strlen(raw);
  for(size_t i = 0; i < rawLen; i++) {
    switch(raw[i]) {
      case '"':
      case '/':
      case '\b':
      case '\f':
      case '\n':
      case '\r':
      case '\t':
      case '\\':
        len += 2;
        break;
      default:
        // Must cover exactly the same set as the `default` of escapeString().
        if((unsigned char)raw[i] < 0x20) len += 6;   // \u00XX
        else len++;
        break;
    }
  }
  return len;
}
// See the INVARIANT on calcEscapedLength() above: same test structure, same character set, same
// lengths. Writes from index 0 of the given buffer.
void JsonFormatter::escapeString(const char *raw, char *escaped) {
  const size_t rawLen = strlen(raw);
  size_t n = 0;
  for(size_t i = 0; i < rawLen; i++) {
    switch(raw[i]) {
      case '"':  escaped[n++] = '\\'; escaped[n++] = '"';  break;
      case '/':  escaped[n++] = '\\'; escaped[n++] = '/';  break;
      case '\b': escaped[n++] = '\\'; escaped[n++] = 'b';  break;
      case '\f': escaped[n++] = '\\'; escaped[n++] = 'f';  break;
      case '\n': escaped[n++] = '\\'; escaped[n++] = 'n';  break;
      case '\r': escaped[n++] = '\\'; escaped[n++] = 'r';  break;
      case '\t': escaped[n++] = '\\'; escaped[n++] = 't';  break;
      case '\\': escaped[n++] = '\\'; escaped[n++] = '\\'; break;
      default:
        if((unsigned char)raw[i] < 0x20) {
          // 6 chars, exactly what calcEscapedLength() counts. The bound is what the caller
          // reserved for this character; the NUL that snprintf adds is overwritten by the next
          // character or the final terminator.
          snprintf(&escaped[n], 7, "\\u%04x", (unsigned char)raw[i]);
          n += 6;
        }
        else escaped[n++] = raw[i];
        break;
    }
  }
  escaped[n] = 0x00;
}
