#include "codec.h"
#include <cstdio>
#include <cstring>

int main() {
  lexbor::decoder decode;

  // Prepare buffer
  const lxb_char_t *data = (const lxb_char_t *)"Привет,\x80 мир!";
  const lxb_char_t *end = data + std::strlen((const char *)data);
  const lxb_char_t *pos;

  // Initialization
  auto *encoding = lexbor::encoding_data(lexbor::encoding_id::utf_8);

  decode.init_single(encoding);

  std::printf("Decode and validate single UTF-8 code points from \"%s\":\n",
              (const char *)data);

  while (data < end) {
    pos = data;
    auto cp = decode.decode_single(&data, end);
    if (cp > LXB_ENCODING_DECODE_MAX_CODEPOINT) {
      std::printf("%.*s: replaced 0x%04X\n", (int)(data - pos), pos,
                  LXB_ENCODING_REPLACEMENT_CODEPOINT);
      continue;
    }

    std::printf("%.*s: 0x%04X\n", (int)(data - pos), pos, cp);
  }

  return EXIT_SUCCESS;
}
