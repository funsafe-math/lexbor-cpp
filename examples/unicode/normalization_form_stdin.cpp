#include "unicode.h"
#include <iostream>
#include <string>

static lxb_status_t callback(const lxb_char_t *data, size_t len, void *) {
  std::cout.write(reinterpret_cast<const char *>(data), len);
  return LXB_STATUS_OK;
}

int main() {
  // Read stdin.
  std::string buf((std::istreambuf_iterator<char>(std::cin)),
                  std::istreambuf_iterator<char>());

  if (!buf.empty() && buf.back() == '\n')
    buf.pop_back();

  lexbor::normalizer uc(LXB_UNICODE_NFC);

  auto status = uc.normalize(lexbor::string_view(buf), callback, nullptr, true);
  if (status != LXB_STATUS_OK) {
    std::cout << "Failed to normalize.\n";
    return EXIT_FAILURE;
  }

  std::cout << '\n';

  return EXIT_SUCCESS;
}
