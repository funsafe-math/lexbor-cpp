#include "tokenizer.h"
#include <cstdint>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  try {
    lexbor::tokenizer tok;
    tok.on_token([](lexbor::token &) {});
    tok.begin();
    tok.chunk(
        lexbor::string_view(reinterpret_cast<const lxb_char_t *>(data), size));
    tok.end();
  } catch (...) {
  }
  return 0;
}
