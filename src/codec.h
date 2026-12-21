#pragma once
#include "exception.h"
#include "utils.h"
#include <lexbor/encoding/encoding.h>
#include <stdexcept>

namespace lexbor {

enum class encoding_id : unsigned char {
  default_ = LXB_ENCODING_DEFAULT,
  auto_ = LXB_ENCODING_AUTO,
  undefined = LXB_ENCODING_UNDEFINED,
  big5 = LXB_ENCODING_BIG5,
  euc_jp = LXB_ENCODING_EUC_JP,
  euc_kr = LXB_ENCODING_EUC_KR,
  gbk = LXB_ENCODING_GBK,
  ibm866 = LXB_ENCODING_IBM866,
  iso_2022_jp = LXB_ENCODING_ISO_2022_JP,
  iso_8859_10 = LXB_ENCODING_ISO_8859_10,
  iso_8859_13 = LXB_ENCODING_ISO_8859_13,
  iso_8859_14 = LXB_ENCODING_ISO_8859_14,
  iso_8859_15 = LXB_ENCODING_ISO_8859_15,
  iso_8859_16 = LXB_ENCODING_ISO_8859_16,
  iso_8859_2 = LXB_ENCODING_ISO_8859_2,
  iso_8859_3 = LXB_ENCODING_ISO_8859_3,
  iso_8859_4 = LXB_ENCODING_ISO_8859_4,
  iso_8859_5 = LXB_ENCODING_ISO_8859_5,
  iso_8859_6 = LXB_ENCODING_ISO_8859_6,
  iso_8859_7 = LXB_ENCODING_ISO_8859_7,
  iso_8859_8 = LXB_ENCODING_ISO_8859_8,
  iso_8859_8_i = LXB_ENCODING_ISO_8859_8_I,
  koi8_r = LXB_ENCODING_KOI8_R,
  koi8_u = LXB_ENCODING_KOI8_U,
  shift_jis = LXB_ENCODING_SHIFT_JIS,
  utf_16be = LXB_ENCODING_UTF_16BE,
  utf_16le = LXB_ENCODING_UTF_16LE,
  utf_8 = LXB_ENCODING_UTF_8,
  gb18030 = LXB_ENCODING_GB18030,
  macintosh = LXB_ENCODING_MACINTOSH,
  replacement = LXB_ENCODING_REPLACEMENT,
  windows_1250 = LXB_ENCODING_WINDOWS_1250,
  windows_1251 = LXB_ENCODING_WINDOWS_1251,
  windows_1252 = LXB_ENCODING_WINDOWS_1252,
  windows_1253 = LXB_ENCODING_WINDOWS_1253,
  windows_1254 = LXB_ENCODING_WINDOWS_1254,
  windows_1255 = LXB_ENCODING_WINDOWS_1255,
  windows_1256 = LXB_ENCODING_WINDOWS_1256,
  windows_1257 = LXB_ENCODING_WINDOWS_1257,
  windows_1258 = LXB_ENCODING_WINDOWS_1258,
  windows_874 = LXB_ENCODING_WINDOWS_874,
  x_mac_cyrillic = LXB_ENCODING_X_MAC_CYRILLIC,
  x_user_defined = LXB_ENCODING_X_USER_DEFINED,
};

// C++ enum overload: same values, IDE-completable.
inline const lxb_encoding_data_t *encoding_data(encoding_id e) {
  return lxb_encoding_data(static_cast<lxb_encoding_t>(e));
}

inline const lxb_encoding_data_t *encoding_data(lxb_encoding_t id) {
  return lxb_encoding_data(id);
}

inline const lxb_encoding_data_t *
encoding_data_by_pre_name(const string_view name) {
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
  [[nodiscard]] lxb_status_t decode(const lxb_char_t **data,
                                    const lxb_char_t *end) {
    return m_enc->decode(&m_dec, data, end);
  }

  size_t buf_used() { return lxb_encoding_decode_buf_used(&m_dec); }
  void buf_used_set(size_t n) { lxb_encoding_decode_buf_used_set(&m_dec, n); }
  [[nodiscard]] lxb_status_t finish() {
    return lxb_encoding_decode_finish(&m_dec);
  }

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
  void init(const lxb_encoding_data_t *encoding, lxb_char_t *buf, size_t size) {
    m_enc = encoding;
    auto status = lxb_encoding_encode_init(&m_e, encoding, buf, size);
    if (status != LXB_STATUS_OK)
      throw exception(status);
  }

  // Advances *cps_ref.
  [[nodiscard]] lxb_status_t encode(const lxb_codepoint_t **cps_ref,
                                    const lxb_codepoint_t *end) {
    return m_enc->encode(&m_e, cps_ref, end);
  }

  size_t buf_used() { return lxb_encoding_encode_buf_used(&m_e); }
  void buf_used_set(size_t n) { lxb_encoding_encode_buf_used_set(&m_e, n); }
  [[nodiscard]] lxb_status_t finish() {
    return lxb_encoding_encode_finish(&m_e);
  }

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
