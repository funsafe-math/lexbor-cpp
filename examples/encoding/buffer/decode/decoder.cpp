#include "codec.h"
#include <array>
#include <cstdio>
#include <cstring>

static void usage() {
  std::printf("Usage: decoder <encoding name>\n\n");
  std::printf("Available encodings:\n");
  std::printf("big5, euc-jp, euc-kr, gbk, ibm866, iso-2022-jp, iso-8859-10, "
              "iso-8859-13,\n");
  std::printf("iso-8859-14, iso-8859-15, iso-8859-16, iso-8859-2, iso-8859-3, "
              "iso-8859-4,\n");
  std::printf("iso-8859-5, iso-8859-6, iso-8859-7, iso-8859-8, iso-8859-8-i, "
              "koi8-r, koi8-u,\n");
  std::printf("shift_jis, utf-16be, utf-16le, utf-8, gb18030, macintosh, "
              "replacement,\n");
  std::printf("windows-1250, windows-1251, windows-1252, windows-1253, "
              "windows-1254,\n");
  std::printf("windows-1255, windows-1256, windows-1257, windows-1258, "
              "windows-874,\n");
  std::printf("x-mac-cyrillic, x-user-defined.\n");
}

int main(int argc, const char *argv[]) {
  std::array<lxb_codepoint_t, 4096> cp;
  lexbor::decoder decode;
  static const lxb_codepoint_t rep = LXB_ENCODING_REPLACEMENT_CODEPOINT;

  // Prepare buffer
  std::array<char, 4096> inbuf;
  const lxb_char_t *data;
  const lxb_char_t *end;

  bool loop = true;

  if (argc != 2) {
    usage();
    return EXIT_SUCCESS;
  }

  // Determine encoding from first argument from command line
  auto *encoding = lexbor::encoding_data_by_name(argv[1]);
  if (encoding == nullptr) {
    usage();
    return EXIT_FAILURE;
  }

  // Initialization
  decode.init(encoding, cp.data(), cp.size() / sizeof(lxb_codepoint_t));

  decode.replace_set(&rep, 1);

  // Decode
  do {
    // Read standard input
    auto read_size = std::fread(inbuf.data(), 1, inbuf.size(), stdin);
    if (read_size != inbuf.size()) {
      if (std::feof(stdin)) {
        loop = false;
      } else {
        return EXIT_FAILURE;
      }
    }

    // Decode incoming data
    data = reinterpret_cast<const lxb_char_t *>(inbuf.data());
    end = data + read_size;

    lxb_status_t status;
    do {
      status = decode.decode(&data, end);

      auto buf_length = decode.buf_used();

      for (size_t i = 0; i < buf_length; i++) {
        if (cp[i] >= 0x00A0) {
          /* Code point is Unicode */
          std::printf("\\u%04X", cp[i]);
        } else {
          /* Code point is ASCII */
          std::printf("\\x%02X", cp[i]);
        }
      }

      decode.buf_used_set(0);
    } while (status == LXB_STATUS_SMALL_BUFFER);
  } while (loop);

  // No point checking status.
  if (decode.finish() != LXB_STATUS_OK) return EXIT_FAILURE;

  /*
   * We need to check the out buffer after calling the finish function.
   * If there was not enough data to form a code point, then the finish
   * function will be added the replacement character to the out buffer.
   */
  auto buf_length = decode.buf_used();

  if (buf_length != 0) {
    for (size_t i = 0; i < buf_length; i++) {
      if (cp[i] >= 0x00A0) {
        std::printf("\\u%04X", cp[i]);
      } else {
        std::printf("\\x%02X", cp[i]);
      }
    }
  }

  return EXIT_SUCCESS;
}
