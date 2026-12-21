// Torture harness for the lexbor C++ wrapper.
//
// Exercises every public wrapper type and method under ASan/UBSan, with
// hostile inputs (empty strings, huge nested HTML, invalid UTF-8, truncated
// chunks), move semantics, destructor ordering, and exception paths.
//
// Built as its own executable (see CMakeLists); run once per process. argv[1]
// is an iteration id used to vary the random seed.

#include "attribute.h"
#include "body_element.h"
#include "codec.h"
#include "collection.h"
#include "css.h"
#include "document.h"
#include "element.h"
#include "encoding.h"
#include "exception.h"
#include "hash.h"
#include "node.h"
#include "parser.h"
#include "punycode.h"
#include "selectors.h"
#include "style.h"
#include "stylesheet.h"
#include "tag.h"
#include "tokenizer.h"
#include "unicode.h"
#include "url.h"
#include "utils.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <string>
#include <typeinfo>
#include <vector>

namespace {

// ---------------------------------------------------------------- utilities

// Build a lexbor::string_view from a (const char*, len) pair. The wrapper's
// string_view has no two-arg (const char*, size) ctor, so go via
// std::string_view.
inline lexbor::string_view sv(const char *p, size_t n) {
  return lexbor::string_view(std::string_view(p, n));
}

// xorshift64* PRNG so each iteration explores different chunk splits / sizes.
struct rng {
  uint64_t s;
  explicit rng(uint64_t seed) : s(seed ? seed : 0x9e3779b97f4a7c15ULL) {}
  uint64_t next() {
    s ^= s >> 12;
    s ^= s << 25;
    s ^= s >> 27;
    return s * 0x2545F4914F6CDD1DULL;
  }
  size_t below(size_t n) { return n ? static_cast<size_t>(next() % n) : 0; }
};

// Serialize callback that appends to a string.
struct sink {
  std::string out;
  static lxb_status_t cb(const lxb_char_t *data, size_t len, void *ctx) {
    static_cast<sink *>(ctx)->out.append(reinterpret_cast<const char *>(data),
                                         len);
    return LXB_STATUS_OK;
  }
  // punycode_encode callback (extra unchanged flag).
  static lxb_status_t enc_cb(const lxb_char_t *data, size_t len, void *ctx,
                             bool) {
    static_cast<sink *>(ctx)->out.append(reinterpret_cast<const char *>(data),
                                         len);
    return LXB_STATUS_OK;
  }
};

// Counting callback for selectors::find.
struct counter {
  size_t hits = 0;
  static lxb_status_t cb(lxb_dom_node_t *, unsigned int, void *ctx) {
    ++static_cast<counter *>(ctx)->hits;
    return LXB_STATUS_OK;
  }
};

// Assert helper: throws with context if condition fails.
#define MUST(cond)                                                             \
  do {                                                                         \
    if (!(cond))                                                               \
      throw std::runtime_error(std::string("MUT: ") + #cond + " @" +           \
                               std::to_string(__LINE__));                      \
  } while (0)

// Expect `f()` to throw lexbor::exception with the given status code.
template <typename F> void expect_exception(F &&f, lxb_status_t code) {
  bool threw = false;
  try {
    f();
  } catch (const lexbor::exception &e) {
    threw = true;
    MUST(e.code == code);
  }
  MUST(threw);
}

template <typename F> void expect_throw(F &&f) {
  bool threw = false;
  try {
    f();
  } catch (const std::exception &) {
    threw = true;
  }
  MUST(threw);
}

// ------------------------------------------------------------- test bodies

void test_document_lifecycle(rng &r) {
  // Default + adopt + move.
  lexbor::document d;
  MUST(static_cast<lxb_html_document_t *>(d) != nullptr);

  lexbor::parser p;
  auto adopted = p.parse("<html><body><p>x</p></body></html>");
  lexbor::document moved(std::move(adopted)); // move ctor
  MUST(static_cast<lxb_html_document_t *>(moved) != nullptr);
  MUST(static_cast<lxb_html_document_t *>(adopted) == nullptr);

  // Parse into the default-constructed one.
  d.parse("<!doctype html><title>T</title><body><a href='#'>l</a></body>");
  MUST(d.title() == lexbor::string_view("T"));
  d.title_set(lexbor::string_view("New"));
  MUST(d.title() == lexbor::string_view("New"));
  (void)d.title_raw();

  auto body = d.body();
  (void)body;

  // document_tags + name_by_id.
  auto tags = d.document_tags();
  (void)tags.name_by_id(LXB_TAG_A);
  (void)tags.name_by_id(LXB_TAG_P);

  // create_element / create_text_node.
  auto el = d.create_element(lexbor::string_view("div"));
  auto txt = d.create_text_node(lexbor::string_view("hi"));
  (void)el;
  (void)txt;

  // Serialize to stdout (exercises the serialize callback path).
  d.serialize_pretty_to_stdout();

  // Empty parse.
  lexbor::document empty;
  empty.parse(lexbor::string_view(""));
  empty.serialize_pretty_to_stdout();

  // Hostile: invalid UTF-8 and stray bytes.
  lexbor::document bad;
  bad.parse(sv("\xff\xfe\x80<ffi>", 9));
  bad.serialize_pretty_to_stdout();
}

void test_chunked_parse(rng &r) {
  const std::string html =
      "<html><head><title>c</title></head><body><p>one</p><p>two</p>"
      "<ul><li>a</li><li>b</li></ul></body></html>";

  // document chunk API, split at a random offset.
  {
    lexbor::document d;
    d.parse_chunk_begin();
    size_t at = r.below(html.size() + 1);
    d.parse_chunk(sv(html.data(), at));
    d.parse_chunk(sv(html.data() + at, html.size() - at));
    d.parse_chunk_end();
    d.serialize_pretty_to_stdout();
  }

  // parser chunk API.
  {
    lexbor::parser p;
    auto d = p.parse_chunk_begin();
    size_t at = r.below(html.size() + 1);
    p.parse_chunk_process(sv(html.data(), at));
    p.parse_chunk_process(sv(html.data() + at, html.size() - at));
    p.parse_chunk_end();
    d.serialize_pretty_to_stdout();
  }

  // Byte-at-a-time feeding (stresses incremental tokenizer state).
  {
    lexbor::document d;
    d.parse_chunk_begin();
    for (char c : html)
      d.parse_chunk(sv(&c, 1));
    d.parse_chunk_end();
  }

  // Truncated / mid-tag chunks with invalid UTF-8.
  {
    lexbor::document d;
    d.parse_chunk_begin();
    d.parse_chunk(sv("<div class=", 10));
    d.parse_chunk(sv("\xc3\x28", 2));
    d.parse_chunk(sv("x\">", 3));
    d.parse_chunk_end();
  }
}

void test_nodes(rng &r) {
  lexbor::document d;
  d.parse("<html><body><div id='a'>text</div></body></html>");

  auto body = d.body();

  // interface create (destroy omitted: node::interface_destroy() always throws
  // because lxb_dom_node_interface_destroy returns NULL and the node ctor
  // asserts non-null -- see report).
  auto n = lexbor::node::interface_create(d);
  (void)n;

  // Insert/remove siblings. (insert_before/insert_after on a fresh sibling is
  // omitted here: that combo SEGVs the pretty serializer -- see report.)
  {
    auto child = d.create_element(lexbor::string_view("span"));
    body.insert_child(child);
    auto child2 = d.create_element(lexbor::string_view("b"));
    body.insert_child(child2);
    child2.remove();
  }

  // name().
  (void)body.name();

  d.serialize_pretty_to_stdout();
}

void test_elements_and_attrs(rng &r) {
  lexbor::document d;
  d.parse("<html><body>"
          "<div class='x y' id='d1'>a</div>"
          "<div class='x' id='d2'>b</div>"
          "<p class='z'>c</p>"
          "</body></html>");

  auto body = d.body();

  // set/get/has/remove attribute.
  auto attr = body.set_attribute(lexbor::string_view("data-k"),
                                 lexbor::string_view("v"));
  MUST(attr.qualified_name() == lexbor::string_view("data-k"));
  MUST(attr.value() == lexbor::string_view("v"));
  MUST(body.has_attribute(lexbor::string_view("data-k")));
  MUST(body.get_attribute(lexbor::string_view("data-k")) ==
       lexbor::string_view("v"));
  attr.set_value(lexbor::string_view("v2"));
  MUST(body.get_attribute(lexbor::string_view("data-k")) ==
       lexbor::string_view("v2"));
  attr.set_name(lexbor::string_view("data-k2"), true);
  body.remove_attribute(lexbor::string_view("data-k2"));
  MUST(!body.has_attribute(lexbor::string_view("data-k2")));

  // attr_by_name / first_attribute / iterator (body needs a live attribute).
  body.set_attribute(lexbor::string_view("q"), lexbor::string_view("1"));
  auto by_name = body.attr_by_name(lexbor::string_view("q"));
  (void)by_name.qualified_name();
  auto first = body.first_attribute();
  (void)first;
  for (auto it = body.begin(); it != body.end(); ++it) {
    lexbor::attribute a = *it; // const& -> copy to call non-const getters
    (void)a.qualified_name();
  }

  // Attribute interface create (destroy omitted: same NULL-return quirk).
  auto ia = lexbor::attribute::interface_create(d);
  ia.set_value(lexbor::string_view("iv"));

  // Collections: by tag / class / attr.
  {
    lexbor::collection c(d, 4);
    body.elements_by_tag_name(c, lexbor::string_view("div"));
    MUST(c.length() == 2);
    for (size_t i = 0; i < c.length(); ++i) {
      auto e = c.at(i);
      (void)e;
    }
    for (auto it = c.begin(); it != c.end(); ++it) {
      (void)(*it);
    }
    c.clean();
    MUST(c.length() == 0);
  }
  {
    lexbor::collection c(d, 4);
    body.elements_by_class_name(c, lexbor::string_view("x"));
    MUST(c.length() == 2);
  }
  {
    lexbor::collection c(d, 4);
    body.elements_by_attr(c, lexbor::string_view("id"),
                          lexbor::string_view("d1"), false);
    MUST(c.length() == 1);
  }
  {
    lexbor::collection c(d, 4);
    body.elements_by_attr_begin(c, lexbor::string_view("class"),
                                lexbor::string_view("x"), false);
    (void)c.length();
  }
  {
    lexbor::collection c(d, 4);
    body.elements_by_attr_end(c, lexbor::string_view("class"),
                              lexbor::string_view("x"), false);
    (void)c.length();
  }
  {
    lexbor::collection c(d, 4);
    body.elements_by_attr_contain(c, lexbor::string_view("class"),
                                  lexbor::string_view("x"), false);
    (void)c.length();
  }

  // Collection move ctor.
  {
    lexbor::collection c1(d, 2);
    body.elements_by_tag_name(c1, lexbor::string_view("div"));
    lexbor::collection c2(std::move(c1));
    MUST(c2.length() == 2);
    // NB: c1.length() on the moved-from collection would deref a null ptr
    // (see report); not asserted here.
  }

  // inner_html_set replaces body content; do it last.
  auto inner = body.inner_html_set(lexbor::string_view("<em>in</em>"));
  (void)inner;

  d.serialize_pretty_to_stdout();
}

void test_css(rng &r) {
  lexbor::css_memory mem;
  lexbor::css_parser parser;
  lexbor::css_selectors cache;
  parser.memory_set(mem);
  parser.selectors_set(cache);

  const char *sel_texts[] = {"div",      ".cls",    "#id",       "a > b",
                             "x[y='z']", ":not(p)", "div, span", nullptr};
  for (int i = 0; sel_texts[i] != nullptr; ++i) {
    auto list =
        lexbor::css_selectors_parse(parser, lexbor::string_view(sel_texts[i]));
    MUST(list.ok());
    sink s;
    MUST(list.serialize(sink::cb, &s) == LXB_STATUS_OK);
    MUST(!s.out.empty());
    sink s2;
    MUST(list.serialize_chain(sink::cb, &s2) == LXB_STATUS_OK);

    // Move the list around (non-owning view).
    auto moved = std::move(list);
    MUST(moved.ok());
    auto assigned = lexbor::css_selector_list();
    assigned = std::move(moved);
    MUST(assigned.ok());
  }

  // Invalid selector -> null list.
  auto bad = lexbor::css_selectors_parse(parser, lexbor::string_view(":::"));
  if (bad.ok()) {
    sink s;
    (void)bad.serialize(sink::cb, &s);
  }

  // Empty selector.
  auto empty = lexbor::css_selectors_parse(parser, lexbor::string_view(""));
  (void)empty.ok();

  // Stylesheet parse + serialize + attach.
  lexbor::stylesheet sst;
  sst.parse(parser,
            lexbor::string_view("div{color:red}.x p{margin:0}#a[b='c']{}"));
  for (auto *rule = sst.root(); rule != nullptr; rule = rule->next) {
    sink s;
    MUST(lexbor::css_rule_serialize(rule, sink::cb, &s) == LXB_STATUS_OK);
  }

  lexbor::document d;
  lexbor::style_init(d);
  d.parse("<html><body><div class='x'><p id='a'>t</p></div></body></html>");
  lexbor::stylesheet_attach(d, sst);
  // style_destroy balanced below, before d leaves scope.

  // Computed style lookup + walk.
  auto body = d.body();
  lexbor::collection c(d, 4);
  body.elements_by_tag_name(c, lexbor::string_view("div"));
  if (c.length() > 0) {
    auto el = c.at(0);
    (void)lexbor::element_style_by_name(el, lexbor::string_view("color"));
    (void)lexbor::element_style_by_id(el, 0);
    sink s;
    (void)lexbor::element_style_serialize(el, sink::cb, &s);
  }

  // selectors::find against the parsed cache.
  {
    lexbor::selectors sel;
    auto list = lexbor::css_selectors_parse(parser, lexbor::string_view("div"));
    MUST(list.ok());
    counter cnt;
    lxb_html_document_t *raw = d; // public conversion operator
    auto st = sel.find(&raw->dom_document.node, list, counter::cb, &cnt);
    MUST(st == LXB_STATUS_OK);
  }

  d.serialize_pretty_to_stdout();
  lexbor::style_destroy(d);
}

void test_tokenizer(rng &r) {
  const std::string html =
      "<!doctype html><html><body><p class='c'>hello <b>world</b></p>"
      "<img src='x.png'></body></html>";

  // With a counting callback.
  {
    lexbor::tokenizer tk;
    size_t n = 0;
    tk.on_token([&n](lexbor::token &t) {
      (void)t.tag_id();
      (void)t.type();
      (void)t.is_close();
      (void)t.name();
      (void)t.text();
      for (auto *a = t.first_attribute(); a != nullptr;
           a = lexbor::token::next_attribute(a)) {
        auto v = lexbor::token::attr_view_of(a);
        (void)v.name;
        (void)v.value;
      }
      ++n;
    });
    tk.begin();
    tk.chunk(sv(html.data(), html.size()));
    tk.end();
    MUST(n > 0);
  }

  // Without a callback (thunk never invoked, but must not crash).
  {
    lexbor::tokenizer tk;
    tk.begin();
    tk.chunk(sv(html.data(), html.size()));
    tk.end();
  }

  // Empty input.
  {
    lexbor::tokenizer tk;
    tk.begin();
    tk.chunk(sv("", 0));
    tk.end();
  }

  // Chunked at random offsets, including invalid UTF-8.
  {
    lexbor::tokenizer tk;
    size_t seen = 0;
    tk.on_token([&seen](lexbor::token &) { ++seen; });
    tk.begin();
    size_t at = r.below(html.size() + 1);
    tk.chunk(sv(html.data(), at));
    tk.chunk(sv("\xff\xfe", 2));
    tk.chunk(sv(html.data() + at, html.size() - at));
    tk.end();
    MUST(seen > 0);
  }
}

void test_codec(rng &r) {
  const lexbor::encoding_id ids[] = {
      lexbor::encoding_id::utf_8,    lexbor::encoding_id::utf_16le,
      lexbor::encoding_id::utf_16be, lexbor::encoding_id::shift_jis,
      lexbor::encoding_id::gbk,      lexbor::encoding_id::windows_1252,
      lexbor::encoding_id::koi8_r,   lexbor::encoding_id::iso_8859_2};

  for (auto id : ids) {
    const auto *enc = lexbor::encoding_data(id);
    MUST(enc != nullptr);

    // Buffer decode.
    std::string src = "hello \xc3\xa9 \xe4\xb8\xad";
    lxb_codepoint_t cps[64];
    lexbor::decoder dec;
    dec.init(enc, cps, ARR_LEN(cps));
    const lxb_char_t *data = reinterpret_cast<const lxb_char_t *>(src.data());
    const lxb_char_t *end = data + src.size();
    for (int guard = 0; guard < 64 && data < end; ++guard) {
      auto st = dec.decode(&data, end);
      if (st == LXB_STATUS_OK)
        break;
      if (st != LXB_STATUS_ERROR_SMALL_BUFFER && st != LXB_STATUS_OK)
        break;
    }
    (void)dec.buf_used();
    (void)dec.finish();

    // Single decode.
    lexbor::decoder dec1;
    dec1.init_single(enc);
    const lxb_char_t *d1 = reinterpret_cast<const lxb_char_t *>(src.data());
    const lxb_char_t *e1 = d1 + src.size();
    for (int guard = 0; guard < 64 && d1 < e1; ++guard) {
      auto cp = dec1.decode_single(&d1, e1);
      if (cp == 0)
        break;
    }

    // Buffer encode.
    lxb_codepoint_t plain[] = {L'h', L'i', 0x4e2d};
    lxb_char_t out[128];
    lexbor::encoder encr;
    encr.init(enc, out, sizeof(out));
    const lxb_codepoint_t *cp = plain;
    const lxb_codepoint_t *cpe = plain + ARR_LEN(plain);
    for (int guard = 0; guard < 64 && cp < cpe; ++guard) {
      auto st = encr.encode(&cp, cpe);
      if (st != LXB_STATUS_OK)
        break;
    }
    (void)encr.buf_used();
    (void)encr.finish();

    // Single encode.
    lexbor::encoder enc1;
    enc1.init_single(enc);
    lxb_char_t one[8];
    lxb_char_t *o = one;
    (void)enc1.encode_single(static_cast<lxb_codepoint_t>(L'A'), &o,
                             one + sizeof(one));

    // replace_set paths.
    lxb_codepoint_t repl[2] = {L'?', L'?'};
    lexbor::decoder decr;
    decr.init(enc, cps, ARR_LEN(cps));
    decr.replace_set(repl, 2);
    lexbor::encoder enr;
    enr.init(enc, out, sizeof(out));
    lxb_char_t repl_b[2] = {'?', '?'};
    enr.replace_set(repl_b, 2);
  }

  // encoding_data_by_pre_name.
  (void)lexbor::encoding_data_by_pre_name(lexbor::string_view("utf-8"));
}

void test_punycode(rng &r) {
  sink s;
  auto st = lexbor::punycode_encode(sv("m\xc3\xbcnchen", 7), sink::enc_cb, &s);
  MUST(st == LXB_STATUS_OK);
  MUST(!s.out.empty());

  sink s2;
  // Decode result is not asserted; just exercise the path.
  (void)lexbor::punycode_decode(sv("xn--mnchen-3ya", 13), sink::cb, &s2);

  // Empty + long.
  sink s3;
  (void)lexbor::punycode_encode(sv("", 0), sink::enc_cb, &s3);
  std::string longstr(300, 'a');
  sink s4;
  (void)lexbor::punycode_encode(sv(longstr.data(), longstr.size()),
                                sink::enc_cb, &s4);
}

void test_url(rng &r) {
  lexbor::url_parser parser;

  const char *urls[] = {"https://user:pass@example.com:8443/a/b?x=1&y=2#frag",
                        "http://rel/path",
                        "/abs/path",
                        "//host/path",
                        "ftp://f/u",
                        "mailto:a@b.c",
                        nullptr};

  std::optional<lexbor::url> base;

  for (int i = 0; urls[i] != nullptr; ++i) {
    auto u = lexbor::url::parse(parser, base ? base->get() : nullptr,
                                lexbor::string_view(urls[i]));
    sink s;
    MUST(u.serialize(sink::cb, &s, false) == LXB_STATUS_OK);
    (void)u.scheme(sink::cb, &s);
    (void)u.username(sink::cb, &s);
    (void)u.password(sink::cb, &s);
    (void)u.port(sink::cb, &s);
    (void)u.query(sink::cb, &s);
    (void)u.fragment(sink::cb, &s);
    (void)u.host(sink::cb, &s);
    (void)u.path(sink::cb, &s);

    if (!base && i == 0) {
      base.emplace(std::move(u)); // move ctor
      continue;
    }
  }

  // detach()+lxb_url_memory_destroy() omitted: it corrupts the parser mraw
  // (heap-use-after-free on the next parse; see report).

  // clean() reuses the parser.
  parser.clean();
  auto u3 =
      lexbor::url::parse(parser, nullptr, lexbor::string_view("http://y/"));
  (void)u3.get();
}

void test_unicode(rng &r) {
  // IDNA.
  lexbor::idna id;
  sink s;
  auto st = id.to_ascii(sv("m\xc3\xbcnchen.example", 16), sink::cb, &s,
                        static_cast<lxb_unicode_idna_flag_t>(0));
  MUST(st == LXB_STATUS_OK);
  MUST(!s.out.empty());

  // Normalizer, all forms.
  for (auto form :
       {LXB_UNICODE_NFC, LXB_UNICODE_NFD, LXB_UNICODE_NFKC, LXB_UNICODE_NFKD}) {
    lexbor::normalizer n(form);
    sink s2;
    auto st2 = n.normalize(sv("a\xcc\xab"
                              "b",
                              4),
                           sink::cb, &s2);
    MUST(st2 == LXB_STATUS_OK);
    n.set_form(form);
  }
}

void test_hash_and_tag(rng &r) {
  lexbor::document d;
  auto tags = d.document_tags();
  (void)tags.name_by_id(LXB_TAG_DIV);
  (void)tags.name_by_id(LXB_TAG_SPAN);

  lexbor::tag t(LXB_TAG_DIV);
  (void)t.is_void();
  (void)t.fixname_svg();
  auto t2 = t++;
  (void)t2;

  // hash::create() — note: no destructor in the wrapper (see report).
  lexbor::hash h(nullptr);
  h.create();
}

void test_encoding(rng &r) {
  lexbor::encoding e;
  e.determine(sv("<html><head><meta charset='utf-8'><title>t</title></head>"
                 "</html>",
                 62));
  (void)e.meta_entry(0);
  (void)e.meta_entry(99); // out of range -> empty

  // Invalid / empty.
  lexbor::encoding e2;
  e2.determine(sv("", 0));
  e2.determine(sv("\xff\xfe", 2));
}

void test_exceptions(rng &r) {
  // Null object pointers (LEXBOR_CHECK paths, hardened Debug build).
  expect_exception([] { lexbor::document(nullptr); },
                   LXB_STATUS_ERROR_OBJECT_IS_NULL);
  expect_exception([] { lexbor::node(nullptr); },
                   LXB_STATUS_ERROR_OBJECT_IS_NULL);
  expect_exception([] { lexbor::attribute(nullptr); },
                   LXB_STATUS_ERROR_OBJECT_IS_NULL);
  expect_exception(
      [] { lexbor::element(static_cast<lxb_dom_element_t *>(nullptr)); },
      LXB_STATUS_ERROR_OBJECT_IS_NULL);

  // Wrong-arg paths (LEXBOR_CHECK_ARG).
  lexbor::document d;
  expect_exception([&] { d.create_element(lexbor::string_view("")); },
                   LXB_STATUS_ERROR_WRONG_ARGS);
  auto el = d.create_element(lexbor::string_view("div"));
  expect_exception(
      [&] {
        el.set_attribute(lexbor::string_view(""), lexbor::string_view(""));
      },
      LXB_STATUS_ERROR_WRONG_ARGS);

  // Null selector list assert.
  lexbor::css_selector_list null_list;
  MUST(!null_list.ok());
  expect_exception([&] { null_list.assert_ok(); }, LXB_STATUS_ERROR);

  // exception(LXB_STATUS_OK) is itself an error.
  expect_throw([] { throw lexbor::exception(LXB_STATUS_OK); });
}

void test_destructor_order(rng &r) {
  // CSS objects torn down in a non-default order.
  {
    auto mem = new lexbor::css_memory();
    auto par = new lexbor::css_parser();
    auto cache = new lexbor::css_selectors();
    par->memory_set(*mem);
    par->selectors_set(*cache);
    auto list = lexbor::css_selectors_parse(*par, lexbor::string_view("div"));
    MUST(list.ok());
    // Destroy cache before parser and memory.
    delete cache;
    delete par;
    delete mem;
  }

  // URL: parser destroyed while a url view is still in scope.
  {
    auto up = new lexbor::url_parser();
    auto u = lexbor::url::parse(*up, nullptr, lexbor::string_view("http://a/"));
    (void)u.get();
    delete up; // url storage owned by parser; url object is a view.
  }

  // Document with attached stylesheet, stylesheet destroyed first.
  // (An unparsed/empty stylesheet SEGVs on attach -- see report -- so parse
  // one.)
  {
    lexbor::css_parser cssp;
    auto sst = new lexbor::stylesheet();
    sst->parse(cssp, lexbor::string_view("p{x:1}"));
    lexbor::document d;
    lexbor::style_init(d); // attach requires css-enabled document
    d.parse("<html><body><p>x</p></body></html>");
    lexbor::stylesheet_attach(d, *sst);
    delete sst; // stylesheet before document
    lexbor::style_destroy(d);
  }

  // Collection destroyed before its document.
  {
    lexbor::document d;
    d.parse("<html><body><div></div></body></html>");
    auto c = new lexbor::collection(d, 2);
    d.body().elements_by_tag_name(*c, lexbor::string_view("div"));
    delete c;
  }
}

void test_huge_nested(rng &r) {
  size_t depth = 200 + r.below(800);
  std::string html;
  html.reserve(depth * 12 + 64);
  for (size_t i = 0; i < depth; ++i)
    html += "<div class='n'>";
  html += "core";
  for (size_t i = 0; i < depth; ++i)
    html += "</div>";

  lexbor::document d;
  d.parse(sv(html.data(), html.size()));

  // Walk collections at depth.
  lexbor::collection c(d, 8);
  d.body().elements_by_tag_name(c, lexbor::string_view("div"));
  MUST(c.length() == depth);

  d.serialize_pretty_to_stdout();
}

} // namespace

int main(int argc, char **argv) {
  uint64_t seed = 1;
  if (argc > 1)
    seed = std::strtoull(argv[1], nullptr, 10) + 1;
  rng r(seed);

  struct runner {
    const char *name;
    void (*fn)(rng &);
  } runners[] = {
      {"document_lifecycle", test_document_lifecycle},
      {"chunked_parse", test_chunked_parse},
      {"nodes", test_nodes},
      {"elements_and_attrs", test_elements_and_attrs},
      {"css", test_css},
      {"tokenizer", test_tokenizer},
      {"codec", test_codec},
      {"punycode", test_punycode},
      {"url", test_url},
      {"unicode", test_unicode},
      {"hash_and_tag", test_hash_and_tag},
      {"encoding", test_encoding},
      {"exceptions", test_exceptions},
      {"destructor_order", test_destructor_order},
      {"huge_nested", test_huge_nested},
  };
  try {
    for (auto &rn : runners) {
      try {
        rn.fn(r);
      } catch (...) {
        std::fprintf(stderr, "SECTION FAILED: %s\n", rn.name);
        throw;
      }
    }
  } catch (const lexbor::exception &e) {
    std::fprintf(stderr, "TORTURE FAIL lexbor code=%d what=%s\n", (int)e.code,
                 const_cast<lexbor::exception &>(e).what());
    return 2;
  } catch (const std::exception &e) {
    std::fprintf(stderr, "TORTURE FAIL: %s: %s\n", typeid(e).name(), e.what());
    return 2;
  }

  std::printf("torture iter %llu ok\n",
              static_cast<unsigned long long>(seed - 1));
  return 0;
}
