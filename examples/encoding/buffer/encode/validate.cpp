#include "codec.h"
#include <array>
#include <cstdio>

int main() {
  lexbor::encoder encode;

  // Prepare buffer
  std::array<lxb_char_t, 1024> buffer;

  // Unicode code points for encoding
  lxb_codepoint_t cps[] = {0x041F, 0x0440,   0x0438, 0x0432, 0x0435, 0x0442,
                           0x002C, 0x110000, /* <-- bad code point */
                           0x0020, 0x043C,   0x0438, 0x0440, 0x0021, 0};

  const lxb_codepoint_t *cps_ref = cps;
  const lxb_codepoint_t *cps_end =
      cps_ref + (sizeof(cps) / sizeof(lxb_codepoint_t));

  // Initialization
  auto *encoding = lexbor::encoding_data(lexbor::encoding_id::utf_8);

  encode.init(encoding, buffer.data(), buffer.size());

  encode.replace_set(LXB_ENCODING_REPLACEMENT_BYTES,
                     LXB_ENCODING_REPLACEMENT_SIZE);

  std::printf("Encode code points to UTF-8 byte string:\n");

  // Encode
  if (encode.encode(&cps_ref, cps_end) != LXB_STATUS_OK) return EXIT_FAILURE;

  // Terminate string
  buffer[encode.buf_used()] = 0x00;

  // Print result
  cps_ref = cps;

  for (; cps_ref < cps_end; cps_ref++) {
    std::printf("0x%04X", *cps_ref);
  }

  std::printf("\nResult: %s\n", reinterpret_cast<char *>(buffer.data()));

  return EXIT_SUCCESS;
}
