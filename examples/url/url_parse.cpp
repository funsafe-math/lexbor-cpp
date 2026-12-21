#include "unicode.h"
#include "url.h"
#include <iostream>

static lxb_status_t callback(const lxb_char_t *data, size_t len, void *) {
  std::cout.write(reinterpret_cast<const char *>(data), len);
  return LXB_STATUS_OK;
}

int main() {
  const lexbor::string_view url_str =
      "https://panda:pass@тест.com:2030/path/to/hell?id=54321#comments";

  lexbor::url_parser parser;

  auto url = lexbor::url::parse(parser, nullptr, url_str);

  // Output.

  lexbor::idna idna;

  std::cout << "Source URL: " << url_str << '\n';

  std::cout << "Parsed URL: ";
  (void)url.serialize(callback, nullptr);
  std::cout << '\n';

  std::cout << "Scheme: ";
  (void)url.scheme(callback, nullptr);
  std::cout << '\n';

  std::cout << "Username: ";
  (void)url.username(callback, nullptr);
  std::cout << '\n';

  std::cout << "Password: ";
  (void)url.password(callback, nullptr);
  std::cout << '\n';

  std::cout << "Host (ASCII): ";
  (void)url.host(callback, nullptr);
  std::cout << '\n';

  std::cout << "Host (Unicode): ";
  (void)lxb_url_serialize_host_unicode(&idna.get_ref(), lxb_url_host(url.get()),
                                       callback, nullptr);
  std::cout << '\n';

  std::cout << "Port: ";
  (void)url.port(callback, nullptr);
  std::cout << '\n';

  std::cout << "Path: ";
  (void)url.path(callback, nullptr);
  std::cout << '\n';

  std::cout << "Query: ";
  (void)url.query(callback, nullptr);
  std::cout << '\n';

  std::cout << "Fragment: ";
  (void)url.fragment(callback, nullptr);
  std::cout << '\n';

  return EXIT_SUCCESS;
}
