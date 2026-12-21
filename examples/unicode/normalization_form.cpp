#include "unicode.h"
#include <iostream>

static lxb_status_t callback(const lxb_char_t *data, size_t len, void *) {
  std::cout.write(reinterpret_cast<const char *>(data), len);
  return LXB_STATUS_OK;
}

int main() {
  // ẛ̣
  const lexbor::string_view source(std::string_view("\u1E9B\u0323", 2));

  std::cout << "Unicode Normalization Form for: 1E9B 0323 (\u1E9B\u0323):\n";

  // NFC
  lexbor::normalizer uc(LXB_UNICODE_NFC);

  auto status = uc.normalize(source, callback, nullptr, true);
  if (status != LXB_STATUS_OK) {
    std::cout << "Failed to normalize NFC.\n";
    return EXIT_FAILURE;
  }

  // NFD
  if (uc.set_form(LXB_UNICODE_NFD) != LXB_STATUS_OK) {
    return EXIT_FAILURE;
  }
  status = uc.normalize(source, callback, nullptr, true);
  if (status != LXB_STATUS_OK) {
    std::cout << "Failed to normalize NFD.\n";
    return EXIT_FAILURE;
  }

  // NFKC
  if (uc.set_form(LXB_UNICODE_NFKC) != LXB_STATUS_OK) {
    return EXIT_FAILURE;
  }
  status = uc.normalize(source, callback, nullptr, true);
  if (status != LXB_STATUS_OK) {
    std::cout << "Failed to normalize NFKC.\n";
    return EXIT_FAILURE;
  }

  // NFKD
  if (uc.set_form(LXB_UNICODE_NFKD) != LXB_STATUS_OK) {
    return EXIT_FAILURE;
  }
  status = uc.normalize(source, callback, nullptr, true);
  if (status != LXB_STATUS_OK) {
    std::cout << "Failed to normalize NFKD.\n";
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
