#include "codec.h"
#include <array>
#include <cstdio>
#include <cstring>

int main(int argc, const char *argv[]) {
  if (argc != 3) {
    std::printf("Usage: from_to <from> <to>\n");
    return EXIT_SUCCESS;
  }

  auto *from = lexbor::encoding_data_by_pre_name(argv[1]);
  auto *to = lexbor::encoding_data_by_pre_name(argv[2]);
  if (from == nullptr || to == nullptr) {
    return EXIT_FAILURE;
  }

  // Decode single code points from stdin, encode them single to stdout.
  std::array<char, 4096> inbuf;
  lexbor::decoder decode;
  lexbor::encoder encode;

  decode.init_single(from);
  encode.init_single(to);

  std::array<lxb_char_t, 256> outbuf;
  lxb_char_t *out = outbuf.data();
  const lxb_char_t *out_end = outbuf.data() + outbuf.size();

  bool loop = true;
  do {
    auto size = std::fread(inbuf.data(), 1, inbuf.size(), stdin);
    if (size != inbuf.size()) {
      if (std::feof(stdin)) {
        loop = false;
      } else {
        return EXIT_FAILURE;
      }
    }

    const lxb_char_t *data = reinterpret_cast<const lxb_char_t *>(inbuf.data());
    const lxb_char_t *end = data + size;

    while (data < end) {
      auto cp = decode.decode_single(&data, end);
      if (cp > LXB_ENCODING_DECODE_MAX_CODEPOINT) {
        continue;
      }

      out = outbuf.data();
      auto len = encode.encode_single(cp, &out, out_end);
      if (len > 0) {
        std::fwrite(outbuf.data(), 1, len, stdout);
      }
    }
  } while (loop);

  return EXIT_SUCCESS;
}
