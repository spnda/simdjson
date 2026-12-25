// Exercises the key-selector-based reflective deserializer, which is the
// default for reflective tag_invoke: a compile-time key_selector +
// object::for_each single pass instead of one obj[key] lookup per member.
// (It can be disabled with -DSIMDJSON_DISABLE_KEY_SELECTOR_REFLECTION=1.) The
// point of this path is to deserialize structs correctly even when the JSON
// keys are NOT in declaration order, so the tests below deliberately scramble
// the key order.
#include "simdjson.h"
#include <optional>
#include <string>
#include <vector>
#include "test_ondemand.h"

#if SIMDJSON_STATIC_REFLECTION

namespace {

using namespace simdjson;

// Default member initializers keep -Weffc++ happy; reflective deserialization
// overwrites these fields from the JSON.
struct User {
  uint64_t id = 0;
  std::string screen_name{};
  std::optional<std::string> location{};
  bool verified = false;
};

struct Tweet {
  uint64_t id = 0;
  std::string text{};
  uint64_t retweet_count = 0;
  User user{};
};

struct Flat {
  uint64_t id = 0;
  std::string text{};
  uint64_t retweet_count = 0;
};

// A member name longer than the OLD 31-character key_selector limit but within
// the current 63-character limit (34 characters). This now goes through the
// key-selector path (no fallback) and must still deserialize correctly.
struct MediumKeyConfig {
  uint64_t number_of_simultaneous_connections = 0; // 34 characters
  uint64_t id = 0;
};

// A member name longer than the 63-character key_selector limit (69 characters).
// On the key-selector path this would be a static_assert; the deserializer must
// detect that the keys do not fit and silently fall back to a scan of the
// object, so this struct still compiles and deserializes correctly by default. (Regression test for the second review issue on PR #2774.)
struct OverLimitConfig {
  uint64_t a_very_long_member_name_that_exceeds_the_sixty_three_char_limit_padxx = 0; // 69 chars
  uint64_t id = 0;
};

// Field renaming can map a member to a JSON key that key_selector cannot accept:
// one containing a forbidden character (here a backslash and a double-quote). On
// the key-selector path these are rejected at compile time, so the deserializer
// must detect the unfit keys and silently fall back to a scan of the object.
// The renamed members are optional and absent here, so the fallback leaves them
// empty; the plain member is present. (A null byte cannot reach this point: the
// key travels through the pipeline as a C string and is truncated at the null.)
struct ForbiddenKeyChars {
  [[= simdjson::rename<"back\\slash">]] std::optional<uint64_t> a{};
  [[= simdjson::rename<"qu\"ote">]]     std::optional<uint64_t> b{};
  uint64_t id = 0;
};

// Two members accepting the same JSON key (e.g. both renamed to "shared") are
// rejected at compile time: one JSON key cannot fill several members.

bool flat_out_of_order() {
  TEST_START();
  // Keys deliberately out of declaration order.
  auto json = R"({ "retweet_count": 7, "id": 12345, "text": "hello world" })"_padded;
  ondemand::parser parser;
  ondemand::document doc;
  ASSERT_SUCCESS(parser.iterate(json).get(doc));
  Flat f;
  ASSERT_SUCCESS(doc.get(f));
  ASSERT_EQUAL(f.id, 12345);
  ASSERT_EQUAL(f.text, "hello world");
  ASSERT_EQUAL(f.retweet_count, 7);
  TEST_SUCCEED();
}

bool nested_out_of_order() {
  TEST_START();
  // Both the outer and the nested object have scrambled key order, and the
  // optional "location" is present here.
  auto json = R"({
    "user": {
      "verified": true,
      "location": "Montreal",
      "screen_name": "ayuu0123",
      "id": 1186275104
    },
    "retweet_count": 3,
    "text": "nested",
    "id": 99
  })"_padded;
  ondemand::parser parser;
  ondemand::document doc;
  ASSERT_SUCCESS(parser.iterate(json).get(doc));
  Tweet t;
  ASSERT_SUCCESS(doc.get(t));
  ASSERT_EQUAL(t.id, 99);
  ASSERT_EQUAL(t.text, "nested");
  ASSERT_EQUAL(t.retweet_count, 3);
  ASSERT_EQUAL(t.user.id, 1186275104);
  ASSERT_EQUAL(t.user.screen_name, "ayuu0123");
  ASSERT_TRUE(t.user.location.has_value());
  ASSERT_EQUAL(t.user.location.value(), "Montreal");
  ASSERT_TRUE(t.user.verified);
  TEST_SUCCEED();
}

// Optional members between required ones, of types that for_each reads in place and others.
struct Mixed {
  uint64_t a = 0;
  std::optional<uint64_t> b{};
  double c = 0;
  std::optional<std::string> d{};
  std::vector<int64_t> e{};
  uint64_t f = 0;
};

// Every combination of missing members: only the optional ones may be absent.
bool mixed_missing_members() {
  TEST_START();
  const std::string_view fields[] = {R"("a":1)", R"("b":2)", R"("c":3.5)", R"("d":"four")", R"("e":[-5])", R"("f":6)"};
  constexpr unsigned OPTIONAL_FIELDS = 0b001010;
  for (unsigned present = 0; present < 64; ++present) {
    // The unknown field and the repeated keys must neither count nor change a value.
    std::string text = R"({"unknown":{"a":9})";
    for (const int last : {5, 0}) {
      for (int i = last; i >= 0 && i < 6; last == 5 ? --i : ++i) {
        if ((present >> i) & 1) {
          text += "," + std::string(last == 5 || i != 0 ? fields[i] : std::string_view(R"("a":"repeated")"));
        }
      }
    }
    const padded_string json(text + "}");
    ondemand::parser parser;
    ondemand::document doc;
    ASSERT_SUCCESS(parser.iterate(json).get(doc));
    Mixed m;
    const simdjson::error_code error = doc.get(m);
    if ((present | OPTIONAL_FIELDS) != 63) {
      ASSERT_ERROR(error, NO_SUCH_FIELD);
      continue;
    }
    ASSERT_SUCCESS(error);
    ASSERT_EQUAL(m.a, 1);
    ASSERT_EQUAL(m.c, 3.5);
    ASSERT_EQUAL(m.e.size(), 1);
    ASSERT_EQUAL(m.e[0], -5);
    ASSERT_EQUAL(m.f, 6);
    ASSERT_EQUAL(m.b.has_value(), (present >> 1) & 1);
    ASSERT_EQUAL(m.b.value_or(2), 2);
    ASSERT_EQUAL(m.d.has_value(), (present >> 3) & 1);
    ASSERT_EQUAL(m.d.value_or("four"), "four");
  }
  TEST_SUCCEED();
}

// More members than one word has bits.
struct Large {
  uint64_t m0 = 0;
  uint64_t m1 = 0;
  uint64_t m2 = 0;
  uint64_t m3 = 0;
  uint64_t m4 = 0;
  uint64_t m5 = 0;
  uint64_t m6 = 0;
  uint64_t m7 = 0;
  uint64_t m8 = 0;
  uint64_t m9 = 0;
  uint64_t m10 = 0;
  uint64_t m11 = 0;
  uint64_t m12 = 0;
  uint64_t m13 = 0;
  uint64_t m14 = 0;
  uint64_t m15 = 0;
  uint64_t m16 = 0;
  uint64_t m17 = 0;
  uint64_t m18 = 0;
  uint64_t m19 = 0;
  uint64_t m20 = 0;
  uint64_t m21 = 0;
  uint64_t m22 = 0;
  uint64_t m23 = 0;
  uint64_t m24 = 0;
  uint64_t m25 = 0;
  uint64_t m26 = 0;
  uint64_t m27 = 0;
  uint64_t m28 = 0;
  uint64_t m29 = 0;
  uint64_t m30 = 0;
  uint64_t m31 = 0;
  uint64_t m32 = 0;
  uint64_t m33 = 0;
  uint64_t m34 = 0;
  uint64_t m35 = 0;
  uint64_t m36 = 0;
  uint64_t m37 = 0;
  uint64_t m38 = 0;
  uint64_t m39 = 0;
  uint64_t m40 = 0;
  uint64_t m41 = 0;
  uint64_t m42 = 0;
  uint64_t m43 = 0;
  uint64_t m44 = 0;
  uint64_t m45 = 0;
  uint64_t m46 = 0;
  uint64_t m47 = 0;
  uint64_t m48 = 0;
  uint64_t m49 = 0;
  uint64_t m50 = 0;
  uint64_t m51 = 0;
  uint64_t m52 = 0;
  uint64_t m53 = 0;
  uint64_t m54 = 0;
  uint64_t m55 = 0;
  uint64_t m56 = 0;
  uint64_t m57 = 0;
  uint64_t m58 = 0;
  uint64_t m59 = 0;
  uint64_t m60 = 0;
  uint64_t m61 = 0;
  uint64_t m62 = 0;
  uint64_t m63 = 0;
  uint64_t m64 = 0;
  uint64_t m65 = 0;
  uint64_t m66 = 0;
  uint64_t m67 = 0;
  uint64_t m68 = 0;
  uint64_t m69 = 0;
  std::optional<uint64_t> last{};
};

bool more_than_64_members() {
  TEST_START();
  std::string text = "{";
  for (int i = 69; i >= 0; --i) {
    text += "\"m" + std::to_string(i) + "\":" + std::to_string(i + 1) + ",";
  }
  const padded_string json(text + "\"last\":71}");
  const padded_string incomplete(text.substr(0, text.size() - std::string_view("\"m0\":1,").size()) + "\"last\":71}");
  ondemand::parser parser;
  ondemand::document doc;
  ASSERT_SUCCESS(parser.iterate(json).get(doc));
  Large large;
  ASSERT_SUCCESS(doc.get(large));
  ASSERT_EQUAL(large.m0, 1);
  ASSERT_EQUAL(large.m35, 36);
  ASSERT_EQUAL(large.m69, 70);
  ASSERT_EQUAL(large.last.value_or(0), 71);

  ASSERT_SUCCESS(parser.iterate(incomplete).get(doc));
  ASSERT_ERROR(doc.get(large), NO_SUCH_FIELD);
  TEST_SUCCEED();
}

bool optional_missing() {
  TEST_START();
  // "location" is absent: the optional member must be left empty, not error.
  auto json = R"({
    "user": { "id": 7, "screen_name": "nobody", "verified": false },
    "id": 1, "text": "t", "retweet_count": 0
  })"_padded;
  ondemand::parser parser;
  ondemand::document doc;
  ASSERT_SUCCESS(parser.iterate(json).get(doc));
  Tweet t;
  ASSERT_SUCCESS(doc.get(t));
  ASSERT_EQUAL(t.user.id, 7);
  ASSERT_EQUAL(t.user.screen_name, "nobody");
  ASSERT_FALSE(t.user.location.has_value());
  ASSERT_FALSE(t.user.verified);
  TEST_SUCCEED();
}

// A 34-character member name fits the current 63-character key_selector limit, so
// it deserializes through the key-selector path (no fallback).
bool medium_member_name_uses_selector() {
  TEST_START();
  // Keys deliberately out of declaration order.
  auto json = R"({ "id": 99, "number_of_simultaneous_connections": 1234 })"_padded;
  ondemand::parser parser;
  ondemand::document doc;
  ASSERT_SUCCESS(parser.iterate(json).get(doc));
  MediumKeyConfig c;
  ASSERT_SUCCESS(doc.get(c));
  ASSERT_EQUAL(c.number_of_simultaneous_connections, 1234);
  ASSERT_EQUAL(c.id, 99);
  TEST_SUCCEED();
}

// A member name beyond the 63-character key_selector limit must make the
// deserializer fall back to a scan of the object rather than failing to
// compile.
bool long_member_name_falls_back() {
  TEST_START();
  // Keys deliberately out of declaration order to exercise the unordered lookups
  // of the fallback path.
  auto json = R"({ "id": 99, "a_very_long_member_name_that_exceeds_the_sixty_three_char_limit_padxx": 1234 })"_padded;
  ondemand::parser parser;
  ondemand::document doc;
  ASSERT_SUCCESS(parser.iterate(json).get(doc));
  OverLimitConfig c;
  ASSERT_SUCCESS(doc.get(c));
  ASSERT_EQUAL(c.a_very_long_member_name_that_exceeds_the_sixty_three_char_limit_padxx, 1234);
  ASSERT_EQUAL(c.id, 99);
  TEST_SUCCEED();
}

// A renamed key with a forbidden character must make the deserializer fall back
// to a scan of the object (compiling at all proves it; the key-selector path
// would reject the key at compile time).
bool forbidden_key_chars_fall_back() {
  TEST_START();
  auto json = R"({ "id": 7 })"_padded;
  ondemand::parser parser;
  ondemand::document doc;
  ASSERT_SUCCESS(parser.iterate(json).get(doc));
  ForbiddenKeyChars c;
  ASSERT_SUCCESS(doc.get(c));
  ASSERT_EQUAL(c.id, 7);
  ASSERT_FALSE(c.a.has_value());
  ASSERT_FALSE(c.b.has_value());
  // The scan compares unescaped keys, so the escaped keys are found.
  auto escaped = R"({ "qu\"ote": 2, "id": 8, "back\\slash": 1 })"_padded;
  ASSERT_SUCCESS(parser.iterate(escaped).get(doc));
  ForbiddenKeyChars d;
  ASSERT_SUCCESS(doc.get(d));
  ASSERT_EQUAL(d.id, 8);
  ASSERT_EQUAL(d.a.value(), 1);
  ASSERT_EQUAL(d.b.value(), 2);
  TEST_SUCCEED();
}

enum class Color { red, green = 7, blue, crimson = red };
enum class Annotated { first [[= simdjson::rename<"1st">, = simdjson::alias<"first">]], second };
// A key_selector cannot hold a key with a quote.
enum class Quoted { plain, quoted [[= simdjson::rename<"a\"b">]] };
enum class Empty {};

template <typename E>
bool reads_enum(std::string_view text, simdjson::error_code expected_error, E expected = E{}) {
  ondemand::parser parser;
  ondemand::document doc;
  // As an element of an array, and as the whole document.
  const padded_string in_array("[" + std::string(text) + ",1]");
  ondemand::array array;
  E value{};
  size_t count = 0;
  ASSERT_SUCCESS(parser.iterate(in_array).get(doc));
  ASSERT_SUCCESS(doc.get_array().get(array));
  for (auto element : array) {
    if (count++ == 0) {
      ASSERT_ERROR(element.get(value), expected_error);
      ASSERT_TRUE(value == expected);
    }
  }
  ASSERT_EQUAL(count, 2);

  const padded_string whole(text);
  value = E{};
  ASSERT_SUCCESS(parser.iterate(whole).get(doc));
  ASSERT_ERROR(doc.get(value), expected_error);
  ASSERT_TRUE(value == expected);
  return true;
}

bool enum_names() {
  TEST_START();
  ASSERT_TRUE(reads_enum(R"("red")", SUCCESS, Color::red));
  ASSERT_TRUE(reads_enum(R"("green")", SUCCESS, Color::green));
  ASSERT_TRUE(reads_enum(R"("blue")", SUCCESS, Color::blue));
  ASSERT_TRUE(reads_enum(R"("crimson")", SUCCESS, Color::red));
  // The same name with an escaped character.
  ASSERT_TRUE(reads_enum(R"("gr\u0065en")", SUCCESS, Color::green));
  ASSERT_TRUE(reads_enum<Color>(R"("gree")", INCORRECT_TYPE));
  ASSERT_TRUE(reads_enum<Color>(R"("greens")", INCORRECT_TYPE));
  ASSERT_TRUE(reads_enum<Color>(R"("")", INCORRECT_TYPE));
  ASSERT_TRUE(reads_enum<Color>(R"("green\"")", INCORRECT_TYPE));
  ASSERT_TRUE(reads_enum<Color>(R"("gr\een")", STRING_ERROR));
  ASSERT_TRUE(reads_enum<Color>("7", INCORRECT_TYPE));
  ASSERT_TRUE(reads_enum<Color>("null", INCORRECT_TYPE));

  ASSERT_TRUE(reads_enum(R"("1st")", SUCCESS, Annotated::first));
  ASSERT_TRUE(reads_enum(R"("first")", SUCCESS, Annotated::first));
  ASSERT_TRUE(reads_enum(R"("second")", SUCCESS, Annotated::second));

  ASSERT_TRUE(reads_enum(R"("plain")", SUCCESS, Quoted::plain));
  ASSERT_TRUE(reads_enum(R"("a\"b")", SUCCESS, Quoted::quoted));
  ASSERT_TRUE(reads_enum<Empty>(R"("none")", INCORRECT_TYPE));
  TEST_SUCCEED();
}

bool run() {
  return flat_out_of_order() &&
         nested_out_of_order() &&
         optional_missing() &&
         mixed_missing_members() &&
         more_than_64_members() &&
         enum_names() &&
         medium_member_name_uses_selector() &&
         long_member_name_falls_back() &&
         forbidden_key_chars_fall_back() &&
         true;
}

} // namespace

int main(int argc, char *argv[]) {
  return test_main(argc, argv, run);
}

#else

int main() { return 0; }

#endif
