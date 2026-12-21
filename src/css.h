#pragma once
#include "exception.h"
#include "utils.h"
#include <lexbor/css/css.h>
#include <stdexcept>

namespace lexbor {

// Owns lxb_css_memory_t: arena for parsed CSS structures.
class css_memory {
  lxb_css_memory_t *m_mem = nullptr;

public:
  css_memory(size_t prepare_count = 128) {
    m_mem = lxb_css_memory_create();
    if (m_mem == nullptr)
      throw std::runtime_error("Failed to create CSS memory");
    auto status = lxb_css_memory_init(m_mem, prepare_count);
    if (status != LXB_STATUS_OK) {
      lxb_css_memory_destroy(m_mem, true);
      throw exception(status);
    }
  }
  ~css_memory() { lxb_css_memory_destroy(m_mem, true); }

  css_memory(const css_memory &) = delete;
  css_memory &operator=(const css_memory &) = delete;

  lxb_css_memory_t *get() const { return m_mem; }
};

// Owns lxb_css_parser_t.
class css_parser {
  lxb_css_parser_t *m_parser = nullptr;
  bool m_own_memory = true;

public:
  css_parser() {
    m_parser = lxb_css_parser_create();
    if (m_parser == nullptr)
      throw std::runtime_error("Failed to create CSS parser");
    m_parser->memory = nullptr;
    auto status = lxb_css_parser_init(m_parser, NULL);
    if (status != LXB_STATUS_OK) {
      lxb_css_parser_destroy(m_parser, true);
      throw exception(status);
    }
  }
  ~css_parser() {
    if (m_own_memory && m_parser->memory != nullptr) {
      lxb_css_memory_destroy(m_parser->memory, true);
    }
    lxb_css_parser_destroy(m_parser, true);
  }

  css_parser(const css_parser &) = delete;
  css_parser &operator=(const css_parser &) = delete;

  lxb_status_t status() const { return m_parser->status; }
  lxb_css_log_t *log() const { return lxb_css_parser_log(m_parser); }
  lxb_css_parser_t *get() const { return m_parser; }

  void memory_set(css_memory &mem) {
    m_own_memory = false;
    m_parser->memory = mem.get();
  }

  void selectors_set(struct css_selectors &sel);
};

// Owns lxb_css_selectors_t (shared selector cache for a parser).
class css_selectors {
  lxb_css_selectors_t *m_sel = nullptr;

public:
  css_selectors() {
    m_sel = lxb_css_selectors_create();
    if (m_sel == nullptr)
      throw std::runtime_error("Failed to create CSS selectors");
    auto status = lxb_css_selectors_init(m_sel);
    if (status != LXB_STATUS_OK) {
      lxb_css_selectors_destroy(m_sel, true);
      throw exception(status);
    }
  }
  ~css_selectors() {
    lxb_css_selectors_clean(m_sel);
    lxb_css_selectors_destroy(m_sel, true);
  }

  css_selectors(const css_selectors &) = delete;
  css_selectors &operator=(const css_selectors &) = delete;

  lxb_css_selectors_t *get() const { return m_sel; }
};

// View over a parsed selector list. Memory owned elsewhere (parser/memory).
class css_selector_list {
  lxb_css_selector_list_t *m_list = nullptr;

public:
  css_selector_list() = default;
  explicit css_selector_list(lxb_css_selector_list_t *list) : m_list(list) {}
  // Non-owning view: the bound css_selectors cache owns the memory.
  css_selector_list(css_selector_list &&other) noexcept : m_list(other.m_list) {
    other.m_list = nullptr;
  }
  css_selector_list &operator=(css_selector_list &&other) noexcept {
    if (this != &other) {
      m_list = other.m_list;
      other.m_list = nullptr;
    }
    return *this;
  }
  css_selector_list(const css_selector_list &) = delete;
  css_selector_list &operator=(const css_selector_list &) = delete;

  // Null list is the failure state: check ok() or call assert_ok().
  bool ok() const { return m_list != nullptr; }
  void assert_ok() const {
    if (m_list == nullptr)
      throw exception(LXB_STATUS_ERROR);
  }

  lxb_css_selector_list_t *get() const { return m_list; }
  operator lxb_css_selector_list_t *() const { return m_list; }

  [[nodiscard]] lxb_status_t serialize(lexbor_serialize_cb_f cb,
                                       void *ctx) const {
    return lxb_css_selector_serialize_list(m_list, cb, ctx);
  }
  [[nodiscard]] lxb_status_t serialize_chain(lexbor_serialize_cb_f cb,
                                             void *ctx) const {
    return lxb_css_selector_serialize_list_chain(m_list, cb, ctx);
  }
};

// Parse selectors; returns null list on failure (check parser.status()).
css_selector_list css_selectors_parse(css_parser &parser,
                                      const string_view data);

inline void css_parser::selectors_set(css_selectors &sel) {
  lxb_css_parser_selectors_set(m_parser, sel.get());
}

} // namespace lexbor
