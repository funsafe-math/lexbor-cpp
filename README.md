# lexbor-cpp

A thin, idiomatic C++ wrapper around [Lexbor](https://github.com/lexbor/lexbor) — the
fast, standards-compliant HTML/CSS/URL/encoding toolkit. Same modules, C++ surface:
RAII ownership, exceptions instead of status codes, enum-typed inputs, no raw pointers
in the public API.

## Features

- **RAII everywhere** — documents, parsers, selector lists, codecs, URLs free themselves;
  ownership rules are documented per class.
- **Exceptions over status codes** — `lxb_status_t` failures throw `lexbor::exception`;
  status-returning APIs are `[[nodiscard]]`.
- **Typed inputs** — `lexbor::encoding_id`, `token_type`, tag/property ids as enums where
  lexbor exposes them as macros.
- **Zero overhead by design** — header-only views over lexbor structs; no copies of DOM
  or parse trees.
- **Bundled dependency** — lexbor is fetched via CMake `FetchContent` (pinned tag), no
  system install required.

## Modules

| Module | Wrapper | lexbor module |
|--------|---------|---------------|
| HTML DOM | `document`, `element`, `node`, `attribute`, `collection` | DOM / HTML |
| HTML tokenizer | `tokenizer`, `token` | HTML |
| CSS | `css_parser`, `css_selectors`, `css_selector_list`, `stylesheet` | CSS |
| Selectors | `selectors` | CSS selectors |
| Encoding | `decoder`, `encoder` (buffer + single) | Encoding |
| URL | `url_parser`, `url` | URL |
| Unicode | `idna`, `normalizer` | Unicode |
| Punycode | `punycode_decode`, `punycode_encode` | Punycode |
| Styles | `style_init`, `element_style_*` | CSS styles |

## Usage

```cpp
#include "document.h"

lexbor::document doc("<html><body><p class='x'>hi</p></body></html>");
for (auto p : doc.body().elements_by_tag_name("p")) {
  p.serialize_pretty_to_stdout();
}
```

Parse failures, allocation failures and bad arguments throw; check `catch (const
lexbor::exception &e)` for the lexbor status.

## Build

```sh
cmake -B build -S .          # fetches lexbor, builds liblexbor_wrapper.a
cmake --build build -j
ctest --test-dir build       # 58 tests: examples + hardened + path coverage
```

Optional: `-DLEXBOR_HARDENED=ON` (default in Debug) enables runtime argument checks;
`-DLEXBOR_FUZZ=ON` builds libFuzzer harnesses in `tools/fuzz/`.

## Using from another CMake project

FetchContent the repo and link `lexbor_wrapper`; see `examples/consumer/` for a
complete minimal project:

```cmake
include(FetchContent)
FetchContent_Declare(lexbor_cpp
  GIT_REPOSITORY https://github.com/funsafe-math/lexbor-cpp.git
  GIT_TAG master)
FetchContent_MakeAvailable(lexbor_cpp)

add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE lexbor_wrapper)
```

`-DLEXBOR_CPP_URL` / `-DLEXBOR_CPP_TAG` override repository and tag (useful for
local checkouts or pinned releases).

## Examples

`examples/` ports every upstream lexbor example to C++: HTML parsing and chunked
parsing, tokenizer callbacks, CSS selectors and stylesheets, encodings, URLs, IDNA,
normalization. File-driven examples read fixtures from their directory.

## Tooling

- `tools/torture.cpp` — ASan torture harness (not in ctest).
- `tools/oom.cpp` — malloc-failure injection per API path.
- `.github/workflows/ci.yml` — build blocks merges; examples run but do not.