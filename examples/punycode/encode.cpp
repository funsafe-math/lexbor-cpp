#include "punycode.h"
#include <iostream>
#include <string>

static lxb_status_t callback(const lxb_char_t *data, size_t len, void *,
                             bool) {
  std::cout.write(reinterpret_cast<const char *>(data), len);
  return LXB_STATUS_OK;
}

int main() {
  // Read stdin.
  std::string buf((std::istreambuf_iterator<char>(std::cin)),
                  std::istreambuf_iterator<char>());

  if (!buf.empty() && buf.back() == '\n')
    buf.pop_back();
  if (!buf.empty() && buf.back() == '\r')
    buf.pop_back();

  auto status = lexbor::punycode_encode(lexbor::string_view(buf), callback, nullptr);
  if (status != LXB_STATUS_OK) {
    std::cout << "Failed encode.\n";
    return EXIT_FAILURE;
  }

  std::cout << '\n';

  return EXIT_SUCCESS;
}