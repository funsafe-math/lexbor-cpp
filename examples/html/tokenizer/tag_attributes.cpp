#include "tokenizer.h"
#include <iostream>

static void token_callback(lexbor::token &token) {
  const lxb_html_token_attr_t *attr;

  attr = token.first_attribute();

  // Skip all #text or without attributes tokens
  if (token.tag_id() == LXB_TAG__TEXT || attr == nullptr)
    return;

  const lxb_char_t *tag = lxb_tag_name_by_id(token.tag_id(), nullptr);
  if (tag == nullptr) {
    throw std::runtime_error("Failed to get token name");
  }

  std::cout << '"' << tag << "\" attributes:\n";

  while (attr != nullptr) {
    auto view = lexbor::token::attr_view_of(attr);

    std::cout << "    Name: " << view.name << "; ";

    if (view.raw_value != nullptr) {
      std::cout << "Value: "
                << lexbor::string_view(view.raw_value, view.raw_value_size)
                << '\n';
    }
    else {
      std::cout << "Value: <NOT SET>\n";
    }

    attr = lexbor::token::next_attribute(attr);
  }
}

int main() {
  const lexbor::string_view data =
      "<div id=one-id class=silent ref='some &copy; a'>"
      "<option-one enabled>"
      "<option-two enabled='&#81'>"
      "</div>";

  std::cout << "HTML:\n" << data << "\n\nResult:\n";

  lexbor::tokenizer tkz;
  tkz.on_token(token_callback);
  tkz.begin();
  tkz.chunk(data);
  tkz.end();

  return 0;
}