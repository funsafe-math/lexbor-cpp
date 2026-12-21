#include "tokenizer.h"
#include <iostream>

static void token_callback(lexbor::token &token) {
  const lxb_char_t *name;

  name = lxb_tag_name_by_id(token.tag_id(), nullptr);
  if (name == nullptr) {
    throw std::runtime_error("Failed to get token name");
  }

  std::cout << "Tag name: " << name << "; Tag id: " << token.tag_id()
            << "; Is close: " << (token.is_close() ? "true" : "false") << '\n';
}

int main() {
  const lexbor::string_view data = "<div><span>test</span></div>";

  std::cout << "HTML:\n" << data << "\n\nResult:\n";

  lexbor::tokenizer tkz;
  tkz.on_token(token_callback);
  tkz.begin();
  tkz.chunk(data);
  tkz.end();

  return 0;
}
