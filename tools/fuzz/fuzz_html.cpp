#include "document.h"
#include <cstdint>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  try {
    lexbor::document doc(
        lexbor::string_view(reinterpret_cast<const lxb_char_t *>(data), size));
    doc.serialize_pretty_to_stdout();
  } catch (...) {
  }
  return 0;
}
