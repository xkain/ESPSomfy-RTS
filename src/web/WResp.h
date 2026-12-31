// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <StreamString.h>
#include <ESPAsyncWebServer.h>
#ifndef wresp_h
#define wresp_h

class JsonFormatter {
  protected:
    char *buff;
    size_t buffSize;
    size_t _cursor = 0;
    bool _headersSent = false;
    uint8_t _objects = 0;
    uint8_t _arrays = 0;
    bool _nocomma = true;
    char _numbuff[25] = {0};
    // Set when a fragment did not fit the fixed buffer: the output is then structurally invalid JSON
    // (dangling brace, orphan comma, unclosed string), not a detectable truncation. Lives in the
    // base class so it covers every writer.
    bool _overflowed = false;
    virtual void _safecat(const char *val, bool escape = false);
    void _appendNumber(const char *name);
  public:
    // Usable without a subclass on a caller-owned buffer: the default _safecat() writes into it
    // with bounded truncation (ChunkedJsonEmitter, NDJSON backup lines).
    void begin(char *buff, size_t buffSize) {
      this->buff = buff;
      this->buffSize = buffSize;
      this->_cursor = 0;
      this->_nocomma = true;
      this->_overflowed = false;
      if(buffSize) this->buff[0] = 0x00;
    }
    // Every caller serializing into a fixed buffer must check this before sending: true means the
    // content is not valid JSON and must not go out as is.
    bool overflowed() const { return this->_overflowed; }
    void escapeString(const char *raw, char *escaped);
    uint32_t calcEscapedLength(const char *raw);
    void beginObject(const char *name = nullptr);
    void endObject();
    void beginArray(const char *name = nullptr);
    void endArray();
    void appendElem(const char *name = nullptr);

    void addElem(const char* val);
    void addElem(float fval);
    void addElem(int8_t nval);
    void addElem(uint8_t nval);
    void addElem(int32_t lval);
    void addElem(uint32_t lval);
    void addElem(bool bval);
    
    void addElem(const char* name, float fval);
    void addElem(const char* name, int8_t nval);
    void addElem(const char* name, uint8_t nval);
    void addElem(const char* name, int32_t lval);
    void addElem(const char* name, uint32_t lval);
    void addElem(const char* name, bool bval);
    void addElem(const char *name, const char *val);
};
// Replaces AsyncResponseStream, which shifts its whole String for each byte it sends: 0.5 s of
// core 0 for 4 KB, and back-to-back requests starve the idle task into a TASK_WDT reboot.
class BodyStream : public AsyncAbstractResponse, public StreamString {
  public:
    BodyStream(const char *contentType, size_t expectedSize);
    bool _sourceValid() const override { return this->_state < RESPONSE_END; }
    size_t _fillBuffer(uint8_t *buf, size_t maxLen) override;
    void sendTo(AsyncWebServerRequest *request);
};
// Writes straight into a BodyStream (a growing StreamString), so no fixed shared buffer can
// overflow.
class JsonAsyncResponse : public JsonFormatter {
  protected:
    void _safecat(const char *val, bool escape = false) override;
  public:
    AsyncWebServerRequest *request = nullptr;
    BodyStream *stream = nullptr;
    // expectedSize is reserved at once in the underlying StreamString. Past it, EVERY _safecat()
    // triggers an exact-fit realloc (String::concat() has no geometric growth on this core),
    // fragmenting the heap. The largest responses (/controller, /discovery) are chunked
    // instead (WebChunkedJson.h).
    void beginResponse(AsyncWebServerRequest *request, size_t expectedSize = 4096);
    void endResponse();
};
// Sends a composed frame to one client slot, or to all (255). Defined in Sockets.cpp.
void sockSendFrame(uint8_t num, const char *payload);

// True if the client slot presented a valid API key at handshake (SocketEmitter::wsEvent,
// WS_EVT_CONNECT) and has not been revoked since. Defined in Sockets.cpp.
bool sockClientAuthorized(uint8_t num);

// Revokes every WebSocket session: clients are dropped on the next main loop pass and must
// handshake again. Call it whenever security settings change, otherwise a session opened with the
// old PIN/password keeps receiving device state while the HTTP token (recomputed per request) is
// already invalid. Safe from any task: only touches two bitmasks, never sockWs.
void sockRevokeAllClients();

class JsonSockEvent : public JsonFormatter {
  protected:
    bool _closed = false;
    // _overflowed lives in JsonFormatter: redeclaring it here would shadow it and the two flags
    // would silently diverge.
    // Sink mode: every write is ignored and nothing is sent. Fallback when no deferred-send slot is
    // free (Sockets.cpp): callers keep calling beginObject()/addElem() without any check and the
    // event is simply lost.
    bool _discard = false;
    void _safecat(const char *val, bool escape = false) override;
  public:
    void beginEvent(const char *evt, char *buff, size_t buffSize);
    // Sets sink mode. No buffer is needed: nothing is written.
    void beginDiscard();
    void endEvent(uint8_t clientNum = 255);
    void closeEvent();
    // Sends already composed content without going through beginEvent(). Used when draining
    // deferred sends: composition happened on another task, only the send runs on the main task.
    void sendComposed(uint8_t clientNum);
    bool isDiscarding() const { return this->_discard; }
};
#endif
