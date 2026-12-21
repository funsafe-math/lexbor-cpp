#pragma once
#include "css.h"
#include "document.h"
#include "utils.h"
#include <lexbor/css/css.h>
#include <lexbor/style/style.h>

namespace lexbor {

// Owns lxb_css_stylesheet_t.
class stylesheet {
  lxb_css_stylesheet_t *m_sst = nullptr;
  css_parser *m_owner = nullptr;

public:
  stylesheet() {
    m_sst = lxb_css_stylesheet_create(NULL);
    if (m_sst == nullptr)
      throw std::runtime_error("Failed to create stylesheet");
  }
  ~stylesheet() {
    lxb_css_stylesheet_destroy(m_sst, true);
    // lxb_css_stylesheet_parse aliases sst->memory into parser->memory;
    // drop the dangling alias so ~css_parser does not double-free.
    if (m_owner != nullptr) {
      m_owner->get()->memory = nullptr;
    }
  }

  stylesheet(const stylesheet &) = delete;
  stylesheet &operator=(const stylesheet &) = delete;

  void parse(css_parser &parser, const string_view css) {
    m_owner = &parser;
    auto status =
        lxb_css_stylesheet_parse(m_sst, parser.get(), css.data(), css.size());
    if (status != LXB_STATUS_OK)
      throw exception(status);
  }

  lxb_css_rule_t *root() const { return m_sst->root; }
  lxb_css_stylesheet_t *get() const { return m_sst; }
};

// Attach stylesheet to document; elements receive their styles.
inline void stylesheet_attach(document &doc, stylesheet &sst) {
  auto status = lxb_html_document_stylesheet_attach(doc, sst.get());
  if (status != LXB_STATUS_OK)
    throw exception(status);
}

[[nodiscard]] inline lxb_status_t css_rule_serialize(const lxb_css_rule_t *rule,
                                                     lexbor_serialize_cb_f cb,
                                                     void *ctx) {
  return lxb_css_rule_serialize(rule, cb, ctx);
}

[[nodiscard]] inline lxb_status_t
css_rule_declaration_serialize(const lxb_css_rule_declaration_t *declr,
                               lexbor_serialize_cb_f cb, void *ctx) {
  return lxb_css_rule_declaration_serialize(declr, cb, ctx);
}

} // namespace lexbor
