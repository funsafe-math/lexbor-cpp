#pragma once
#include "exception.h"
#include "utils.h"
#include <lexbor/punycode/punycode.h>

namespace lexbor {

using punycode_cb_f = lexbor_serialize_cb_f;
using punycode_encode_cb_f = lxb_status_t (*)(const lxb_char_t *data,
                                              size_t len, void *ctx,
                                              bool unchanged);

[[nodiscard]] inline lxb_status_t punycode_decode(const string_view data, punycode_cb_f cb,
                                    void *ctx) {
  return lxb_punycode_decode(reinterpret_cast<const lxb_char_t *>(data.data()),
                             data.size(), cb, ctx);
}

[[nodiscard]] inline lxb_status_t punycode_encode(const string_view data,
                                    punycode_encode_cb_f cb, void *ctx) {
  return lxb_punycode_encode(reinterpret_cast<const lxb_char_t *>(data.data()),
                             data.size(), cb, ctx);
}

} // namespace lexbor
