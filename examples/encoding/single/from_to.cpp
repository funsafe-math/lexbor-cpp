#include "codec.h"
#include <cstdio>
#include <cstring>

int main(int argc, const char *argv[]) {
  if (argc != 3) {
    std::printf("Usage: from_to <from> <to>\n");
    return EXIT_SUCCESS;
  }

  auto *from = lexbor::encoding_data_by_name(argv[1]);
  auto *to = lexbor::encoding_data_by_name(argv[2]);
  if (from == nullptr || to == nullptr) {
    return EXIT_FAILURE;
  }

  // Decode single code points from stdin, encode them single to stdout.
  char inbuf[4096];
  lexbor::decoder decode;
  lexbor::encoder encode;

  decode.init_single(from);
  encode.init_single(to);

  lxb_char_t outbuf[256];
  lxb_char_t *out = outbuf;
  const lxb_char_t *out_end = outbuf + sizeof(outbuf);

  bool loop = true;
  do {
    auto size = std::fread(inbuf, 1, sizeof(inbuf), stdin);
    if (size != sizeof(inbuf)) {
      if (std::feof(stdin)) {
        loop = false;
      }
      else {
        return EXIT_FAILURE;
      }
    }

    const lxb_char_t *data = (const lxb_char_t *) inbuf;
    const lxb_char_t *end = data + size;

    while (data < end) {
      auto cp = decode.decode_single(&data, end);
      if (cp > LXB_ENCODING_DECODE_MAX_CODEPOINT) {
        continue;
      }

      out = outbuf;
      auto len = encode.encode_single(cp, &out, out_end);
      if (len > 0) {
        std::fwrite(outbuf, 1, len, stdout);
      }
    }
  } while (loop);

  return EXIT_SUCCESS;
}