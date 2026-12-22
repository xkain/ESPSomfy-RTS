// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef webchunkedjson_h
#define webchunkedjson_h
#include <Arduino.h>
#include "WResp.h"

// Chunked JSON response emitter. A JsonAsyncResponse buffers the whole response in one contiguous
// String: a large transient reservation fragments the heap (permanent allocations made meanwhile
// land beyond it), and past it String::concat() reallocates exact-fit on every write; a full
// configuration (32 devices, ~55 KB) exceeds the largest free contiguous block.
//
// AsyncChunkedResponse PULLS: the library asks for the next bytes through a callback (buffer,
// maxLen, index). One item at a time is produced in the buffer below and copied out across calls,
// with carry-over (`sent`) when it does not fit. Peak memory is one item, not the whole response.
// The library handles the HTTP/1.0 fallback itself.

// Sized for the largest serializable item: a full device via SomfyShade::toJSON (~1.3 KB).
// Overflow is not silent, see endItem()'s return value.
//
// WARNING: a GROUP is not one item: SomfyGroup::toJSON nests up to SOMFY_MAX_GROUPED_SHADES device
// references (~205 bytes each), ~6.9 KB worst case. Groups are therefore emitted as SEVERAL items:
// header via SomfyGroup::toJSONHead(), then one device reference per item (CTL_GROUPS and
// DISC_GROUPS in WebSystem.cpp). Any new structure nesting a collection must be split the same
// way: growing this buffer would bring back the contiguous allocation chunking exists to remove.
#define CHUNKED_ITEM_BUF 2048

class ChunkedJsonEmitter {
  private:
    size_t _commaOffset = 0;
  public:
    char item[CHUNKED_ITEM_BUF];
    size_t len = 0;    // bytes used in item
    size_t sent = 0;   // bytes already copied to the library
    JsonFormatter json;

    // Is there carry-over left to drain before producing the next item?
    bool pending() const { return this->sent < this->len; }

    // Copies what fits into the library buffer and returns the number of bytes written.
    size_t flush(uint8_t *buf, size_t maxLen) {
      size_t n = this->len - this->sent;
      if(n > maxLen) n = maxLen;
      memcpy(buf, this->item + this->sent, n);
      this->sent += n;
      return n;
    }

    // Drops the composed item without sending it. Safe until control returns to the pull loop:
    // the copy to the library reads the item only afterwards (pending()/flush()).
    void discardItem() { this->len = 0; this->sent = 0; }

    // Raw structural text (array open/close, final brace...).
    void emitRaw(const char *text) {
      size_t n = strlcpy(this->item, text, sizeof(this->item));
      this->len = (n < sizeof(this->item)) ? n : sizeof(this->item) - 1;
      this->sent = 0;
    }

    // Starts composing an item. Each item uses a freshly initialized JsonFormatter that believes it
    // is at document start, so the separating comma must be added here (`prependComma`).
    JsonFormatter *beginItem(bool prependComma) {
      this->_commaOffset = 0;
      if(prependComma) {
        this->item[0] = ',';
        this->_commaOffset = 1;
      }
      this->json.begin(this->item + this->_commaOffset, sizeof(this->item) - this->_commaOffset);
      return &this->json;
    }

    // Appends raw text AFTER the formatter's item, before endItem(): punctuation the formatter
    // cannot produce because it leaves a structure OPEN across items (opening an array whose
    // elements are emitted one by one, see GRP_HEAD). Overflow is caught by endItem().
    void appendRaw(const char *text) {
      size_t cur = strlen(this->item);
      strlcpy(this->item + cur, text, sizeof(this->item) - cur);
    }

    // Closes the composed item. Returns false if the buffer overflowed: JsonFormatter::_safecat()
    // truncates SILENTLY, which would ship invalid JSON, so the caller must handle it.
    // The verdict comes from the formatter flag, not the length alone: _safecat() writes nothing of
    // a fragment that does not fit, so the buffer is never filled to the last byte. The length test
    // is still needed BESIDE the flag: appendRaw() writes with strlcpy, outside the formatter.
    bool endItem() {
      this->len = this->_commaOffset + strlen(this->item + this->_commaOffset);
      this->sent = 0;
      return !this->json.overflowed() && this->len < sizeof(this->item) - 1;
    }
};
#endif
