#pragma once
#include "css.h"
#include "utils.h"
#include <lexbor/selectors/selectors.h>

namespace lexbor {

using selectors_cb_f = lxb_status_t (*)(lxb_dom_node_t *,
                                        lxb_css_selector_specificity_t, void *);

// Wrapper around lxb_selectors_t.
class selectors {
  lxb_selectors_t *m_sel = nullptr;

public:
  selectors() {
    m_sel = lxb_selectors_create();
    if (m_sel == nullptr)
      throw std::runtime_error("Failed to create selectors object");
    auto status = lxb_selectors_init(m_sel);
    if (status != LXB_STATUS_OK) {
      lxb_selectors_destroy(m_sel, true);
      throw exception(status);
    }
  }
  ~selectors() { lxb_selectors_destroy(m_sel, true); }

  selectors(const selectors &) = delete;
  selectors &operator=(const selectors &) = delete;

  void opt_set(lxb_selectors_opt_t opt) { lxb_selectors_opt_set(m_sel, opt); }

  [[nodiscard]] lxb_status_t find(lxb_dom_node_t *root, const css_selector_list &list,
                    selectors_cb_f cb, void *ctx) {
    return lxb_selectors_find(m_sel, root, list.get(), cb, ctx);
  }
};

} // namespace lexbor
