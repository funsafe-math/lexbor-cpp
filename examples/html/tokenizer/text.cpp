#include "tokenizer.h"
#include <iostream>

static void token_callback(lexbor::token &token) {
  // Skip all not #text tokens
  if (token.tag_id() != LXB_TAG__TEXT)
    return;

  std::cout << token.text();
}

int main() {
  const lexbor::string_view data = "<div>Hi<span> my </span>friend</div>! "
                                   "&#x54;&#x72;&#x79;&#x20;&#x65;&#x6e;&#x74;"
                                   "&#x69;&#x74;&#x69;&#x65;&#x73;&excl;";

  std::cout << "HTML:\n" << data << "\n\nResult:\n";

  lexbor::tokenizer tkz;
  tkz.on_token(token_callback);
  tkz.begin();
  tkz.chunk(data);
  tkz.end();

  std::cout << '\n';

  return 0;
}
