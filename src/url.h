#pragma once
#include "exception.h"
#include "utils.h"
#include <lexbor/url/url.h>
#include <stdexcept>

namespace lexbor {

class url_parser {
  lxb_url_parser_t m_parser{};

public:
  url_parser() {
    auto status = lxb_url_parser_init(&m_parser, NULL);
    if (status != LXB_STATUS_OK)
      throw exception(status);
  }
  ~url_parser() {
    lxb_url_parser_memory_destroy(&m_parser);
    lxb_url_parser_destroy(&m_parser, false);
  }

  url_parser(const url_parser &) = delete;
  url_parser &operator=(const url_parser &) = delete;

  void clean() { lxb_url_parser_clean(&m_parser); }
  lxb_url_parser_t *get() { return &m_parser; }
};

// Owns lxb_url_t.
class url {
  lxb_url_t *m_url = nullptr;

public:
  static url parse(url_parser &parser, const lxb_url_t *base,
                   const string_view data) {
    auto *res = lxb_url_parse(parser.get(), base,
                              reinterpret_cast<const lxb_char_t *>(data.data()),
                              data.size());
    if (res == nullptr)
      throw std::runtime_error("Failed to parse URL");
    url u;
    u.m_url = res;
    return u;
  }

  url() = default;
  // URL storage lives in the parser's mraw; the parser frees it.
  ~url() = default;

  lxb_url_t *get() const { return m_url; }
  // Release ownership; caller must lxb_url_memory_destroy() or leak.
  lxb_url_t *detach() {
    auto p = m_url;
    m_url = nullptr;
    return p;
  }

  url(const url &) = delete;
  url &operator=(const url &) = delete;
  url(url &&other) noexcept : m_url(other.m_url) { other.m_url = nullptr; }

  [[nodiscard]] lxb_status_t serialize(lexbor_serialize_cb_f cb, void *ctx,
                                       bool unicode = false) const {
    return lxb_url_serialize(m_url, cb, ctx, unicode);
  }
  [[nodiscard]] lxb_status_t scheme(lexbor_serialize_cb_f cb, void *ctx) const {
    return lxb_url_serialize_scheme(m_url, cb, ctx);
  }
  [[nodiscard]] lxb_status_t username(lexbor_serialize_cb_f cb,
                                      void *ctx) const {
    return lxb_url_serialize_username(m_url, cb, ctx);
  }
  [[nodiscard]] lxb_status_t password(lexbor_serialize_cb_f cb,
                                      void *ctx) const {
    return lxb_url_serialize_password(m_url, cb, ctx);
  }
  [[nodiscard]] lxb_status_t port(lexbor_serialize_cb_f cb, void *ctx) const {
    return lxb_url_serialize_port(m_url, cb, ctx);
  }
  [[nodiscard]] lxb_status_t query(lexbor_serialize_cb_f cb, void *ctx) const {
    return lxb_url_serialize_query(m_url, cb, ctx);
  }
  [[nodiscard]] lxb_status_t fragment(lexbor_serialize_cb_f cb,
                                      void *ctx) const {
    return lxb_url_serialize_fragment(m_url, cb, ctx);
  }
  [[nodiscard]] lxb_status_t host(lexbor_serialize_cb_f cb, void *ctx) const {
    return lxb_url_serialize_host(lxb_url_host(m_url), cb, ctx);
  }
  [[nodiscard]] lxb_status_t path(lexbor_serialize_cb_f cb, void *ctx) const {
    return lxb_url_serialize_path(lxb_url_path(m_url), cb, ctx);
  }
};

} // namespace lexbor
