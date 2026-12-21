#pragma once
#include "utils.h"
#include <lexbor/core/hash.h>
#include <lexbor/tag/tag.h>
#include <stdexcept>

namespace lexbor {

class hash {
public:
  hash(lexbor_hash_t *hash_p) : ptr(hash_p) {}
  ~hash() { lexbor_hash_destroy(ptr, false); }

  void create();

protected:
  lexbor_hash_t *ptr = nullptr;
};

class tags_hash : public hash {
public:
  using hash::hash;
  const string_view name_by_id(lxb_tag_id_t tag_id);
};

} // namespace lexbor
