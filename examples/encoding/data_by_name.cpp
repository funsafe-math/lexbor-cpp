#include "codec.h"
#include <cstdio>

int main() {
  auto *enc_data = lexbor::encoding_data_by_pre_name("uTf-8");
  if (enc_data == nullptr) {
    return EXIT_FAILURE;
  }

  std::printf("%s\n", enc_data->name);

  return EXIT_SUCCESS;
}
