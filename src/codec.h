#pragma once
#include "exception.h"
#include "utils.h"
#include <lexbor/encoding/encoding.h>
#include <stdexcept>

namespace lexbor {

inline const lxb_encoding_data_t *encoding_data(lxb_encoding_t id) {
  return lxb_encoding_data(id);
}

inline const lxb_encoding_data_t *
encoding_data_by_name(const string_view name) {
  return lxb_encoding_data_by_pre_name(
      reinterpret_cast<const lxb_char_t *>(name.data()), name.size());
}

// Decodes bytes into code points.
class decoder {
  const lxb_encoding_data_t *m_enc = nullptr;
  lxb_encoding_decode_t m_dec{};

public:
  void init(const lxb_encoding_data_t *encoding, lxb_codepoint_t *cps,
            size_t cps_len) {
    m_enc = encoding;
    auto status = lxb_encoding_decode_init(&m_dec, encoding, cps, cps_len);
    if (status != LXB_STATUS_OK)
      throw exception(status);
  }

  void replace_set(const lxb_codepoint_t *buf, size_t len) {
    auto status = lxb_encoding_decode_replace_set(&m_dec, buf, len);
    if (status != LXB_STATUS_OK)
      throw exception(status);
  }

  // Advances *data. Returns LXB_STATUS_SMALL_BUFFER when cps buffer filled.
  lxb_status_t decode(const lxb_char_t **data, const lxb_char_t *end) {
    return m_enc->decode(&m_dec, data, end);
  }

  size_t buf_used() { return lxb_encoding_decode_buf_used(&m_dec); }
  void buf_used_set(size_t n) { lxb_encoding_decode_buf_used_set(&m_dec, n); }
  lxb_status_t finish() { return lxb_encoding_decode_finish(&m_dec); }

  // Single-code-point mode: no output buffer.
  void init_single(const lxb_encoding_data_t *encoding) {
    m_enc = encoding;
    auto status = lxb_encoding_decode_init_single(&m_dec, encoding);
    if (status != LXB_STATUS_OK)
      throw exception(status);
  }
  lxb_codepoint_t decode_single(const lxb_char_t **data,
                                const lxb_char_t *end) {
    return m_enc->decode_single(&m_dec, data, end);
  }
};

// Encodes code points into bytes.
class encoder {
  const lxb_encoding_data_t *m_enc = nullptr;
  lxb_encoding_encode_t m_e{};

public:
  void init(const lxb_encoding_data_t *encoding, lxb_char_t *buf,
            size_t size) {
    m_enc = encoding;
    auto status = lxb_encoding_encode_init(&m_e, encoding, buf, size);
    if (status != LXB_STATUS_OK)
      throw exception(status);
  }

  // Advances *cps_ref.
  lxb_status_t encode(const lxb_codepoint_t **cps_ref,
                      const lxb_codepoint_t *end) {
    return m_enc->encode(&m_e, cps_ref, end);
  }

  size_t buf_used() { return lxb_encoding_encode_buf_used(&m_e); }
  void buf_used_set(size_t n) { lxb_encoding_encode_buf_used_set(&m_e, n); }
  lxb_status_t finish() { return lxb_encoding_encode_finish(&m_e); }

  void replace_set(const lxb_char_t *buf, size_t len) {
    auto status = lxb_encoding_encode_replace_set(&m_e, buf, len);
    if (status != LXB_STATUS_OK)
      throw exception(status);
  }

  void init_single(const lxb_encoding_data_t *encoding) {
    m_enc = encoding;
    auto status = lxb_encoding_encode_init_single(&m_e, encoding);
    if (status != LXB_STATUS_OK)
      throw exception(status);
  }

  // Single-code-point mode: writes at *data, returns bytes written or < 0.
  int8_t encode_single(const lxb_codepoint_t cp, lxb_char_t **data,
                       const lxb_char_t *end) {
    return m_enc->encode_single(&m_e, data, end, cp);
  }
};

} // namespace lexbor