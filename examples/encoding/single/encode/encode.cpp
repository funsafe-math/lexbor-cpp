#include "codec.h"
#include <cstdio>

int main() {
  lexbor::encoder encode;

  // Prepare buffer
  lxb_char_t buffer[1024];
  lxb_char_t *data = buffer;
  const lxb_char_t *end = data + sizeof(buffer);

  // Unicode code points for encoding
  lxb_codepoint_t cps[] = {0x041F, 0x0440, 0x0438, 0x0432, 0x0435,
                           0x0442, 0x002C, 0x0020, 0x043C, 0x0438,
                           0x0440, 0x0021, 0};

  auto *encoding = lexbor::encoding_data(lexbor::encoding::utf_8);

  encode.init_single(encoding);

  std::printf("Encode code points to UTF-8 byte string:\n");

  for (size_t i = 0; cps[i] != 0; i++) {
    auto *pos = data;

    auto len = encode.encode_single(cps[i], &data, end);
    if (len < LXB_ENCODING_ENCODE_OK) {
      /* In this example, this cannot happen. */
      continue;
    }

    std::printf("0x%04X: %.*s\n", cps[i], len, pos);
  }

  // Terminate string
  *data = 0x00;

  std::printf("\nResult: %s\n", (char *)buffer);

  return EXIT_SUCCESS;
}
