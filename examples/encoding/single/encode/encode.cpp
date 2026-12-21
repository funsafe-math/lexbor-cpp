#include "codec.h"
#include <array>
#include <cstdio>

int main() {
  lexbor::encoder encode;

  // Prepare buffer
  std::array<lxb_char_t, 1024> buffer;
  lxb_char_t *data = buffer.data();
  const lxb_char_t *end = data + buffer.size();

  // Unicode code points for encoding
  lxb_codepoint_t cps[] = {0x041F, 0x0440, 0x0438, 0x0432, 0x0435,
                           0x0442, 0x002C, 0x0020, 0x043C, 0x0438,
                           0x0440, 0x0021, 0};

  auto *encoding = lexbor::encoding_data(lexbor::encoding_id::utf_8);

  encode.init_single(encoding);

  std::printf("Encode code points to UTF-8 byte string:\n");

  for (auto cp : cps) {
    if (cp == 0) {
      break;
    }
    auto *pos = data;

    auto len = encode.encode_single(cp, &data, end);
    if (len < LXB_ENCODING_ENCODE_OK) {
      /* In this example, this cannot happen. */
      continue;
    }

    std::printf("0x%04X: %.*s\n", cp, len, pos);
  }

  // Terminate string
  *data = 0x00;

  std::printf("\nResult: %s\n", reinterpret_cast<char *>(buffer.data()));

  return EXIT_SUCCESS;
}
