#include "codec.h"
#include <array>
#include <cstdio>
#include <cstring>

static void usage() {
  std::printf("Usage: from_to <from> <to>\n\n");
  std::printf("Available encodings for 'from' and 'to':\n");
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
  // Encode
  std::array<lxb_char_t, 4096> outbuf;
  lexbor::encoder encode;

  // Decode
  std::array<lxb_codepoint_t, 4096> cp;
  const lxb_codepoint_t *cp_ref, *cp_end;
  lexbor::decoder decode;
  static const lxb_codepoint_t rep = LXB_ENCODING_REPLACEMENT_CODEPOINT;

  // Incoming from stdin
  std::array<char, 4096> inbuf;
  const lxb_char_t *data, *end;

  bool loop = true;
  size_t size;
  lxb_status_t encode_status, decode_status;

  if (argc != 3) {
    usage();
    return EXIT_SUCCESS;
  }

  // Get encoding data for 'from'
  auto *from = lexbor::encoding_data_by_name(argv[1]);
  if (from == nullptr) {
    usage();
    return EXIT_FAILURE;
  }

  // Get encoding data for 'to'
  auto *to = lexbor::encoding_data_by_name(argv[2]);
  if (to == nullptr) {
    usage();
    return EXIT_FAILURE;
  }

  // Initialization decode
  decode.init(from, cp.data(), cp.size() / sizeof(lxb_codepoint_t));

  decode.replace_set(&rep, 1);

  // Initialization encode
  encode.init(to, outbuf.data(), outbuf.size());

  if (to->encoding == LXB_ENCODING_UTF_8) {
    encode.replace_set(LXB_ENCODING_REPLACEMENT_BYTES,
                       LXB_ENCODING_REPLACEMENT_SIZE);
  } else {
    encode.replace_set((const lxb_char_t *)"?", 1);
  }

  do {
    // Read standard input
    size = std::fread(inbuf.data(), 1, inbuf.size(), stdin);
    if (size != inbuf.size()) {
      if (std::feof(stdin)) {
        loop = false;
      } else {
        return EXIT_FAILURE;
      }
    }

    // Decode incoming data
    data = reinterpret_cast<const lxb_char_t *>(inbuf.data());
    end = data + size;

    do {
      decode_status = decode.decode(&data, end);

      cp_ref = cp.data();
      cp_end = cp.data() + decode.buf_used();

      do {
        encode_status = encode.encode(&cp_ref, cp_end);
        if (encode_status == LXB_STATUS_ERROR) {
          cp_ref++;
          encode_status = LXB_STATUS_SMALL_BUFFER;
        }

        size = encode.buf_used();

        // The printf function cannot print \x00, it can be in UTF-16
        if (std::fwrite(outbuf.data(), 1, size, stdout) != size) {
          return EXIT_FAILURE;
        }

        encode.buf_used_set(0);
      } while (encode_status == LXB_STATUS_SMALL_BUFFER);

      decode.buf_used_set(0);
    } while (decode_status == LXB_STATUS_SMALL_BUFFER);
  } while (loop);

  // End of file
  // In this moment encoder and decoder out buffer is empty

  /*
   * First: finish decoding.
   * If there was not enough data to create the code point,
   * then the replacement character will put to the buffer.
   */
  if (decode.finish() != LXB_STATUS_OK) return EXIT_FAILURE;

  if (decode.buf_used()) {
    cp_ref = cp.data();
    cp_end = cp.data() + decode.buf_used();

    if (encode.encode(&cp_ref, cp_end) != LXB_STATUS_OK) return EXIT_FAILURE;
    size = encode.buf_used();

    if (std::fwrite(outbuf.data(), 1, size, stdout) != size) {
      return EXIT_FAILURE;
    }
  }

  /*
   * Second: finish encoding.
   * The truth is that this is only necessary for one encoding: iso-2022-jp.
   */
  if (encode.finish() != LXB_STATUS_OK) return EXIT_FAILURE;
  size = encode.buf_used();

  if (size != 0) {
    if (std::fwrite(outbuf.data(), 1, size, stdout) != size) {
      return EXIT_FAILURE;
    }
  }

  return EXIT_SUCCESS;
}
