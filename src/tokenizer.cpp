#include "tokenizer.h"
#include "exception.h"
#include <stdexcept>

namespace lexbor {

lxb_html_token_t *token_thunk(lxb_html_tokenizer_t *, lxb_html_token_t *token,
                              void *ctx) {
  auto *self = static_cast<tokenizer *>(ctx);
  if (self->m_cb) {
    lexbor::token view(token);
    self->m_cb(view);
  }
  return token;
}

tokenizer::tokenizer() {
  m_tkz = lxb_html_tokenizer_create();
  if (m_tkz == nullptr) {
    throw std::runtime_error("Failed to create tokenizer object");
  }
  auto status = lxb_html_tokenizer_init(m_tkz);
  if (status != LXB_STATUS_OK) {
    lxb_html_tokenizer_destroy(m_tkz);
    throw exception(status);
  }
}

tokenizer::~tokenizer() { lxb_html_tokenizer_destroy(m_tkz); }

void tokenizer::on_token(std::function<void(token &)> cb) {
  m_cb = std::move(cb);
  lxb_html_tokenizer_callback_token_done_set(m_tkz, token_thunk, this);
}

void tokenizer::begin() {
  auto status = lxb_html_tokenizer_begin(m_tkz);
  if (status != LXB_STATUS_OK) {
    throw exception(status);
  }
}

void tokenizer::chunk(const string_view data) {
  auto status = lxb_html_tokenizer_chunk(m_tkz, data.data(), data.size());
  if (status != LXB_STATUS_OK) {
    throw exception(status);
  }
}

void tokenizer::end() {
  auto status = lxb_html_tokenizer_end(m_tkz);
  if (status != LXB_STATUS_OK) {
    throw exception(status);
  }
}

} // namespace lexbor
