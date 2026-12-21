#include "css.h"
#include <fstream>
#include <iostream>
#include <sstream>

static void colorize_cb(lxb_css_syntax_token_t *token) {
  auto *base = lxb_css_syntax_token_base(token);
  std::cout.write(reinterpret_cast<const char *>(base->begin), base->length);

  if (token->type == LXB_CSS_SYNTAX_TOKEN_DIMENSION) {
    auto *str = lxb_css_syntax_token_dimension_string(token);

    /* Ident */
    std::cout.write(reinterpret_cast<const char *>(str->base.begin),
                    str->base.length);
  }
}

int main(int argc, const char *argv[]) {
  if (argc != 2) {
    std::cerr << "print_raw <file>\n";
    return EXIT_SUCCESS;
  }

  std::ifstream file(argv[1]);
  if (!file) {
    std::cerr << "Failed to read CSS file\n";
    return EXIT_FAILURE;
  }
  std::stringstream ss;
  ss << file.rdbuf();
  auto css = ss.str();

  auto *tkz = lxb_css_syntax_tokenizer_create();
  if (tkz == nullptr) {
    std::cerr << "Failed to create CSS:Syntax parser\n";
    return EXIT_FAILURE;
  }
  auto status = lxb_css_syntax_tokenizer_init(tkz);
  if (status != LXB_STATUS_OK) {
    lxb_css_syntax_tokenizer_destroy(tkz);
    std::cerr << "Failed to init CSS:Syntax parser\n";
    return EXIT_FAILURE;
  }

  tkz->with_comment = true;

  lxb_css_syntax_tokenizer_buffer_set(
      tkz, reinterpret_cast<const lxb_char_t *>(css.data()), css.size());

  lxb_css_syntax_token_type_t type;

  do {
    auto *token = lxb_css_syntax_token(tkz);
    if (token == nullptr) {
      std::cerr << "Failed to parse CSS\n";
      lxb_css_syntax_tokenizer_destroy(tkz);
      return EXIT_FAILURE;
    }

    colorize_cb(token);

    type = lxb_css_syntax_token_type(token);

    lxb_css_syntax_token_consume(tkz);
  } while (type != LXB_CSS_SYNTAX_TOKEN__EOF);

  lxb_css_syntax_tokenizer_destroy(tkz);

  std::cout << '\n';

  return EXIT_SUCCESS;
}
