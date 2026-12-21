#include "codec.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static void usage() {
  std::printf("Usage: encoder <encoding name>\n\n");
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

// Parse "\xNN" / "\uNNNN" escapes from stdin into code points.
static const lxb_char_t *
escaped_to_codepoint(const lxb_char_t *data, const lxb_char_t *end,
                     lxb_codepoint_t *cp, int8_t *state, lxb_codepoint_t *rep) {
  if (*state != 0) {
    if (*state == 1) {
      goto check_format;
    }

    if (*state == 2) {
      goto check_bad_escape;
    }

    *cp = *rep;
    *rep = 0x0000;

    goto process;
  }

  while (data < end) {
    if (*data++ != '\\') {
      goto failed;
    }

    if (data == end) {
      *state = 1;
      return data;
    }

  check_format:

    if (*data != 'x' && *data != 'u') {
      goto failed;
    }

    if (++data == end) {
      *state = 2;
      return data;
    }

  check_bad_escape:

    if (*data == '\\') {
      goto failed;
    }

    *cp = 0x0000;

  process:

    while (data < end) {
      lxb_codepoint_t digit;

      if (*data >= '0' && *data <= '9')
        digit = *data - '0';
      else if (*data >= 'a' && *data <= 'f')
        digit = *data - 'a' + 10;
      else if (*data >= 'A' && *data <= 'F')
        digit = *data - 'A' + 10;
      else {
        if (*data != '\\') {
          if (*data == '\n') {
            *state = 0;
            return data + 1;
          }
          goto failed;
        }
        *state = 0;
        return data;
      }

      if (*cp > 0x10FFFF) {
        goto failed;
      }

      *cp <<= 4;
      *cp |= digit;

      data++;
    }

    *state = 3;

    return data;

  failed:

    std::printf("Broken sequence of escaped code points\n");
    exit(EXIT_FAILURE);
  }
}

int main(int argc, const char *argv[]) {
  lexbor::encoder encode;

  // Prepare buffer
  std::array<lxb_char_t, 4096> outbuf;

  // Incoming from stdin
  std::array<char, 4096> inbuf;

  bool loop = true;

  if (argc != 2) {
    usage();
    return EXIT_SUCCESS;
  }

  auto *encoding = lexbor::encoding_data_by_pre_name(argv[1]);
  if (encoding == nullptr) {
    usage();
    return EXIT_FAILURE;
  }

  // Initialization
  encode.init(encoding, outbuf.data(), outbuf.size());

  do {
    // Read standard input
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

    // Decode escaped code points and encode them.
    lxb_codepoint_t cp = 0;
    lxb_codepoint_t rep = 0;
    int8_t state = 0;

    const lxb_codepoint_t *cps = &cp;

    while (data < end) {
      data = escaped_to_codepoint(data, end, &cp, &state, &rep);

      if (state == 3) {
        // End of stream with pending escape.
        const lxb_codepoint_t *cps_end = cps + 1;
        if (encode.encode(&cps, cps_end) != LXB_STATUS_OK)
          return EXIT_FAILURE;
        auto used = encode.buf_used();
        if (used != 0) {
          std::fwrite(outbuf.data(), 1, used, stdout);
          encode.buf_used_set(0);
        }
        break;
      }

      if (state == 0) {
        const lxb_codepoint_t *cps_end = cps + 1;
        if (encode.encode(&cps, cps_end) != LXB_STATUS_OK)
          return EXIT_FAILURE;
        auto used = encode.buf_used();
        if (used != 0) {
          std::fwrite(outbuf.data(), 1, used, stdout);
          encode.buf_used_set(0);
        }
      }
    }
  } while (loop);

  if (encode.finish() != LXB_STATUS_OK)
    return EXIT_FAILURE;
  auto used = encode.buf_used();
  if (used != 0) {
    std::fwrite(outbuf.data(), 1, used, stdout);
  }

  return EXIT_SUCCESS;
}
