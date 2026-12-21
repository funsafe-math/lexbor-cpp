#pragma once
#include "document.h"
#include "element.h"
#include "exception.h"
#include "utils.h"
#include <lexbor/style/style.h>
#include <stdexcept>

namespace lexbor {

// Enable CSS/style support on a document (must precede parsing).
inline void style_init(document &doc) {
  auto status = lxb_style_init(doc);
  if (status != LXB_STATUS_OK)
    throw exception(status);
}

inline void style_destroy(document &doc) { lxb_style_destroy(doc); }

// Computed declaration for an element by property name, or null.
inline const lxb_css_rule_declaration_t *
element_style_by_name(element &el, const string_view name) {
  return lxb_html_element_style_by_name(
      el, reinterpret_cast<const lxb_char_t *>(name.data()), name.size());
}

// Computed declaration for an element by property id, or null.
inline const lxb_css_rule_declaration_t *element_style_by_id(element &el,
                                                             uintptr_t id) {
  return lxb_html_element_style_by_id(el, id);
}

[[nodiscard]] inline lxb_status_t
element_style_serialize(element &el, lexbor_serialize_cb_f cb, void *ctx) {
  return lxb_html_element_style_serialize(el, LXB_DOM_ELEMENT_STYLE_OPT_UNDEF,
                                          cb, ctx);
}

using style_walk_cb_f = lxb_status_t (*)(lxb_dom_element_t *,
                                         const lxb_css_rule_declaration_t *,
                                         void *, lxb_css_selector_specificity_t,
                                         bool);

[[nodiscard]] inline lxb_status_t element_style_walk(element &el, style_walk_cb_f cb,
                                       void *ctx, bool main_only) {
  return lxb_dom_element_style_walk(reinterpret_cast<lxb_dom_element_t *>(
                                        static_cast<lxb_html_element_t *>(el)),
                                    cb, ctx, main_only);
}

} // namespace lexbor
