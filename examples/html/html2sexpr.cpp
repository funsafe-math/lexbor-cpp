// Convert html tag tree into s-expression string in stdout.
#include "document.h"
#include <lexbor/dom/interface.h>
#include <fstream>
#include <iostream>
#include <sstream>

static lxb_status_t tree_walker(lxb_dom_node_t *node,
                                lxb_status_t (*cb)(const lxb_char_t *, size_t,
                                                   void *),
                                void *ctx);

static lxb_status_t attributes(lxb_dom_node_t *node,
                               lxb_status_t (*cb)(const lxb_char_t *, size_t,
                                                  void *),
                               void *ctx);

static const lxb_char_t *const lp = (const lxb_char_t *)("(");
static const lxb_char_t *const rp = (const lxb_char_t *)(")");
static const lxb_char_t sp[] = { ' ', 0x27, 0 };
static const lxb_char_t *const spv = sp;
static const lxb_char_t qp[] = { 0x27, 0 };
static const lxb_char_t *const qv = qp;

static lxb_status_t serialize_cb(const lxb_char_t *data, size_t len, void *) {
  std::cout.write(reinterpret_cast<const char *>(data), len);
  return LXB_STATUS_OK;
}

int main(int argc, const char *argv[]) {
  if (argc != 2) {
    std::cerr << "html2sexpr <file>\n";
    return EXIT_SUCCESS;
  }

  std::ifstream file(argv[1]);
  if (!file) {
    std::cerr << "Failed to read HTML file\n";
    return EXIT_FAILURE;
  }
  std::stringstream ss;
  ss << file.rdbuf();
  auto html = ss.str();

  lexbor::document document;
  document.parse(lexbor::string_view(html));

  tree_walker(lxb_dom_interface_node(static_cast<lxb_html_document_t *>(document))->first_child,
              serialize_cb, nullptr);
  std::cout << '\n';

  return EXIT_SUCCESS;
}

static lxb_status_t tree_walker(lxb_dom_node_t *node,
                                lxb_status_t (*cb)(const lxb_char_t *, size_t,
                                                   void *),
                                void *ctx) {
  lxb_status_t status;
  lxb_html_template_element_t *temp;
  lxb_dom_node_t *root = node->parent;

  const lxb_char_t *name;
  size_t name_len = 0;

  bool skip_it;

  while (node != nullptr) {
    if (node->type == LXB_DOM_NODE_TYPE_ELEMENT) {
      status = cb(lp, 1, ctx);
      if (status != LXB_STATUS_OK)
        return status;

      name = lxb_dom_element_qualified_name(lxb_dom_interface_element(node),
                                            &name_len);

      status = cb(name, name_len, ctx);
      if (status != LXB_STATUS_OK)
        return status;

      status = attributes(node, cb, ctx);
      if (status != LXB_STATUS_OK)
        return status;

      if (node->local_name == LXB_TAG_TEMPLATE) {
        temp = lxb_html_interface_template(node);

        if (temp->content != nullptr &&
            temp->content->node.first_child != nullptr) {
          status = tree_walker(&temp->content->node, cb, ctx);
          if (status != LXB_STATUS_OK)
            return status;
        }
      }

      skip_it = false;
    }
    else {
      skip_it = true;
    }

    if (!skip_it && node->first_child != nullptr) {
      node = node->first_child;
    }
    else {
      while (node != root && node->next == nullptr) {
        if (node->type == LXB_DOM_NODE_TYPE_ELEMENT) {
          status = cb(rp, 1, ctx);
          if (status != LXB_STATUS_OK)
            return status;
        }

        node = node->parent;
      }

      if (node->type == LXB_DOM_NODE_TYPE_ELEMENT) {
        status = cb(rp, 1, ctx);
        if (status != LXB_STATUS_OK)
          return status;
      }

      if (node == root)
        break;

      node = node->next;
    }
  }

  return LXB_STATUS_OK;
}

static lxb_status_t attributes(lxb_dom_node_t *node,
                               lxb_status_t (*cb)(const lxb_char_t *, size_t,
                                                  void *),
                               void *ctx) {
  lxb_status_t status;
  lxb_dom_attr_t *attr;
  const lxb_char_t *data;
  size_t data_len;

  attr = lxb_dom_element_first_attribute(lxb_dom_interface_element(node));

  while (attr != nullptr) {
    status = cb(lp, 1, ctx);
    if (status != LXB_STATUS_OK)
      return status;

    data = lxb_dom_attr_qualified_name(attr, &data_len);

    status = cb(data, data_len, ctx);
    if (status != LXB_STATUS_OK)
      return status;

    data = lxb_dom_attr_value(attr, &data_len);

    if (data != nullptr) {
      status = cb(spv, 2, ctx);
      if (status != LXB_STATUS_OK)
        return status;

      status = cb(data, data_len, ctx);
      if (status != LXB_STATUS_OK)
        return status;

      status = cb(qv, 1, ctx);
      if (status != LXB_STATUS_OK)
        return status;
    }

    status = cb(rp, 1, ctx);
    if (status != LXB_STATUS_OK)
      return status;

    attr = lxb_dom_element_next_attribute(attr);
  }

  return LXB_STATUS_OK;
}