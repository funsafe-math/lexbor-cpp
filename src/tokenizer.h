#pragma once
#include "utils.h"
#include <functional>
#include <lexbor/html/tokenizer.h>

namespace lexbor {

// C++ mirrors of the lxb_html_token_type / lxb_html_token_attr_type
// integer flag sets, for IDE completion at call sites.
enum class token_type : unsigned int {
  open = LXB_HTML_TOKEN_TYPE_OPEN,
  close = LXB_HTML_TOKEN_TYPE_CLOSE,
  close_self = LXB_HTML_TOKEN_TYPE_CLOSE_SELF,
  force_quirks = LXB_HTML_TOKEN_TYPE_FORCE_QUIRKS,
  done = LXB_HTML_TOKEN_TYPE_DONE,
};

enum class token_attr_type : unsigned int {
  undef = LXB_HTML_TOKEN_ATTR_TYPE_UNDEF,
  name_null = LXB_HTML_TOKEN_ATTR_TYPE_NAME_NULL,
  value_null = LXB_HTML_TOKEN_ATTR_TYPE_VALUE_NULL,
};

// Read-only view over a tokenizer token.
class token {
  lxb_html_token_t *m_token;

public:
  explicit token(lxb_html_token_t *t) : m_token(t) {}

  lxb_tag_id_t tag_id() const { return m_token->tag_id; }
  token_type type() const {
    return static_cast<token_type>(m_token->type);
  }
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
    token_attr_type type = token_attr_type::undef;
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
    v.type = static_cast<token_attr_type>(attr->type);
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
