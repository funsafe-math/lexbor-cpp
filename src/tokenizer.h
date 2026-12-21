#pragma once
#include "utils.h"
#include <functional>
#include <lexbor/html/tokenizer.h>

namespace lexbor {

// Read-only view over a tokenizer token.
class token {
  lxb_html_token_t *m_token;

public:
  explicit token(lxb_html_token_t *t) : m_token(t) {}

  lxb_tag_id_t tag_id() const { return m_token->tag_id; }
  bool is_close() const {
    return (m_token->type & LXB_HTML_TOKEN_TYPE_CLOSE) != 0;
  }

  // Raw text between '<' or '</' and the first attribute/'>'.
  string_view name() const {
    return string_view(m_token->begin, m_token->end - m_token->begin);
  }

  // Decoded text content (only meaningful for LXB_TAG__TEXT tokens).
  string_view text() const {
    return string_view(m_token->text_start,
                       m_token->text_end - m_token->text_start);
  }

  struct attr_view {
    string_view name{};
    // Value as it appeared in the source (unquoted), or empty.
    string_view value{};
    // Pointer one byte before the value: the original quote char, or '='.
    const lxb_char_t *value_begin = nullptr;
    const lxb_char_t *raw_value = nullptr;
    size_t raw_value_size = 0;
  };

  const lxb_html_token_attr_t *first_attribute() const {
    return m_token->attr_first;
  }
  static const lxb_html_token_attr_t *
  next_attribute(const lxb_html_token_attr_t *attr) {
    return attr->next;
  }
  static attr_view attr_view_of(const lxb_html_token_attr_t *attr) {
    attr_view v;
    v.name = string_view(attr->name_begin, attr->name_end - attr->name_begin);
    if (attr->value_begin != nullptr) {
      v.value =
          string_view(attr->value_begin, attr->value_end - attr->value_begin);
      v.value_begin = attr->value_begin - 1;
    }
    v.raw_value = attr->value;
    v.raw_value_size = attr->value_size;
    return v;
  }
};

// Wrapper around lxb_html_tokenizer_t.
class tokenizer {
  lxb_html_tokenizer_t *m_tkz = nullptr;
  std::function<void(token &)> m_cb;

public:
  tokenizer();
  ~tokenizer();

  tokenizer(const tokenizer &) = delete;
  tokenizer &operator=(const tokenizer &) = delete;

  void on_token(std::function<void(token &)> cb);

  void begin();
  void chunk(const string_view data);
  void end();

  friend lxb_html_token_t *token_thunk(lxb_html_tokenizer_t *,
                                       lxb_html_token_t *, void *);
};

} // namespace lexbor
