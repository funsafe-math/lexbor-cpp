#include "codec.h"
#include <cstdio>
#include <cstring>

int main() {
  lxb_codepoint_t cp[32];
  lexbor::decoder decode;

  // Prepare buffer
  const lxb_char_t *data = (const lxb_char_t *)"Привет, мир!";
  const lxb_char_t *end = data + std::strlen((const char *)data);

  // Initialization
  auto *encoding = lexbor::encoding_data(lexbor::encoding::utf_8);

  decode.init(encoding, cp, sizeof(cp) / sizeof(lxb_codepoint_t));

  std::printf("Decode UTF-8 string \"%s\" to code points:\n",
              (const char *)data);

  // Decode
  (void)decode.decode(&data, end);

  // Print result
  auto buf_length = decode.buf_used();

  for (size_t i = 0; i < buf_length; i++) {
    std::printf("0x%04X\n", cp[i]);
  }

  return EXIT_SUCCESS;
}
