#include "css.h"
#include <fstream>
#include <iostream>
#include <sstream>

static lxb_status_t css_parse(lxb_css_parser_t *parser, const lxb_char_t *data,
                              size_t length);

static bool css_blank_list_rules_next(lxb_css_parser_t *,
                                      const lxb_css_syntax_token_t *, void *);

static lxb_status_t
css_blank_list_rules_end(lxb_css_parser_t *, const lxb_css_syntax_token_t *,
                         void *, bool);

static const lxb_css_syntax_cb_at_rule_t *
css_blank_at_rule_begin(lxb_css_parser_t *, const lxb_css_syntax_token_t *,
                        void *, void **);

static bool css_blank_at_rule_prelude(lxb_css_parser_t *,
                                      const lxb_css_syntax_token_t *, void *);

static lxb_status_t css_blank_at_rule_prelude_end(
    lxb_css_parser_t *, const lxb_css_syntax_token_t *, void *, bool);

static const lxb_css_syntax_cb_block_t *
css_blank_at_rule_block_begin(lxb_css_parser_t *, const lxb_css_syntax_token_t *,
                              void *, void **);

static bool css_blank_at_rule_prelude_failed(lxb_css_parser_t *,
                                             const lxb_css_syntax_token_t *,
                                             void *);

static lxb_status_t css_blank_at_rule_end(lxb_css_parser_t *,
                                          const lxb_css_syntax_token_t *,
                                          void *, bool);

static const lxb_css_syntax_cb_qualified_rule_t *
css_blank_qualified_rule_begin(lxb_css_parser_t *,
                               const lxb_css_syntax_token_t *, void *,
                               void **);

static bool css_blank_qualified_rule_prelude(lxb_css_parser_t *,
                                             const lxb_css_syntax_token_t *,
                                             void *);

static lxb_status_t css_blank_qualified_rule_prelude_end(
    lxb_css_parser_t *, const lxb_css_syntax_token_t *, void *, bool);

static const lxb_css_syntax_cb_block_t *
css_blank_qualified_rule_block_begin(
    lxb_css_parser_t *, const lxb_css_syntax_token_t *, void *, void **);

static bool css_blank_qualified_rule_prelude_failed(
    lxb_css_parser_t *, const lxb_css_syntax_token_t *, void *);

static lxb_status_t css_blank_qualified_rule_end(lxb_css_parser_t *,
                                                 const lxb_css_syntax_token_t *,
                                                 void *, bool);

static bool
css_blank_block_next(lxb_css_parser_t *, const lxb_css_syntax_token_t *,
                     void *);

static lxb_status_t
css_blank_block_end(lxb_css_parser_t *, const lxb_css_syntax_token_t *, void *,
                    bool);

static const lxb_css_syntax_cb_declarations_t *
css_blank_declarations_begin(lxb_css_parser_t *, const lxb_css_syntax_token_t *,
                             void *, void **);

static lxb_css_parser_state_f
css_blank_declaration_name(lxb_css_parser_t *, const lxb_css_syntax_token_t *,
                           void *, void **);

static bool css_blank_declaration_value(lxb_css_parser_t *,
                                        const lxb_css_syntax_token_t *,
                                        void *);

static lxb_status_t
css_blank_declaration_end(lxb_css_parser_t *, void *, void *,
                          const lxb_css_syntax_token_t *,
                          lxb_css_syntax_declaration_offset_t *, bool, bool);

static lxb_status_t css_blank_declarations_end(
    lxb_css_parser_t *, const lxb_css_syntax_token_t *, void *, bool);

static bool css_blank_declarations_bad(lxb_css_parser_t *,
                                       const lxb_css_syntax_token_t *,
                                       void *);

static const lxb_css_syntax_cb_base_t cb_list = { .failed = lxb_css_state_failed, .end = css_blank_list_rules_end };
static const lxb_css_syntax_cb_base_t cb_at = { .failed = css_blank_at_rule_prelude_failed, .end = css_blank_at_rule_end };
static const lxb_css_syntax_cb_base_t cb_q = { .failed = css_blank_qualified_rule_prelude_failed, .end = css_blank_qualified_rule_end };
static const lxb_css_syntax_cb_base_t cb_block = { .failed = lxb_css_state_failed, .end = css_blank_block_end };
static const lxb_css_syntax_cb_base_t cb_decl = { .failed = css_blank_declarations_bad, .end = css_blank_declarations_end };

static const lxb_css_syntax_cb_list_rules_t lxb_css_blank_list_rules = {
    .cb = cb_list,
    .next = css_blank_list_rules_next,
    .at_rule = css_blank_at_rule_begin,
    .qualified_rule = css_blank_qualified_rule_begin,
};

static const lxb_css_syntax_cb_at_rule_t lxb_css_blank_at_rule = {
    .cb = cb_at,
    .prelude = css_blank_at_rule_prelude,
    .prelude_end = css_blank_at_rule_prelude_end,
    .block = css_blank_at_rule_block_begin,
};

static const lxb_css_syntax_cb_qualified_rule_t lxb_css_blank_qualified_rule = {
    .cb = cb_q,
    .prelude = css_blank_qualified_rule_prelude,
    .prelude_end = css_blank_qualified_rule_prelude_end,
    .block = css_blank_qualified_rule_block_begin,
};

static const lxb_css_syntax_cb_block_t lxb_css_blank_block = {
    .cb = cb_block,
    .next = css_blank_block_next,
    .at_rule = css_blank_at_rule_begin,
    .declarations = css_blank_declarations_begin,
    .qualified_rule = css_blank_qualified_rule_begin,
};

static const lxb_css_syntax_cb_declarations_t lxb_css_blank_declaration = {
    .cb = cb_decl,
    .name = css_blank_declaration_name,
    .end = css_blank_declaration_end,
};

static lxb_status_t token_cb_f(const lxb_char_t *data, size_t len, void *) {
  std::cout.write(reinterpret_cast<const char *>(data), len);
  return LXB_STATUS_OK;
}

static void css_consule_tokens(lxb_css_parser_t *parser,
                               const lxb_css_syntax_token_t *token) {
  std::cout << '\t';

  while (token != nullptr && token->type != LXB_CSS_SYNTAX_TOKEN__END) {
    (void) lxb_css_syntax_token_serialize(token, token_cb_f, nullptr);

    lxb_css_syntax_parser_consume(parser);
    token = lxb_css_syntax_parser_token(parser);
  }

  std::cout << '\n';
}

int main(int argc, const char *argv[]) {
  if (argc != 2) {
    std::cerr << "Usage:\n\tcolorize <file>\n";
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

  lexbor::css_parser parser;

  auto status = css_parse(parser.get(),
                          reinterpret_cast<const lxb_char_t *>(css.data()),
                          css.size());

  std::cout << '\n';

  if (status != LXB_STATUS_OK) {
    std::cerr << "Failed to parse CSS\n";
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}

static lxb_status_t css_parse(lxb_css_parser_t *parser, const lxb_char_t *data,
                              size_t length) {
  lxb_css_parser_buffer_set(parser, data, length);

  auto *rule = lxb_css_syntax_parser_list_rules_push(
      parser, &lxb_css_blank_list_rules, nullptr, nullptr,
      LXB_CSS_SYNTAX_TOKEN_UNDEF);
  if (rule == nullptr) {
    return LXB_STATUS_ERROR;
  }

  return lxb_css_syntax_parser_run(parser);
}

static bool
css_blank_list_rules_next(lxb_css_parser_t *parser,
                          const lxb_css_syntax_token_t *, void *) {
  return lxb_css_parser_success(parser);
}

static lxb_status_t css_blank_list_rules_end(lxb_css_parser_t *,
                                             const lxb_css_syntax_token_t *,
                                             void *, bool) {
  return LXB_STATUS_OK;
}

static const lxb_css_syntax_cb_at_rule_t *
css_blank_at_rule_begin(lxb_css_parser_t *, const lxb_css_syntax_token_t *token,
                        void *, void **) {
  std::cout << "At-Rule Begin\n\t";
  (void) lxb_css_syntax_token_serialize(token, token_cb_f, nullptr);
  std::cout << '\n';

  return &lxb_css_blank_at_rule;
}

static bool css_blank_at_rule_prelude(lxb_css_parser_t *parser,
                                      const lxb_css_syntax_token_t *token,
                                      void *) {
  std::cout << "At-Rule Prelude Begin\n";

  css_consule_tokens(parser, token);

  return lxb_css_parser_success(parser);
}

static lxb_status_t css_blank_at_rule_prelude_end(lxb_css_parser_t *,
                                                  const lxb_css_syntax_token_t *,
                                                  void *, bool) {
  std::cout << "At-Rule Prelude End\n";

  return LXB_STATUS_OK;
}

static const lxb_css_syntax_cb_block_t *
css_blank_at_rule_block_begin(lxb_css_parser_t *,
                              const lxb_css_syntax_token_t *, void *, void **) {
  std::cout << "At-Rule Block Begin\n";

  return &lxb_css_blank_block;
}

static bool css_blank_at_rule_prelude_failed(lxb_css_parser_t *parser,
                                             const lxb_css_syntax_token_t *,
                                             void *) {
  /* We won't be able to get in here, it's just a formality. */
  return lxb_css_parser_success(parser);
}

static lxb_status_t css_blank_at_rule_end(lxb_css_parser_t *,
                                          const lxb_css_syntax_token_t *,
                                          void *, bool) {
  std::cout << "At-Rule End\n";

  return LXB_STATUS_OK;
}

static const lxb_css_syntax_cb_qualified_rule_t *
css_blank_qualified_rule_begin(lxb_css_parser_t *,
                               const lxb_css_syntax_token_t *, void *,
                               void **) {
  std::cout << "Qualified Rule Begin\n";

  return &lxb_css_blank_qualified_rule;
}

static bool css_blank_qualified_rule_prelude(lxb_css_parser_t *parser,
                                             const lxb_css_syntax_token_t *token,
                                             void *) {
  std::cout << "Qualified Rule Prelude Begin\n";

  css_consule_tokens(parser, token);

  return lxb_css_parser_success(parser);
}

static lxb_status_t
css_blank_qualified_rule_prelude_end(lxb_css_parser_t *,
                                     const lxb_css_syntax_token_t *, void *,
                                     bool) {
  std::cout << "Qualified Rule Prelude End\n";

  return LXB_STATUS_OK;
}

static const lxb_css_syntax_cb_block_t *
css_blank_qualified_rule_block_begin(lxb_css_parser_t *,
                                     const lxb_css_syntax_token_t *, void *,
                                     void **) {
  std::cout << "Qualified Rule Block Begin\n";

  return &lxb_css_blank_block;
}

static bool css_blank_qualified_rule_prelude_failed(
    lxb_css_parser_t *parser, const lxb_css_syntax_token_t *, void *) {
  /* We won't be able to get in here, it's just a formality. */
  return lxb_css_parser_success(parser);
}

static lxb_status_t css_blank_qualified_rule_end(lxb_css_parser_t *,
                                                 const lxb_css_syntax_token_t *,
                                                 void *, bool) {
  std::cout << "Qualified Rule End\n";

  return LXB_STATUS_OK;
}

static bool css_blank_block_next(lxb_css_parser_t *parser,
                                 const lxb_css_syntax_token_t *, void *) {
  std::cout << "Block Next\n";

  return lxb_css_parser_success(parser);
}

static lxb_status_t css_blank_block_end(lxb_css_parser_t *,
                                        const lxb_css_syntax_token_t *, void *,
                                        bool) {
  std::cout << "Block End\n";

  return LXB_STATUS_OK;
}

static const lxb_css_syntax_cb_declarations_t *
css_blank_declarations_begin(lxb_css_parser_t *, const lxb_css_syntax_token_t *,
                             void *, void **) {
  std::cout << "Declarations Begin\n";

  return &lxb_css_blank_declaration;
}

static lxb_css_parser_state_f
css_blank_declaration_name(lxb_css_parser_t *, const lxb_css_syntax_token_t *token,
                           void *, void **) {
  std::cout << "Declaration Name\n\t";
  (void) lxb_css_syntax_token_serialize(token, token_cb_f, nullptr);
  std::cout << '\n';

  return css_blank_declaration_value;
}

static bool css_blank_declaration_value(lxb_css_parser_t *parser,
                                        const lxb_css_syntax_token_t *token,
                                        void *) {
  std::cout << "Declaration Value\n";

  css_consule_tokens(parser, token);

  return lxb_css_parser_success(parser);
}

static lxb_status_t
css_blank_declaration_end(lxb_css_parser_t *, void *, void *,
                          const lxb_css_syntax_token_t *,
                          lxb_css_syntax_declaration_offset_t *, bool, bool) {
  std::cout << "Declaration End\n";

  return LXB_STATUS_OK;
}

static lxb_status_t css_blank_declarations_end(lxb_css_parser_t *,
                                               const lxb_css_syntax_token_t *,
                                               void *, bool) {
  std::cout << "Declarations End\n";

  return LXB_STATUS_OK;
}

static bool css_blank_declarations_bad(lxb_css_parser_t *parser,
                                       const lxb_css_syntax_token_t *,
                                       void *) {
  /* We won't be able to get in here, it's just a formality. */
  return lxb_css_parser_success(parser);
}