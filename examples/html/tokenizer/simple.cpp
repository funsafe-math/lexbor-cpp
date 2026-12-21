#include "tokenizer.h"
#include <iostream>

static void token_callback(lexbor::token &token) {
  // Last token, end of parsing
  if (token.tag_id() == LXB_TAG__END_OF_FILE)
    return;

  // Text token
  if (token.tag_id() == LXB_TAG__TEXT) {
    std::cout << token.text();
    return;
  }

  // Tag name
  if (token.is_close())
    std::cout << "</" << token.name();
  else
    std::cout << "<" << token.name();

  // Attributes
  for (auto attr = token.first_attribute(); attr != nullptr;
       attr = lexbor::token::next_attribute(attr)) {
    auto view = lexbor::token::attr_view_of(attr);

    std::cout << ' ' << view.name;

    if (view.value_begin != nullptr) {
      // Get original quote
      char qo = static_cast<char>(*view.value_begin);

      // Attribute have no quote
      if (qo == '=')
        std::cout << '=' << view.value;
      else
        std::cout << '=' << qo << view.value << qo;
    }
  }

  std::cout << '>';
}

int main() {
  const lexbor::string_view data =
      "<div a='b' enabled> &copy; Hi<span c=\"d\" e=f> my </span>friend</div>";

  std::cout << "HTML:\n" << data << "\n\nResult:\n";

  lexbor::tokenizer tkz;
  tkz.on_token(token_callback);
  tkz.begin();
  tkz.chunk(data);
  tkz.end();

  std::cout << '\n';

  return 0;
}
