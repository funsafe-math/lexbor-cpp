#pragma once
#include "exception.h"
#include "utils.h"
#include <lexbor/unicode/unicode.h>
#include <stdexcept>

namespace lexbor {

// IDNA host name conversion.
class idna {
  lxb_unicode_idna_t m_idna{};

public:
  idna() {
    auto status = lxb_unicode_idna_init(&m_idna);
    if (status != LXB_STATUS_OK) {
      throw exception(status);
    }
  }
  ~idna() { lxb_unicode_idna_destroy(&m_idna, false); }

  lxb_unicode_idna_t &get_ref() { return m_idna; }

  idna(const idna &) = delete;
  idna &operator=(const idna &) = delete;

  [[nodiscard]] lxb_status_t to_ascii(
      const string_view data, lexbor_serialize_cb_f cb, void *ctx,
      lxb_unicode_idna_flag_t flags = static_cast<lxb_unicode_idna_flag_t>(0)) {
    return lxb_unicode_idna_to_ascii(
        &m_idna, reinterpret_cast<const lxb_char_t *>(data.data()), data.size(),
        cb, ctx, flags);
  }
};

// Unicode normalization (NFC/NFD/NFKC/NFKD).
class normalizer {
  lxb_unicode_normalizer_t *m_uc = nullptr;

public:
  explicit normalizer(lxb_unicode_form_t form) {
    m_uc = lxb_unicode_normalizer_create();
    if (m_uc == nullptr)
      throw std::runtime_error("Failed to create normalizer");
    auto status = lxb_unicode_normalizer_init(m_uc, form);
    if (status != LXB_STATUS_OK) {
      lxb_unicode_normalizer_destroy(m_uc, true);
      throw exception(status);
    }
  }
  ~normalizer() { lxb_unicode_normalizer_destroy(m_uc, true); }

  normalizer(const normalizer &) = delete;
  normalizer &operator=(const normalizer &) = delete;

  [[nodiscard]] lxb_status_t normalize(const string_view data,
                                       lexbor_serialize_cb_f cb, void *ctx,
                                       bool is_last = true) {
    return lxb_unicode_normalize(
        m_uc, reinterpret_cast<const lxb_char_t *>(data.data()), data.size(),
        cb, ctx, is_last);
  }

  [[nodiscard]] lxb_status_t set_form(lxb_unicode_form_t form) {
    return lxb_unicode_normalization_form_set(m_uc, form);
  }
};

} // namespace lexbor
