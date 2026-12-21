#pragma once
#include "base.h"
#include "utils.h"
#include <iostream>
#include <lexbor/dom/interfaces/character_data.h>
#include <lexbor/dom/interfaces/node.h>
#include <lexbor/html/node.h>
#include <string>
#include <vector>

namespace lexbor {
class document;

class node : public base {
public:
  auto &get_ptr() { return get_ptr_impl<lxb_dom_node_t>(); }
  auto &get_ptr() const { return get_ptr_impl<lxb_dom_node_t>(); }
  node(lxb_dom_node_t *n);
  void serialize_pretty_to_stdout() const;

  static node interface_create(document &doc);
  void interface_destroy();
  void destroy();
  void destroy_deep();
  const string_view name() const;

  void insert_child(node node);
  void insert_before(node node);
  void insert_after(node node);

  void remove();

  static node wrap(lxb_dom_node_t *p) {
    node n;
    n.set_ptr(p);
    return n;
  }

  node parent() const { return wrap(get_ptr()->parent); }
  node next_sibling() const { return wrap(get_ptr()->next); }
  node previous_sibling() const { return wrap(get_ptr()->prev); }
  node first_child() const { return wrap(get_ptr()->first_child); }
  node last_child() const { return wrap(get_ptr()->last_child); }
  bool has_children() const { return get_ptr()->first_child != nullptr; }

  // Concatenated text of this node and all descendants.
  std::string text() const {
    std::string out;
    append_text(out);
    return out;
  }

  // First descendant (including self) whose tag name matches.
  static bool name_eq(string_view n, std::string_view tag) {
    if (n.size() != tag.size())
      return false;
    for (size_t i = 0; i < n.size(); i++) {
      char a = n[i] >= 'A' && n[i] <= 'Z' ? char(n[i] + 32) : char(n[i]);
      if (a != tag[i])
        return false;
    }
    return true;
  }

  node find(std::string_view tag) const {
    if (name_eq(name(), tag))
      return *this;
    if (!has_children())
      return wrap(nullptr);
    for (node c = first_child(); !c.is_null(); c = c.next_sibling()) {
      node f = c.find(tag);
      if (!f.is_null())
        return f;
    }
    return wrap(nullptr);
  }

  // All descendants (including self) whose tag name matches.
  std::vector<node> find_all(std::string_view tag) const {
    std::vector<node> out;
    append_matches(tag, out);
    return out;
  }

  bool is_null() const { return get_ptr() == nullptr; }

protected:
  node() = default;

  void append_text(std::string &out) const {
    if (get_ptr()->type == LXB_DOM_NODE_TYPE_TEXT) {
      const auto *cd =
          reinterpret_cast<const lxb_dom_character_data_t *>(get_ptr());
      out.append(reinterpret_cast<const char *>(cd->data.data),
                 cd->data.length);
      return;
    }
    for (node c = first_child(); !c.is_null(); c = c.next_sibling())
      c.append_text(out);
  }

  void append_matches(std::string_view tag, std::vector<node> &out) const {
    if (name_eq(name(), tag))
      out.push_back(*this);
    for (node c = first_child(); !c.is_null(); c = c.next_sibling())
      c.append_matches(tag, out);
  }

private:
};

class text_node : public node {
private:
  auto &get_ptr() { return get_ptr_impl<lxb_dom_text_t>(); }

public:
  text_node(lxb_dom_text_t *t);
  operator lxb_dom_text_t *() { return get_ptr(); }
};

} // namespace lexbor
