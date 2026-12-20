#include "codec.h"
#include <cstdio>

int main() {
  lexbor::encoder encode;

  // Prepare buffer
  lxb_char_t buffer[1024];

  // Unicode code points for encoding
  lxb_codepoint_t cps[] = {0x041F, 0x0440, 0x0438, 0x0432, 0x0435, 0x0442,
                           0x002C,
                           0x110000, /* <-- bad code point */
                           0x0020, 0x043C, 0x0438, 0x0440, 0x0021, 0};

  const lxb_codepoint_t *cps_ref = cps;
  const lxb_codepoint_t *cps_end =
      cps_ref + (sizeof(cps) / sizeof(lxb_codepoint_t));

  // Initialization
  auto *encoding = lexbor::encoding_data(LXB_ENCODING_UTF_8);

  encode.init(encoding, buffer, sizeof(buffer));

  encode.replace_set(LXB_ENCODING_REPLACEMENT_BYTES,
                     LXB_ENCODING_REPLACEMENT_SIZE);

  std::printf("Encode code points to UTF-8 byte string:\n");

  // Encode
  (void) encode.encode(&cps_ref, cps_end);

  // Terminate string
  buffer[encode.buf_used()] = 0x00;

  // Print result
  cps_ref = cps;

  for (; cps_ref < cps_end; cps_ref++) {
    std::printf("0x%04X", *cps_ref);
  }

  std::printf("\nResult: %s\n", (char *) buffer);

  return EXIT_SUCCESS;
}