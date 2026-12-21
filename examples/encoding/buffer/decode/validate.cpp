#include "codec.h"
#include <array>
#include <cstdio>
#include <cstring>

int main() {
  std::array<lxb_codepoint_t, 32> cp;
  lexbor::decoder decode;
  static const lxb_codepoint_t rep = LXB_ENCODING_REPLACEMENT_CODEPOINT;

  // Prepare buffer
  const lxb_char_t *data = (const lxb_char_t *)"Привет,\x80 мир!";
  const lxb_char_t *end = data + std::strlen((const char *)data);

  // Initialization
  auto *encoding = lexbor::encoding_data(lexbor::encoding::utf_8);

  decode.init(encoding, cp.data(), cp.size() / sizeof(lxb_codepoint_t));

  decode.replace_set(&rep, 1);

  std::printf("Decode and replace invalid byte sequence in UTF-8 string "
              "\"%s\":\n",
              (const char *)data);

  // Decode
  if (decode.decode(&data, end) != LXB_STATUS_OK) return EXIT_FAILURE;

  // Print result
  auto buf_length = decode.buf_used();

  for (size_t i = 0; i < buf_length; i++) {
    std::printf("0x%04X\n", cp[i]);
  }

  return EXIT_SUCCESS;
}
