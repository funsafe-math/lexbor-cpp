#include "parser.h"
#include "exception.h"

namespace lexbor {

parser::parser() {
  m_parser = lxb_html_parser_create();
  if (m_parser == nullptr) {
    throw std::runtime_error("Failed to create HTML parser");
  }
  auto status = lxb_html_parser_init(m_parser);
  if (status != LXB_STATUS_OK) {
    throw exception(status);
  }
}

parser::~parser() { lxb_html_parser_destroy(m_parser); }

document parser::parse(const string_view html) {
  auto *doc = lxb_html_parse(m_parser, html.data(), html.size());
  if (doc == nullptr) {
    throw std::runtime_error("Failed to create Document object");
  }
  return document(doc);
}

document parser::parse_chunk_begin() {
  auto *doc = lxb_html_parse_chunk_begin(m_parser);
  if (doc == nullptr) {
    throw std::runtime_error("Failed to create Document object");
  }
  return document(doc);
}

void parser::parse_chunk(const string_view chunk) {
  auto status = lxb_html_parse_chunk_process(m_parser, chunk.data(),
                                             chunk.size());
  if (status != LXB_STATUS_OK) {
    throw exception(status);
  }
}

void parser::parse_chunk_end() {
  auto status = lxb_html_parse_chunk_end(m_parser);
  if (status != LXB_STATUS_OK) {
    throw exception(status);
  }
}

} // namespace lexbor