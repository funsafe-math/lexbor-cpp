#pragma once
#include "document.h"
#include "utils.h"
#include <lexbor/html/parser.h>

namespace lexbor {

// Wrapper around lxb_html_parser_t: reusable parser producing documents.
class parser {
  lxb_html_parser_t *m_parser = nullptr;

public:
  parser();
  ~parser();

  parser(const parser &) = delete;
  parser &operator=(const parser &) = delete;

  document parse(const string_view html);

  document parse_chunk_begin();
  void parse_chunk_process(const string_view chunk);
  void parse_chunk_end();
};

} // namespace lexbor
