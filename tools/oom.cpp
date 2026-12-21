// OOM injection: fail the Nth malloc, run one API op, survive = ok.
// Built standalone (see tools/oom.sh); not part of ctest.
#include "css.h"
#include "document.h"
#include "tokenizer.h"
#include "url.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

extern "C" void *malloc(size_t);
extern "C" void free(void *);
extern "C" void *__libc_malloc(size_t);
extern "C" void *__libc_free(void *);

static size_t g_count = 0;
static size_t g_fail_at = 0;

extern "C" void *malloc(size_t n) {
  if (g_fail_at != 0 && ++g_count == g_fail_at) {
    return nullptr;
  }
  return __libc_malloc(n);
}
extern "C" void free(void *p) { __libc_free(p); }

static void op_document() {
  lexbor::document doc("<html><body><p>x</p></body></html>");
  doc.serialize_pretty_to_stdout();
}
static void op_css() {
  lexbor::css_parser parser;
  auto list =
      lexbor::css_selectors_parse(parser, "div > .x, #y:not(:nth-child(2))");
  (void)list.ok();
}
static void op_url() {
  lexbor::url_parser up;
  auto u = lexbor::url::parse(up, nullptr, "https://ex.org/a?b=c#d");
  auto cb = [](const lxb_char_t *, size_t, void *) -> unsigned int {
    return LXB_STATUS_OK;
  };
  (void)u.host(cb, nullptr);
}
static void op_tokenizer() {
  lexbor::tokenizer tok;
  tok.on_token([](lexbor::token &) {});
  tok.begin();
  tok.chunk("<a href=x>y");
  tok.end();
}

int main(int argc, char **argv) {
  const char *want = argc > 1 ? argv[1] : "document";
  size_t n = argc > 2 ? std::strtoul(argv[2], nullptr, 10) : 1;
  g_fail_at = n;
  try {
    if (std::strcmp(want, "document") == 0)
      op_document();
    else if (std::strcmp(want, "css") == 0)
      op_css();
    else if (std::strcmp(want, "url") == 0)
      op_url();
    else if (std::strcmp(want, "tokenizer") == 0)
      op_tokenizer();
  } catch (const std::exception &e) {
    std::fprintf(stderr, "caught: %s\n", e.what());
    return 3;
  }
  return 0;
}
