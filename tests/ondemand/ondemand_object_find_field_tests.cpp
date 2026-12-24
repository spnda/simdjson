#include "simdjson.h"
#include "test_ondemand.h"

#include <vector>

using namespace simdjson;

namespace object_tests {
  using namespace std;
  using simdjson::ondemand::json_type;

  bool object_find_field_unordered() {
    TEST_START();
    auto json = R"({ "a": 1, "b": 2, "c/d": 3})"_padded;
    SUBTEST("ondemand::object", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::object object;
      ASSERT_SUCCESS( doc_result.get(object) );

      ASSERT_EQUAL( object.find_field_unordered("a").get_uint64().value_unsafe(), 1 );
      ASSERT_EQUAL( object.find_field_unordered("b").get_uint64().value_unsafe(), 2 );
      ASSERT_EQUAL( object.find_field_unordered("c/d").get_uint64().value_unsafe(), 3 );

      ASSERT_EQUAL( object.find_field_unordered("a").get_uint64().value_unsafe(), 1 );
      ASSERT_ERROR( object.find_field_unordered("d"), NO_SUCH_FIELD );
      return true;
    }));
    SUBTEST("simdjson_result<ondemand::object>", test_ondemand_doc(json, [&](auto doc_result) {
      simdjson_result<ondemand::object> object;
      object = doc_result.get_object();

      ASSERT_EQUAL( object.find_field_unordered("a").get_uint64().value_unsafe(), 1 );
      ASSERT_EQUAL( object.find_field_unordered("b").get_uint64().value_unsafe(), 2 );
      ASSERT_EQUAL( object.find_field_unordered("c/d").get_uint64().value_unsafe(), 3 );

      ASSERT_EQUAL( object.find_field_unordered("a").get_uint64().value_unsafe(), 1 );
      ASSERT_ERROR( object.find_field_unordered("d"), NO_SUCH_FIELD );
      return true;
    }));
    TEST_SUCCEED();
  }

  bool document_object_find_field_unordered() {
    TEST_START();
    auto json = R"({ "a": 1, "b": 2, "c/d": 3})"_padded;
    SUBTEST("ondemand::document", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::document doc;
      ASSERT_SUCCESS( std::move(doc_result).get(doc) );
      ASSERT_EQUAL( doc.find_field_unordered("a").get_uint64().value_unsafe(), 1 );
      ASSERT_EQUAL( doc.find_field_unordered("b").get_uint64().value_unsafe(), 2 );
      ASSERT_EQUAL( doc.find_field_unordered("c/d").get_uint64().value_unsafe(), 3 );

      ASSERT_EQUAL( doc.find_field_unordered("a").get_uint64().value_unsafe(), 1 );
      ASSERT_ERROR( doc.find_field_unordered("d"), NO_SUCH_FIELD );
      return true;
    }));
    SUBTEST("simdjson_result<ondemand::document>", test_ondemand_doc(json, [&](auto doc_result) {
      ASSERT_EQUAL( doc_result.find_field_unordered("a").get_uint64().value_unsafe(), 1 );
      ASSERT_EQUAL( doc_result.find_field_unordered("b").get_uint64().value_unsafe(), 2 );
      ASSERT_EQUAL( doc_result.find_field_unordered("c/d").get_uint64().value_unsafe(), 3 );

      ASSERT_EQUAL( doc_result.find_field_unordered("a").get_uint64().value_unsafe(), 1 );
      ASSERT_ERROR( doc_result.find_field_unordered("d"), NO_SUCH_FIELD );
      return true;
    }));
    TEST_SUCCEED();
  }

  bool value_object_find_field_unordered() {
    TEST_START();
    auto json = R"({ "outer": { "a": 1, "b": 2, "c/d": 3 } })"_padded;
    SUBTEST("ondemand::value", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::value object;
      ASSERT_SUCCESS( doc_result.find_field_unordered("outer").get(object) );
      ASSERT_EQUAL( object.find_field_unordered("a").get_uint64().value_unsafe(), 1 );
      ASSERT_EQUAL( object.find_field_unordered("b").get_uint64().value_unsafe(), 2 );
      ASSERT_EQUAL( object.find_field_unordered("c/d").get_uint64().value_unsafe(), 3 );

      ASSERT_EQUAL( object.find_field_unordered("a").get_uint64().value_unsafe(), 1 );
      ASSERT_ERROR( object.find_field_unordered("d"), NO_SUCH_FIELD );
      return true;
    }));
    SUBTEST("simdjson_result<ondemand::value>", test_ondemand_doc(json, [&](auto doc_result) {
      simdjson_result<ondemand::value> object = doc_result.find_field_unordered("outer");
      ASSERT_EQUAL( object.find_field_unordered("a").get_uint64().value_unsafe(), 1 );
      ASSERT_EQUAL( object.find_field_unordered("b").get_uint64().value_unsafe(), 2 );
      ASSERT_EQUAL( object.find_field_unordered("c/d").get_uint64().value_unsafe(), 3 );

      ASSERT_EQUAL( object.find_field_unordered("a").get_uint64().value_unsafe(), 1 );
      ASSERT_ERROR( object.find_field_unordered("d"), NO_SUCH_FIELD );
      return true;
    }));
    TEST_SUCCEED();
  }

  bool object_find_field() {
    TEST_START();
    auto json = R"({ "a": 1, "b": 2, "c/d": 3})"_padded;
    SUBTEST("ondemand::object", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::object object;
      ASSERT_SUCCESS( doc_result.get(object) );

      ASSERT_EQUAL( object.find_field("a").get_uint64().value_unsafe(), 1 );
      ASSERT_EQUAL( object.find_field("b").get_uint64().value_unsafe(), 2 );
      ASSERT_EQUAL( object.find_field("c/d").get_uint64().value_unsafe(), 3 );

      ASSERT_ERROR( object.find_field("a"), NO_SUCH_FIELD );
      ASSERT_ERROR( object.find_field("d"), NO_SUCH_FIELD );
      return true;
    }));
    SUBTEST("simdjson_result<ondemand::object>", test_ondemand_doc(json, [&](auto doc_result) {
      simdjson_result<ondemand::object> object;
      object = doc_result.get_object();

      ASSERT_EQUAL( object.find_field("a").get_uint64().value_unsafe(), 1 );
      ASSERT_EQUAL( object.find_field("b").get_uint64().value_unsafe(), 2 );
      ASSERT_EQUAL( object.find_field("c/d").get_uint64().value_unsafe(), 3 );

      ASSERT_ERROR( object.find_field("a"), NO_SUCH_FIELD );
      ASSERT_ERROR( object.find_field("d"), NO_SUCH_FIELD );
      return true;
    }));
    TEST_SUCCEED();
  }

  bool document_object_find_field() {
    TEST_START();
    auto json = R"({ "a": 1, "b": 2, "c/d": 3})"_padded;
    SUBTEST("ondemand::document", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::document doc;
      ASSERT_SUCCESS( std::move(doc_result).get(doc) );
      ASSERT_EQUAL( doc.find_field("a").get_uint64().value_unsafe(), 1 );
      ASSERT_EQUAL( doc.find_field("b").get_uint64().value_unsafe(), 2 );
      ASSERT_EQUAL( doc.find_field("c/d").get_uint64().value_unsafe(), 3 );

      ASSERT_ERROR( doc.find_field("a"), NO_SUCH_FIELD );
      ASSERT_ERROR( doc.find_field("d"), NO_SUCH_FIELD );
      return true;
    }));
    SUBTEST("simdjson_result<ondemand::document>", test_ondemand_doc(json, [&](auto doc_result) {
      ASSERT_EQUAL( doc_result.find_field("a").get_uint64().value_unsafe(), 1 );
      ASSERT_EQUAL( doc_result.find_field("b").get_uint64().value_unsafe(), 2 );
      ASSERT_EQUAL( doc_result.find_field("c/d").get_uint64().value_unsafe(), 3 );

      ASSERT_ERROR( doc_result.find_field("a"), NO_SUCH_FIELD );
      ASSERT_ERROR( doc_result.find_field("d"), NO_SUCH_FIELD );
      return true;
    }));
    TEST_SUCCEED();
  }

  bool value_object_find_field() {
    TEST_START();
    auto json = R"({ "outer": { "a": 1, "b": 2, "c/d": 3 } })"_padded;
    SUBTEST("ondemand::value", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::value object;
      ASSERT_SUCCESS( doc_result.find_field("outer").get(object) );
      ASSERT_EQUAL( object.find_field("a").get_uint64().value_unsafe(), 1 );
      ASSERT_EQUAL( object.find_field("b").get_uint64().value_unsafe(), 2 );
      ASSERT_EQUAL( object.find_field("c/d").get_uint64().value_unsafe(), 3 );

      ASSERT_ERROR( object.find_field("a"), NO_SUCH_FIELD );
      ASSERT_ERROR( object.find_field("d"), NO_SUCH_FIELD );
      return true;
    }));
    SUBTEST("simdjson_result<ondemand::value>", test_ondemand_doc(json, [&](auto doc_result) {
      simdjson_result<ondemand::value> object = doc_result.find_field("outer");
      ASSERT_EQUAL( object.find_field("a").get_uint64().value_unsafe(), 1 );
      ASSERT_EQUAL( object.find_field("b").get_uint64().value_unsafe(), 2 );
      ASSERT_EQUAL( object.find_field("c/d").get_uint64().value_unsafe(), 3 );

      ASSERT_ERROR( object.find_field("a"), NO_SUCH_FIELD );
      ASSERT_ERROR( object.find_field("d"), NO_SUCH_FIELD );
      return true;
    }));
    TEST_SUCCEED();
  }

  // Skipping stops right after the closing bracket, wherever that bracket falls within the
  // tokens that are left in the document.
  bool skip_container_boundaries() {
    TEST_START();
    ondemand::parser parser;
    for (size_t n = 0; n <= 9; n++) {
      std::string scalars, pairs;
      for (size_t i = 0; i < n; i++) {
        if (i) {
          scalars += ",";
          pairs += ",";
        }
        scalars += "1";
        pairs += "\"k\":1";
      }
      const std::string separator = n ? "," : "";
      const std::string containers[] = {
        "[" + scalars + "]",
        "[" + scalars + separator + "[]]",
        "{" + pairs + "}",
        "[[[" + scalars + "]]]",
        "{" + pairs + separator + "\"o\":{\"p\":[{}]}}"
      };
      for (const std::string &container : containers) {
        ondemand::document doc;
        uint64_t next{};
        const padded_string before_field(std::string("{\"skip\":") + container + ",\"next\":7}");
        ASSERT_SUCCESS( parser.iterate(before_field).get(doc) );
        ASSERT_SUCCESS( doc.find_field("next").get(next) );
        ASSERT_EQUAL( next, 7 );

        // Zero to three closing brackets follow the container.
        for (size_t depth = 0; depth <= 3; depth++) {
          const padded_string at_end(std::string(depth, '[') + container + std::string(depth, ']'));
          // Reading the whole document skips up to its very last token.
          std::string_view raw;
          ASSERT_SUCCESS( parser.iterate(at_end).get(doc) );
          ASSERT_SUCCESS( doc.raw_json().get(raw) );
          ASSERT_EQUAL( raw.size(), at_end.size() );

          if (depth == 0) {
            continue;
          }
          ondemand::array array;
          ASSERT_SUCCESS( parser.iterate(at_end).get(doc) );
          size_t count{};
          ASSERT_SUCCESS( doc.get_array().get(array) );
          ASSERT_SUCCESS( array.count_elements().get(count) );
          ASSERT_EQUAL( count, 1 );
        }
      }

      // The container that is skipped never closes.
      ondemand::document doc;
      ondemand::object object;
      const padded_string unclosed(std::string("{\"skip\":[[") + scalars + "}");
      ASSERT_SUCCESS( parser.iterate(unclosed).get(doc) );
      ASSERT_SUCCESS( doc.get_object().get(object) );
      ASSERT_ERROR( object.find_field("next"), INCOMPLETE_ARRAY_OR_OBJECT );
      // The reported location is the last token of the document.
      const char *location{};
      ASSERT_SUCCESS( doc.current_location().get(location) );
      ASSERT_EQUAL( location - unclosed.data(), std::ptrdiff_t(unclosed.size() - 1) );

      // Skipping does not read past the last token: closing brackets that follow the
      // document in the same buffer do not close its containers. raw_json() gets there,
      // while the accessors of a root array reject the document before.
      for (const std::string &tail : { scalars + "]", scalars + ",]" }) {
        const std::string json = "[[" + tail;
        const std::string buffer = json + std::string(SIMDJSON_PADDING, ']');
        const padded_string_view view(buffer.data(), json.size(), buffer.size());
        std::string_view raw;
        ASSERT_SUCCESS( parser.iterate(view).get(doc) );
        ASSERT_ERROR( doc.raw_json().get(raw), INCOMPLETE_ARRAY_OR_OBJECT );
      }

      // The container that is skipped was read in part, a few levels down.
      const padded_string partial(std::string("{\"skip\":{\"a\":[[2,") + (n ? scalars : "1") + "],3],\"b\":4},\"next\":7}");
      ondemand::object skip;
      ondemand::array outer;
      uint64_t first{}, next{};
      ASSERT_SUCCESS( parser.iterate(partial).get(doc) );
      ASSERT_SUCCESS( doc.get_object().get(object) );
      ASSERT_SUCCESS( object.find_field("skip").get_object().get(skip) );
      ASSERT_SUCCESS( skip.find_field("a").get_array().get(outer) );
      for (auto element : outer) {
        ondemand::array inner;
        ASSERT_SUCCESS( element.get_array().get(inner) );
        for (auto value : inner) {
          ASSERT_SUCCESS( value.get(first) );
          break;
        }
        break;
      }
      ASSERT_EQUAL( first, 2 );
      ASSERT_SUCCESS( object.find_field("next").get(next) );
      ASSERT_EQUAL( next, 7 );
    }
    TEST_SUCCEED();
  }

#if SIMDJSON_SUPPORTS_CONCEPTS
  bool object_find_field_key_selector() {
    TEST_START();
    auto json = R"({ "name": "John", "age": 30, "city": "New York" })"_padded;
    using sel_t = ondemand::key_selector<"name", "age", "city">;

    // The selector maps keys to compile-time indices.
    ASSERT_EQUAL(sel_t::size(), 3);
    ASSERT_EQUAL(sel_t::key_at(0), "name");
    ASSERT_EQUAL(sel_t::key_at(1), "age");
    ASSERT_EQUAL(sel_t::key_at(2), "city");

    SUBTEST("ondemand::object with key_selector for_each", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::object object;
      ASSERT_SUCCESS( doc_result.get(object) );

      std::array<bool, 3> seen{};
      std::string_view name_val{};
      uint64_t age_val{};
      std::string_view city_val{};
      // for_each only yields indices in [0, size()), so index is always < 3 here.
      ASSERT_SUCCESS( object.for_each<sel_t>([&](std::size_t index, ondemand::value v) {
        seen[index] = true;
        switch (index) {
          case 0: { std::string_view s; if (!v.get(s)) { name_val = s; } break; }
          case 1: { uint64_t n;         if (!v.get(n)) { age_val  = n; } break; }
          case 2: { std::string_view s; if (!v.get(s)) { city_val = s; } break; }
        }
      }) );

      ASSERT_TRUE(seen[0] && seen[1] && seen[2]);
      ASSERT_EQUAL(name_val, "John");
      ASSERT_EQUAL(age_val, 30);
      ASSERT_EQUAL(city_val, "New York");

      return true;
    }));

    // for_each forwards on a simdjson_result<object>, so an error-code-style
    // chain can call it without first extracting the object.
    SUBTEST("simdjson_result<ondemand::object> with key_selector for_each", test_ondemand_doc(json, [&](auto doc_result) {
      std::string_view name_val{};
      std::size_t matched = 0;
      auto walk = doc_result.get_object().template for_each<sel_t>([&](std::size_t index, ondemand::value v) {
        ++matched;
        if (index == 0) { std::string_view s; if (!v.get(s)) { name_val = s; } }
      });
      ASSERT_SUCCESS( walk.error );
      ASSERT_EQUAL(matched, 3);
      ASSERT_EQUAL(name_val, "John");
      return true;
    }));
    TEST_SUCCEED();
  }

  // Regression test for the for_each callback error contract: when the callback
  // returns an error_code, for_each stops at the first non-SUCCESS result and
  // returns it (so a value-parse error is no longer silently dropped).
  bool object_for_each_callback_error() {
    TEST_START();
    using sel_t = ondemand::key_selector<"id", "name">;
    auto json = R"({ "id": 7, "name": "Daniel" })"_padded;

    // Happy path: an error_code-returning callback extracts the values and
    // for_each returns SUCCESS.
    // A non-throwing callback keeps for_each noexcept (the conditional-noexcept
    // counterpart to for_each_throwing_callback_propagates below).
    static_assert(noexcept(std::declval<ondemand::object&>().for_each<sel_t>(
        [](std::size_t, ondemand::value) noexcept {})),
        "for_each must be noexcept when the callback is noexcept");

    SUBTEST("error_code callback success", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::object object;
      ASSERT_SUCCESS( doc_result.get(object) );
      uint64_t id{};
      std::string_view name{};
      ASSERT_SUCCESS( object.for_each<sel_t>([&](std::size_t index, ondemand::value v) -> simdjson::error_code {
        switch (index) {
          case 0: { return v.get(id); }
          case 1: { return v.get(name); }
          default: { return SUCCESS; }
        }
      }) );
      ASSERT_EQUAL(id, 7);
      ASSERT_EQUAL(name, "Daniel");
      return true;
    }));

    // Error path: a value-parse error inside the callback (here, reading the
    // integer "id" as a string) is propagated by for_each.
    SUBTEST("error_code callback propagates error", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::object object;
      ASSERT_SUCCESS( doc_result.get(object) );
      ASSERT_ERROR( object.for_each<sel_t>([&](std::size_t index, ondemand::value v) -> simdjson::error_code {
        std::string_view s;
        if (index == 0) { return v.get(s); } // wrong type on purpose
        return SUCCESS;
      }), INCORRECT_TYPE );
      return true;
    }));
    TEST_SUCCEED();
  }

  // A missing comma that for_each() reaches on the way to the next field abandons the
  // document, after a selected field as after any other.
  bool object_for_each_missing_comma() {
    TEST_START();
    auto json = R"({"x":1 "id":2})"_padded;
    ondemand::parser parser;
    ondemand::document doc;
    ondemand::object object;
    int64_t x{}, id{};

    ASSERT_SUCCESS( parser.iterate(json).get(doc) );
    ASSERT_SUCCESS( doc.get_object().get(object) );
    auto unselected = object.for_each<"id">(id);
    ASSERT_ERROR( unselected.error, TAPE_ERROR );
    ASSERT_EQUAL( unselected.matched_count, 0u );
    ASSERT_FALSE( doc.is_alive() );

    ASSERT_SUCCESS( parser.iterate(json).get(doc) );
    ASSERT_SUCCESS( doc.get_object().get(object) );
    auto selected = object.for_each<"x", "id">(x, id);
    ASSERT_ERROR( selected.error, TAPE_ERROR );
    ASSERT_EQUAL( selected.matched_count, 1u );
    ASSERT_FALSE( doc.is_alive() );
    TEST_SUCCEED();
  }

  // Every other fatal error that for_each() meets abandons the document too.
  bool object_for_each_fatal_error() {
    TEST_START();
    ondemand::parser parser;
    ondemand::document doc;
    ondemand::object object;
    struct test_case {
      padded_string json;
      simdjson::error_code error;
      size_t matched_count;
    };
    const test_case cases[] = {
      {R"({"id" 2})"_padded, TAPE_ERROR, 0},                         // no colon
      {R"({"id":0,1:2})"_padded, TAPE_ERROR, 1},                     // key is not a string
      {R"({"id":0,"x":[[1})"_padded, INCOMPLETE_ARRAY_OR_OBJECT, 1}, // skipped value
      {R"({"id":[[1})"_padded, INCOMPLETE_ARRAY_OR_OBJECT, 1}        // selected value that was not read
    };
    for (const auto &[json, error, matched_count] : cases) {
      ASSERT_SUCCESS( parser.iterate(json).get(doc) );
      ASSERT_SUCCESS( doc.get_object().get(object) );
      auto result = object.for_each<"id", "y">([](ondemand::value) {}, [](ondemand::value) {});
      ASSERT_ERROR( result.error, error );
      ASSERT_EQUAL( result.matched_count, matched_count );
      ASSERT_FALSE( doc.is_alive() );
    }
    TEST_SUCCEED();
  }

  // Targets of the same type share their code: each must still get the value of its own key.
  bool object_for_each_targets_of_one_type() {
    TEST_START();
    const auto json = R"({"s2":"b","skipped":[1],"u2":2,"b2":false,"o2":{"x":20},"i1":-1,"d1":1.5,"u1":1,"s1":"a\n","d2":-2,"b1":true,"i2":-2,"o1":{"x":10}})"_padded;
    ondemand::parser parser;
    ondemand::document doc;
    ondemand::object object;
    ASSERT_SUCCESS( parser.iterate(json).get(doc) );
    ASSERT_SUCCESS( doc.get_object().get(object) );

    std::uint64_t u1{}, u2{};
    std::int64_t i1{}, i2{};
    double d1{}, d2{};
    bool b1{}, b2{true};
    std::string_view s1, s2;
    ondemand::raw_json_string r1, r2;
    const auto result = object.for_each<"u1", "u2", "i1", "i2", "d1", "d2", "b1", "b2", "s1", "s2">(
        u1, u2, i1, i2, d1, d2, b1, b2, s1, s2);
    ASSERT_SUCCESS( result.error );
    ASSERT_EQUAL( result.matched_count, 10 );
    ASSERT_EQUAL( u1, 1 );
    ASSERT_EQUAL( u2, 2 );
    ASSERT_EQUAL( i1, -1 );
    ASSERT_EQUAL( i2, -2 );
    ASSERT_EQUAL( d1, 1.5 );
    ASSERT_EQUAL( d2, -2 );
    ASSERT_TRUE( b1 );
    ASSERT_FALSE( b2 );
    ASSERT_EQUAL( s1, "a\n" );
    ASSERT_EQUAL( s2, "b" );

    // Smaller numbers and strings with their own memory, at the limits of their types.
    const auto limits = R"({"u8":255,"i8":-128,"i16":32767,"u32":4294967295,"i32":-2147483648,"f":0.1,"text":"a\u00e9\n","long":"0123456789012345678901234567890123456789"})"_padded;
    ASSERT_SUCCESS( parser.iterate(limits).get(doc) );
    ASSERT_SUCCESS( doc.get_object().get(object) );
    std::uint8_t u8{};
    std::int8_t i8{};
    std::int16_t i16{};
    std::uint32_t u32{};
    std::int32_t i32{};
    float f{};
    std::string text{"previous"}, longer{};
    ASSERT_SUCCESS( (object.for_each<"u8", "i8", "i16", "u32", "i32", "f", "text", "long">(u8, i8, i16, u32, i32, f, text, longer)) );
    ASSERT_TRUE( u8 == 255 && i8 == -128 && i16 == 32767 );
    ASSERT_TRUE( u32 == 4294967295 && i32 == -2147483647 - 1 );
    ASSERT_EQUAL( f, 0.1f );
    ASSERT_EQUAL( text, "a\xc3\xa9\n" );
    ASSERT_EQUAL( longer, "0123456789012345678901234567890123456789" );

    // Values that are not scalars or not read in place.
    ASSERT_SUCCESS( parser.iterate(json).get(doc) );
    ASSERT_SUCCESS( doc.get_object().get(object) );
    ASSERT_SUCCESS( (object.for_each<"s1", "s2">(r1, r2)) );
    ASSERT_TRUE( r1 == "a\\n" );
    ASSERT_TRUE( r2 == "b" );
    TEST_SUCCEED();
  }

  // A value that does not fit its target gives the error of the getter and leaves the document where the getter does.
  template <typename T>
  bool for_each_reports(const char *value) {
    const auto json = padded_string(std::string(R"({"a":{},"first":)") + value + R"(,"second":1,"other":2})");
    ondemand::parser parser;
    ondemand::document doc;
    ondemand::object object;

    T expected{};
    ASSERT_SUCCESS( parser.iterate(json).get(doc) );
    ASSERT_SUCCESS( doc.get_object().get(object) );
    const simdjson::error_code error = object["first"].get(expected);
    ASSERT_TRUE( error != SUCCESS );
    const char *expected_location{};
    ASSERT_SUCCESS( doc.current_location().get(expected_location) );

    T first{}, second{};
    std::uint64_t other{};
    ASSERT_SUCCESS( parser.iterate(json).get(doc) );
    ASSERT_SUCCESS( doc.get_object().get(object) );
    const auto result = object.for_each<"first", "second", "other">(first, second, other);
    ASSERT_ERROR( result.error, error );
    ASSERT_EQUAL( result.matched_count, 0 );
    ASSERT_TRUE( doc.is_alive() );
    const char *location{};
    ASSERT_SUCCESS( doc.current_location().get(location) );
    ASSERT_TRUE( location == expected_location );
    return true;
  }

  bool object_for_each_wrong_types() {
    TEST_START();
    for (const char *value : {"\"1\"", "-1", "1.5", "[1]", "{}", "null", "18446744073709551616"}) {
      ASSERT_TRUE( for_each_reports<std::uint64_t>(value) );
    }
    for (const char *value : {"\"1\"", "1.5", "[1]", "{}", "null", "9223372036854775808"}) {
      ASSERT_TRUE( for_each_reports<std::int64_t>(value) );
    }
    for (const char *value : {"\"1\"", "[1]", "{}", "null", "1e400"}) {
      ASSERT_TRUE( for_each_reports<double>(value) );
      ASSERT_TRUE( for_each_reports<float>(value) );
    }
    for (const char *value : {"\"1\"", "-1", "1.5", "[1]", "null", "4294967296", "18446744073709551616"}) {
      ASSERT_TRUE( for_each_reports<std::uint32_t>(value) );
      ASSERT_TRUE( for_each_reports<std::uint8_t>(value) );
    }
    for (const char *value : {"\"1\"", "1.5", "[1]", "null", "2147483648", "-2147483649", "9223372036854775808"}) {
      ASSERT_TRUE( for_each_reports<std::int32_t>(value) );
      ASSERT_TRUE( for_each_reports<std::int8_t>(value) );
    }
    for (const char *value : {"\"true\"", "[true]", "{\"a\":1}", "null", "1", "nalse", "tru"}) {
      ASSERT_TRUE( for_each_reports<bool>(value) );
    }
    for (const char *value : {"1", "[\"a\"]", "{\"a\":1}", "null", "\"\\x\""}) {
      ASSERT_TRUE( for_each_reports<std::string_view>(value) );
      ASSERT_TRUE( for_each_reports<std::string>(value) );
    }
    TEST_SUCCEED();
  }

  // for_each() does not look past the last key that it needs.
  bool object_for_each_stops_early() {
    TEST_START();
    auto json = R"({"x":1,"y" 2})"_padded;
    ondemand::parser parser;
    ondemand::document doc;
    ondemand::object object;
    int64_t x{};
    ASSERT_SUCCESS( parser.iterate(json).get(doc) );
    ASSERT_SUCCESS( doc.get_object().get(object) );
    auto result = object.for_each<"x">(x);
    ASSERT_SUCCESS( result.error );
    ASSERT_EQUAL( result.matched_count, 1u );
    ASSERT_TRUE( doc.is_alive() );
    TEST_SUCCEED();
  }

  // The callback may take the index by reference and change it.
  bool object_for_each_changed_index() {
    TEST_START();
    auto json = R"({"x":1,"y":2})"_padded;
    ondemand::parser parser;
    ondemand::document doc;
    ondemand::object object;
    ASSERT_SUCCESS( parser.iterate(json).get(doc) );
    ASSERT_SUCCESS( doc.get_object().get(object) );
    auto result = object.for_each<ondemand::key_selector<"x", "y">>([](auto &&index, ondemand::value) {
      index = 1000;
    });
    ASSERT_SUCCESS( result.error );
    ASSERT_EQUAL( result.matched_count, 2u );
    TEST_SUCCEED();
  }

  // The outer walk ends when a nested for_each() fails. It reports the error only if the callback does.
  bool object_for_each_nested_error() {
    TEST_START();
    auto json = R"({"a":{"b":1 "c":2},"d":3})"_padded;
    ondemand::parser parser;
    ondemand::document doc;
    ondemand::object object;
    int64_t b{}, d{};
    ASSERT_SUCCESS( parser.iterate(json).get(doc) );
    ASSERT_SUCCESS( doc.get_object().get(object) );
    auto result = object.for_each<"a", "d">([&](ondemand::value v) {
      ondemand::object nested;
      if (v.get_object().get(nested) == SUCCESS) {
        (void)nested.for_each<"c">(b);
      }
    }, d);
    ASSERT_SUCCESS( result.error );
    ASSERT_EQUAL( result.matched_count, 1u );
    ASSERT_EQUAL( d, 0 );
    ASSERT_FALSE( doc.is_alive() );

    ASSERT_SUCCESS( parser.iterate(json).get(doc) );
    ASSERT_SUCCESS( doc.get_object().get(object) );
    result = object.for_each<"a", "d">([&](ondemand::value v) -> simdjson::error_code {
      ondemand::object nested;
      SIMDJSON_TRY( v.get_object().get(nested) );
      return nested.for_each<"c">(b).error;
    }, d);
    ASSERT_ERROR( result.error, TAPE_ERROR );
    ASSERT_EQUAL( result.matched_count, 0u );
    ASSERT_FALSE( doc.is_alive() );
    TEST_SUCCEED();
  }

#ifdef SIMDJSON_EXPERIMENTAL_ALLOW_INCOMPLETE_JSON
  // The bytes behind an incomplete document are not part of it, even if they would complete it.
  bool object_for_each_incomplete_json() {
    TEST_START();
    const std::string_view whole = R"({"x":1,"id":2,"y":3})";
    const auto json = padded_string(whole);
    // The input ends after a key, a colon, a value or a comma.
    for (const std::string_view input : {R"({"x")", R"({"x":)", R"({"x":1)", R"({"x":1,)", R"({"x":1,"id")", R"({"x":1,"id":)", R"({"x":1,"id":2)"}) {
      const padded_string_view cut(json.data(), input.size(), json.size() + SIMDJSON_PADDING);
      ondemand::parser parser;
      ondemand::document doc;
      ondemand::object object;
      int64_t id{}, y{};
      ASSERT_SUCCESS( parser.iterate_allow_incomplete_json(cut).get(doc) );
      ASSERT_SUCCESS( doc.get_object().get(object) );
      ASSERT_ERROR( (object.for_each<"id", "y">(id, y)), INCOMPLETE_ARRAY_OR_OBJECT );
      ASSERT_EQUAL( y, 0 );
    }
    TEST_SUCCEED();
  }
#endif // SIMDJSON_EXPERIMENTAL_ALLOW_INCOMPLETE_JSON

  // Exercises the variadic for_each forms using ONLY non-throwing operations
  // (direct variable binding via value::get, and error_code-returning lambdas),
  // so this test compiles and runs in builds with SIMDJSON_EXCEPTIONS=OFF. It
  // confirms the API is fully usable without exceptions: errors surface through
  // the returned for_each_result, and the walk stops at the first failing field.
  bool object_for_each_variadic_no_exceptions() {
    TEST_START();
    auto json = R"({ "name": "Daniel", "age": 42, "city": "Montreal", "extra": 1 })"_padded;
    using sel3 = ondemand::key_selector<"name", "city", "age">;

    SUBTEST("direct variable binding via named selector", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::object obj;
      ASSERT_SUCCESS( doc_result.get(obj) );
      std::string_view name, city;
      uint64_t age = 0;
      auto error = obj.for_each<sel3>(name, city, age);
      ASSERT_SUCCESS( error );
      ASSERT_EQUAL( error.matched_count, 3u );
      ASSERT_EQUAL( name, "Daniel" );
      ASSERT_EQUAL( city, "Montreal" );
      ASSERT_EQUAL( age, 42u );
      return true;
    }));

    SUBTEST("direct variable binding via direct keys", test_ondemand_doc(json, [&](auto doc_result) {
      std::string_view name, city;
      uint64_t age = 0;
      ASSERT_SUCCESS( doc_result.get_object().template for_each<"name", "city", "age">(name, city, age) );
      ASSERT_EQUAL( name, "Daniel" );
      ASSERT_EQUAL( city, "Montreal" );
      ASSERT_EQUAL( age, 42u );
      return true;
    }));

    SUBTEST("error_code per-value lambdas", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::object obj;
      ASSERT_SUCCESS( doc_result.get(obj) );
      std::string_view name, city; uint64_t age = 0;
      ASSERT_SUCCESS( obj.for_each<sel3>(
        [&](ondemand::value v) -> simdjson::error_code { return v.get(name); },
        [&](ondemand::value v) -> simdjson::error_code { return v.get(city); },
        [&](ondemand::value v) -> simdjson::error_code { return v.get(age); }
      ) );
      ASSERT_EQUAL( name, "Daniel" );
      ASSERT_EQUAL( city, "Montreal" );
      ASSERT_EQUAL( age, 42u );
      return true;
    }));

    SUBTEST("mixed direct target and error_code lambda", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::object obj;
      ASSERT_SUCCESS( doc_result.get(obj) );
      std::string_view name; uint64_t age = 0;
      ASSERT_SUCCESS( obj.for_each<ondemand::key_selector<"name", "age">>(
        name, // direct target
        [&](ondemand::value v) -> simdjson::error_code { return v.get(age); }
      ) );
      ASSERT_EQUAL( name, "Daniel" );
      ASSERT_EQUAL( age, 42u );
      return true;
    }));

    SUBTEST("direct binding stops on type mismatch", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::object obj;
      ASSERT_SUCCESS( doc_result.get(obj) );
      // "age" is a number; binding it to a string_view fails with INCORRECT_TYPE.
      std::string_view name, city, age_as_string;
      auto error = obj.for_each<sel3>(name, city, age_as_string);
      ASSERT_ERROR( error, INCORRECT_TYPE );
      return true;
    }));

    SUBTEST("error_code lambda stops the walk", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::object obj;
      ASSERT_SUCCESS( doc_result.get(obj) );
      // sel3 keys are name(0), city(1), age(2); JSON order is name, age, city.
      // So the walk fires cb0 (name), then cb2 (age), then cb1 (city). Make the
      // age callback (fired 2nd) stop the walk, and assert the city callback
      // (which would fire 3rd) never runs.
      bool ran_name = false, ran_age = false, ran_city = false;
      auto error = obj.for_each<sel3>(
        [&](ondemand::value) -> simdjson::error_code { ran_name = true; return SUCCESS; },
        [&](ondemand::value) -> simdjson::error_code { ran_city = true; return SUCCESS; },
        [&](ondemand::value) -> simdjson::error_code { ran_age = true; return INCORRECT_TYPE; }
      );
      ASSERT_ERROR( error, INCORRECT_TYPE );
      ASSERT_TRUE( ran_name );
      ASSERT_TRUE( ran_age );
      ASSERT_FALSE( ran_city );
      ASSERT_EQUAL( error.matched_count, 1u ); // the failing key is not counted
      return true;
    }));

    auto nested_json = R"({ "id": 7, "author": { "name": "Lemire", "handle": "x" } })"_padded;
    SUBTEST("nested for_each result propagates", test_ondemand_doc(nested_json, [&](auto doc_result) {
      ondemand::object obj;
      ASSERT_SUCCESS( doc_result.get(obj) );
      uint64_t id = 0; std::string_view author_name, author_handle;
      ASSERT_SUCCESS( obj.for_each<ondemand::key_selector<"id", "author">>(
        id,
        [&](ondemand::value v) -> simdjson::error_code {
          ondemand::object author;
          SIMDJSON_TRY( v.get_object().get(author) );
          // Return the nested for_each_result; it converts to error_code.
          return author.for_each<"name", "handle">(author_name, author_handle);
        }
      ) );
      ASSERT_EQUAL( id, 7u );
      ASSERT_EQUAL( author_name, "Lemire" );
      ASSERT_EQUAL( author_handle, "x" );
      return true;
    }));

    TEST_SUCCEED();
  }

  // The following key_selector_doc_* functions are exercised, verbatim, as the
  // examples in doc/basics.md "Key selectors". They use the error-code style (no
  // throwing conversions) so they compile and run with SIMDJSON_EXCEPTIONS=OFF.

  // Mirrors doc/basics.md "Key selectors": binding fields straight to variables,
  // calling for_each on the simdjson_result<object> directly (error forwarding),
  // and reading matched_count.
  bool key_selector_doc_bind_variables() {
    TEST_START();
    auto json = R"({ "name": "Daniel", "age": 42, "city": "Montreal" })"_padded;
    ondemand::parser parser;
    auto doc = parser.iterate(json);
    std::string_view name, city;
    uint64_t age = 0;
    // for_each is called on the simdjson_result<object> returned by get_object():
    // had get_object() failed, that error would surface through result.error
    // without ever touching the object.
    auto result = doc.get_object().for_each<"name", "city", "age">(name, city, age);
    ASSERT_SUCCESS(result.error);
    ASSERT_EQUAL(result.matched_count, 3u);
    ASSERT_EQUAL(name, "Daniel");
    ASSERT_EQUAL(city, "Montreal");
    ASSERT_EQUAL(age, 42u);
    TEST_SUCCEED();
  }

  // Mirrors doc/basics.md "Key selectors": matched_count when only some selected
  // keys are present in the document.
  bool key_selector_doc_matched_count() {
    TEST_START();
    // Of the three selected keys, only "name" appears in the document.
    auto json = R"({ "name": "Daniel", "age": 42 })"_padded;
    ondemand::parser parser;
    auto doc = parser.iterate(json);
    std::string_view name, city, country;
    auto result = doc.get_object().for_each<"name", "city", "country">(name, city, country);
    ASSERT_SUCCESS(result.error);
    ASSERT_EQUAL(result.matched_count, 1u); // only "name" matched
    ASSERT_EQUAL(name, "Daniel");
    TEST_SUCCEED();
  }

  // Mirrors doc/basics.md "Key selectors": a value-parsing error (type mismatch)
  // surfaces through the for_each result and stops the walk.
  bool key_selector_doc_error_propagation() {
    TEST_START();
    // "age" is a number; binding it to a std::string_view fails with
    // INCORRECT_TYPE, and that error is reported through result.error.
    auto json = R"({ "name": "Daniel", "age": 42 })"_padded;
    ondemand::parser parser;
    auto doc = parser.iterate(json);
    std::string_view name;
    std::string_view age_as_string; // wrong target type for the number "age"
    auto result = doc.get_object().for_each<"name", "age">(name, age_as_string);
    ASSERT_ERROR(result.error, INCORRECT_TYPE);
    TEST_SUCCEED();
  }
#endif

#if SIMDJSON_EXCEPTIONS && SIMDJSON_SUPPORTS_CONCEPTS
  // Mirrors doc/basics.md "Key selectors", Example 1 (top-level fields).
  bool key_selector_example_toplevel() {
    TEST_START();
    auto json = R"({ "name": "Daniel", "age": 42, "city": "Montreal" })"_padded;
    ondemand::parser parser;
    ondemand::document doc = parser.iterate(json);
    ondemand::object obj = doc.get_object();

    std::string_view name, city;
    ASSERT_SUCCESS( obj.for_each<"name", "city">(
      [&](ondemand::value v){ name = std::string_view(v); },
      [&](ondemand::value v){ city = std::string_view(v); }
    ) );
    ASSERT_EQUAL(name, "Daniel");
    ASSERT_EQUAL(city, "Montreal");
    TEST_SUCCEED();
  }

  // Mirrors doc/basics.md "Key selectors", Example 2 (nested object).
  bool key_selector_example_nested() {
    TEST_START();
    auto json = R"({ "user": { "id": 1186275104, "screen_name": "ayuu0123", "verified": false } })"_padded;
    ondemand::parser parser;
    ondemand::document doc = parser.iterate(json);
    ondemand::object user = doc.find_field("user").get_object();

    uint64_t id = 0;
    std::string_view handle;
    ASSERT_SUCCESS( user.for_each<"id", "screen_name">(
      [&](ondemand::value v){ id     = uint64_t(v); },
      [&](ondemand::value v){ handle = std::string_view(v); }
    ) );
    ASSERT_EQUAL(id, 1186275104);
    ASSERT_EQUAL(handle, "ayuu0123");
    TEST_SUCCEED();
  }

  // Mirrors doc/basics.md "Key selectors", Example 3 (a selected value that is
  // itself an object, processed with a nested for_each).
  bool key_selector_example_inner_object() {
    TEST_START();
    auto json = R"({
      "id": 42,
      "author": { "name": "Daniel", "handle": "lemire" },
      "title": "On Demand"
    })"_padded;
    ondemand::parser parser;
    ondemand::document doc = parser.iterate(json);
    ondemand::object obj = doc.get_object();

    uint64_t id = 0;
    std::string_view title, author_name, author_handle;
    ASSERT_SUCCESS( obj.for_each<"id", "author", "title">(
      [&](ondemand::value v){ id = uint64_t(v); },
      [&](ondemand::value v) -> simdjson::error_code {  // "author" is itself an object
        ondemand::object author;
        SIMDJSON_TRY( v.get_object().get(author) );
        // Bind the inner fields directly; return the nested for_each result so
        // any inner error propagates out through the outer for_each.
        return author.for_each<"name", "handle">(author_name, author_handle);
      },
      [&](ondemand::value v){ title = std::string_view(v); }
    ) );
    ASSERT_EQUAL(id, 42);
    ASSERT_EQUAL(title, "On Demand");
    ASSERT_EQUAL(author_name, "Daniel");
    ASSERT_EQUAL(author_handle, "lemire");
    TEST_SUCCEED();
  }

  // Mirrors doc/basics.md "Key selectors": mixing a direct variable target and a
  // lambda in the same call (one handler per key).
  bool key_selector_doc_mixed() {
    TEST_START();
    auto json = R"({ "name": "Daniel", "age": 42, "city": "Montreal" })"_padded;
    ondemand::parser parser;
    ondemand::document doc = parser.iterate(json);
    ondemand::object obj = doc.get_object();

    std::string_view name;
    uint64_t age_doubled = 0;
    // "name" binds straight to a variable; "age" runs a lambda for custom logic.
    ASSERT_SUCCESS( obj.for_each<"name", "age">(
      name,
      [&](ondemand::value v){ age_doubled = 2 * uint64_t(v); }
    ) );
    ASSERT_EQUAL(name, "Daniel");
    ASSERT_EQUAL(age_doubled, 84u);
    TEST_SUCCEED();
  }

  // Mirrors doc/basics.md "Key selectors": the index-based single-callback form.
  bool key_selector_doc_index_callback() {
    TEST_START();
    auto json = R"({ "name": "Daniel", "age": 42, "city": "Montreal" })"_padded;
    ondemand::parser parser;
    ondemand::document doc = parser.iterate(json);
    ondemand::object obj = doc.get_object();

    using sel = ondemand::key_selector<"name", "city", "age">;
    std::string_view name, city;
    uint64_t age = 0;
    // One callback receives (index, value); the index is the key's position in
    // the selector ("name"=0, "city"=1, "age"=2).
    ASSERT_SUCCESS( obj.for_each<sel>([&](std::size_t i, ondemand::value v) {
      switch (i) {
        case 0: name = std::string_view(v); break;
        case 1: city = std::string_view(v); break;
        case 2: age  = uint64_t(v); break;
      }
    }) );
    ASSERT_EQUAL(name, "Daniel");
    ASSERT_EQUAL(city, "Montreal");
    ASSERT_EQUAL(age, 42u);
    TEST_SUCCEED();
  }

  // Regression test for the conditionally-noexcept for_each: the documented
  // callback style uses throwing conversions (std::string_view(v), uint64_t(v)),
  // and the callback runs inside for_each's frame. On a type mismatch the
  // exception must propagate out to the caller (catchable) instead of crossing a
  // noexcept boundary and calling std::terminate.
  bool for_each_throwing_callback_propagates() {
    TEST_START();
    // "name" is a number, but the callback converts it to std::string_view,
    // which throws INCORRECT_TYPE.
    auto json = R"({ "name": 123, "city": "Montreal" })"_padded;
    ondemand::parser parser;
    ondemand::document doc = parser.iterate(json);
    ondemand::object obj = doc.get_object();
    using fields = ondemand::key_selector<"name", "city">;
    // for_each must NOT be noexcept here: the callback can throw.
    static_assert(!noexcept(obj.for_each<fields>(
        [&](std::size_t, ondemand::value v) { (void)std::string_view(v); })),
        "for_each must be potentially-throwing when the callback can throw");
    std::string_view name, city;
    bool threw = false;
    try {
      // The callback throws before for_each can return, so discard the result.
      (void) obj.for_each<fields>([&](std::size_t i, ondemand::value v) {
        switch (i) {
          case 0: name = std::string_view(v); break; // throws INCORRECT_TYPE
          case 1: city = std::string_view(v); break;
        }
      });
    } catch (simdjson_error &) {
      threw = true;
    }
    ASSERT_TRUE(threw);
    TEST_SUCCEED();
  }

  // Tests for the new variadic per-key callback forms (both <Selector>(cb0,cb1,...)
  // and the direct-key <"k0","k1",...>(cb0,cb1,...) shorthand). Exercises
  // success, error_code return, void callbacks, simdjson_result forwarding,
  // N=1 edge, error propagation, and mixed void/error-cb.
  bool object_for_each_variadic_callbacks() {
    TEST_START();
    auto json = R"({ "name": "Daniel", "age": 42, "city": "Montreal", "extra": 1 })"_padded;
    using sel3 = ondemand::key_selector<"name", "city", "age">; // 3 keys, order in JSON different

    SUBTEST("variadic via named selector (3 cbs, void)", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::object obj;
      ASSERT_SUCCESS(doc_result.get(obj));
      std::string_view name, city;
      uint64_t age = 0;
      auto res = obj.for_each<sel3>(
        [&](ondemand::value v){ name = std::string_view(v); },
        [&](ondemand::value v){ city = std::string_view(v); },
        [&](ondemand::value v){ age  = uint64_t(v); }
      );
      ASSERT_SUCCESS(res.error);
      ASSERT_EQUAL(res.matched_count, 3u);
      ASSERT_EQUAL(name, "Daniel");
      ASSERT_EQUAL(city, "Montreal");
      ASSERT_EQUAL(age, 42u);
      return true;
    }));

    SUBTEST("variadic via named selector (error_code cbs)", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::object obj;
      ASSERT_SUCCESS(doc_result.get(obj));
      std::string_view name; uint64_t age = 0;
      ASSERT_SUCCESS( obj.for_each<sel3>(
        [&](ondemand::value v) -> simdjson::error_code { return v.get(name); },
        [&](ondemand::value v) -> simdjson::error_code { std::string_view ignore; return v.get(ignore); }, // city ignored
        [&](ondemand::value v) -> simdjson::error_code { return v.get(age); }
      ) );
      ASSERT_EQUAL(name, "Daniel");
      ASSERT_EQUAL(age, 42u);
      return true;
    }));

    SUBTEST("variadic error propagation (type mismatch in 2nd cb)", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::object obj;
      ASSERT_SUCCESS(doc_result.get(obj));
      ASSERT_ERROR( obj.for_each<sel3>(
        [&](ondemand::value v){ (void)std::string_view(v); },
        [&](ondemand::value v){ (void)std::string_view(v); },
        [&](ondemand::value v) -> simdjson::error_code { std::string_view s; return v.get(s); } // age (number) as string -> error
      ), INCORRECT_TYPE );
      return true;
    }));

    SUBTEST("direct keys shorthand", test_ondemand_doc(json, [&](auto doc_result) {
      std::string_view name, city; uint64_t age = 0;
      auto res = doc_result.get_object().template for_each<"name", "city", "age">(
        [&](ondemand::value v){ name = std::string_view(v); },
        [&](ondemand::value v){ city = std::string_view(v); },
        [&](ondemand::value v){ age  = uint64_t(v); }
      );
      ASSERT_SUCCESS(res);
      ASSERT_EQUAL(name, "Daniel");
      ASSERT_EQUAL(city, "Montreal");
      ASSERT_EQUAL(age, 42u);
      return true;
    }));

    SUBTEST("N=1 direct key (absent key -> matched_count 0)", test_ondemand_doc(json, [&](auto doc_result) {
      auto r1 = doc_result.get_object().template for_each<"only">(
        [&](ondemand::value /*v*/){ /* not present, cb not called */ }
      );
      ASSERT_SUCCESS(r1.error);
      ASSERT_EQUAL(r1.matched_count, 0u);
      return true;
    }));

    SUBTEST("N=1 via named selector (present)", test_ondemand_doc(json, [&](auto doc_result) {
      using only_sel = ondemand::key_selector<"name">;
      std::string_view nm;
      auto r2 = doc_result.get_object().template for_each<only_sel>(
        [&](ondemand::value v) -> simdjson::error_code { return v.get(nm); }
      );
      ASSERT_SUCCESS(r2);
      ASSERT_EQUAL(nm, "Daniel");
      return true;
    }));

    SUBTEST("simdjson_result<object> forwarding for variadic", test_ondemand_doc(json, [&](auto doc_result) {
      std::string_view name; uint64_t a = 0;
      auto walk = doc_result.get_object().template for_each<"name", "age">(
        [&](ondemand::value v){ name = std::string_view(v); },
        [&](ondemand::value v){ a = uint64_t(v); }
      );
      ASSERT_SUCCESS(walk.error);
      ASSERT_EQUAL(walk.matched_count, 2u);
      ASSERT_EQUAL(name, "Daniel");
      ASSERT_EQUAL(a, 42u);
      return true;
    }));

    SUBTEST("direct variable binding (no lambdas)", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::object obj;
      ASSERT_SUCCESS(doc_result.get(obj));
      std::string_view name, city;
      uint64_t age = 0;
      // Each key binds straight to a variable; the matched value is assigned via
      // value::get -- no per-field lambda needed.
      auto res = obj.for_each<sel3>(name, city, age);
      ASSERT_SUCCESS(res.error);
      ASSERT_EQUAL(res.matched_count, 3u);
      ASSERT_EQUAL(name, "Daniel");
      ASSERT_EQUAL(city, "Montreal");
      ASSERT_EQUAL(age, 42u);
      return true;
    }));

    SUBTEST("direct variable binding via direct keys", test_ondemand_doc(json, [&](auto doc_result) {
      std::string_view name, city;
      uint64_t age = 0;
      auto res = doc_result.get_object().template for_each<"name", "city", "age">(name, city, age);
      ASSERT_SUCCESS(res.error);
      ASSERT_EQUAL(res.matched_count, 3u);
      ASSERT_EQUAL(name, "Daniel");
      ASSERT_EQUAL(city, "Montreal");
      ASSERT_EQUAL(age, 42u);
      return true;
    }));

    SUBTEST("mixed targets and lambda", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::object obj;
      ASSERT_SUCCESS(doc_result.get(obj));
      std::string_view name;
      uint64_t age_times_two = 0;
      // name binds directly; age uses a lambda for custom logic.
      auto res = obj.for_each<ondemand::key_selector<"name", "age">>(
        name,
        [&](ondemand::value v){ age_times_two = 2 * uint64_t(v); }
      );
      ASSERT_SUCCESS(res.error);
      ASSERT_EQUAL(res.matched_count, 2u);
      ASSERT_EQUAL(name, "Daniel");
      ASSERT_EQUAL(age_times_two, 84u);
      return true;
    }));

    SUBTEST("direct binding type-mismatch propagates error", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::object obj;
      ASSERT_SUCCESS(doc_result.get(obj));
      std::string_view name;
      std::string_view age_as_string; // "age" is a number -> INCORRECT_TYPE on get
      ASSERT_ERROR( obj.for_each<sel3>(name, name, age_as_string), INCORRECT_TYPE );
      return true;
    }));

    TEST_SUCCEED();
  }
#endif

#if SIMDJSON_SUPPORTS_CONCEPTS
  // The key_selector's matcher (match_raw) must return the
  // right selector index for every key, including tricky cases: keys that are
  // prefixes of one another, keys that extend a real key, a long key, and misses.
  // This guards the prefix/length disambiguation against the hash.
  bool key_selector_matchers_agree() {
    TEST_START();
    // Probe builds "<key>\"" in a padded buffer and checks match_raw returns the
    // expected selector index (or N for a miss).
    auto probe = [](auto sel_tag, std::string_view key, std::size_t expected) -> bool {
      using sel = decltype(sel_tag);
      char buf[64] = {};
      for (size_t i = 0; i < key.size(); ++i) { buf[i] = key[i]; }
      buf[key.size()] = '"';
      ondemand::raw_json_string r(reinterpret_cast<const uint8_t*>(buf));
      ASSERT_EQUAL(sel::match_raw(r), expected);
      return true;
    };
    // Selector with prefix keys and a 30-character key.
    using small_sel = ondemand::key_selector<"a", "ab", "abc", "id", "name",
                                              "abcdefghijklmnopqrstuvwxyz1234">;
    std::size_t i = 0;
    for (auto k : {"a", "ab", "abc", "id", "name", "abcdefghijklmnopqrstuvwxyz1234"}) {
      if (!probe(small_sel{}, k, i++)) { return false; }
    }
    for (auto k : {"x", "abcd", "nam", "names", "i", "ids", "zzzzz", ""}) {
      if (!probe(small_sel{}, k, small_sel::size())) { return false; }
    }
    // Larger selector exercising the same matcher.
    using big_sel = ondemand::key_selector<"k00","k01","k02","k03","k04","k05",
                                            "k06","k07","k08","k09","k10","k11">;
    if (!probe(big_sel{}, "k00", 0)) { return false; }
    if (!probe(big_sel{}, "k05", 5)) { return false; }
    if (!probe(big_sel{}, "k11", 11)) { return false; }
    for (auto k : {"k12","nope",""}) {
      if (!probe(big_sel{}, k, big_sel::size())) { return false; }
    }
    // Single-byte discriminator: position 0 tells "id" from "screen_name".
    using id_sel = ondemand::key_selector<"id", "screen_name">;
    if (!probe(id_sel{}, "id", 0)) { return false; }
    if (!probe(id_sel{}, "screen_name", 1)) { return false; }
    // Misses that share the discriminating byte must still be rejected: "info"
    // and "i" share 'i' with "id"; "set" shares 's' with "screen_name";
    // "identifier" has "id" as a prefix and must fail on the closing quote.
    for (auto k : {"info", "i", "identifier", "set", "screen", "screen_names", "", "x"}) {
      if (!probe(id_sel{}, k, id_sel::size())) { return false; }
    }
    // Prefix keys split by the quote terminator at position 2 ("jo" vs "joe").
    using jo_sel = ondemand::key_selector<"jo", "joe">;
    if (!probe(jo_sel{}, "jo", 0)) { return false; }
    if (!probe(jo_sel{}, "joe", 1)) { return false; }
    for (auto k : {"j", "joey", "jp", "", "joel"}) {
      if (!probe(jo_sel{}, k, jo_sel::size())) { return false; }
    }
    // The keys of the partial_tweets benchmark.
    using tweet_sel = ondemand::key_selector<"created_at", "id", "text",
        "in_reply_to_status_id", "user", "retweet_count", "favorite_count">;
    const char* tweet_keys[] = {"created_at", "id", "text",
        "in_reply_to_status_id", "user", "retweet_count", "favorite_count"};
    for (std::size_t t = 0; t < tweet_sel::size(); ++t) {
      if (!probe(tweet_sel{}, tweet_keys[t], t)) { return false; }
    }
    // Misses, including ones that share a prefix with a real key.
    for (auto k : {"ide", "i", "id_str", "use", "users", "favorite_countX",
                   "in_reply_to_status_id_str", "created", "", "zzz"}) {
      if (!probe(tweet_sel{}, k, tweet_sel::size())) { return false; }
    }
    TEST_SUCCEED();
  }

  // Keys longer than the old 31-character limit (now up to 63) must match across
  // every 16-byte block boundary, via both match_raw overloads.
  bool key_selector_long_keys() {
    TEST_START();
    // Larger buffer than key_selector_matchers_agree's probe: a 63-char key plus
    // the closing quote, with room for the 64-byte SIMD reads.
    auto probe = [](auto sel_tag, std::string_view key, std::size_t expected) -> bool {
      using sel = decltype(sel_tag);
      char buf[128] = {};
      for (size_t i = 0; i < key.size(); ++i) { buf[i] = key[i]; }
      buf[key.size()] = '"';
      ondemand::raw_json_string r(reinterpret_cast<const uint8_t*>(buf));
      // The length-scanning overload and the precomputed-length overload must
      // agree, and both must return the expected index.
      ASSERT_EQUAL(sel::match_raw(r), expected);
      ASSERT_EQUAL(sel::match_raw(buf, key.size()), expected);
      return true;
    };

    // Key lengths straddling the 16/32/48/63 boundaries.
    using win_sel = ondemand::key_selector<
        "aaaaaaaaaaaaaaaa",                                                // 16
        "bbbbbbbbbbbbbbbbb",                                               // 17
        "ccccccccccccccccccccccccccccccc",                                // 31
        "dddddddddddddddddddddddddddddddd",                               // 32
        "eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee",                              // 33
        "ffffffffffffffffffffffffffffffffffffffffffffffff",              // 48
        "ggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg">; // 63
    static_assert(win_sel::is_length_free, "the first bytes tell these keys apart");
    static_assert(win_sel::max_key_len == 63, "expected a 63-char max key");
    const char* win_keys[] = {
        "aaaaaaaaaaaaaaaa", "bbbbbbbbbbbbbbbbb",
        "ccccccccccccccccccccccccccccccc", "dddddddddddddddddddddddddddddddd",
        "eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee",
        "ffffffffffffffffffffffffffffffffffffffffffffffff",
        "ggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg"};
    for (std::size_t i = 0; i < win_sel::size(); ++i) {
      ASSERT_EQUAL(win_sel::key_at(i).size(),
                   (std::array<std::size_t, 7>{16,17,31,32,33,48,63})[i]);
      if (!probe(win_sel{}, win_keys[i], i)) { return false; }
    }
    // Misses: a truncated 63-char key (quote one byte early), an extended one
    // (quote one byte late, so the key is longer than any selector key), a
    // wrong-character key of a matching length, and the empty key.
    for (auto k : {"gggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg",   // 62 g's
                   "gggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg", // 64 g's
                   "cccccccccccccccccccccccccccccch",                                  // 31, last differs
                   ""}) {
      if (!probe(win_sel{}, k, win_sel::size())) { return false; }
    }

    // Same length (63), differing only at offsets 1-2.
    using phf_sel = ondemand::key_selector<
        "k00aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
        "k01aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
        "k02aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
        "k03aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
        "k04aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
        "k05aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
        "k10aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
        "k11aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa">;
    static_assert(phf_sel::is_length_free, "the first bytes tell these keys apart");
    static_assert(phf_sel::max_key_len == 63, "expected a 63-char max key");
    for (std::size_t i = 0; i < phf_sel::size(); ++i) {
      ASSERT_EQUAL(phf_sel::key_at(i).size(), std::size_t(63));
      if (!probe(phf_sel{}, phf_sel::key_at(i), i)) { return false; }
    }
    // Misses: a key that matches the common suffix but
    // has an unknown prefix ("k20..."), and a key sharing a 62-char prefix with
    // index 0 but differing in the final byte.
    if (!probe(phf_sel{}, "k20aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", phf_sel::size())) { return false; }
    if (!probe(phf_sel{}, "k00aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaab", phf_sel::size())) { return false; }
    TEST_SUCCEED();
  }

  // End-to-end for_each over an object whose keys are 63 characters long (the new
  // maximum), so the full walk works past the old 31-character limit.
  bool key_selector_long_keys_for_each() {
    TEST_START();
    using sel_t = ondemand::key_selector<
        "ggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg",   // 63
        "ccccccccccccccccccccccccccccccc">;                                  // 31
    auto json = R"({
      "ggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg": 7,
      "ignored_key": 99,
      "ccccccccccccccccccccccccccccccc": 5
    })"_padded;
    SUBTEST("for_each with 63-char keys", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::object object;
      ASSERT_SUCCESS( doc_result.get(object) );
      uint64_t g_val = 0, c_val = 0;
      std::size_t matched = 0;
      ASSERT_SUCCESS( object.for_each<sel_t>([&](std::size_t index, ondemand::value v) -> simdjson::error_code {
        ++matched;
        switch (index) {
          case 0: return v.get(g_val);
          case 1: return v.get(c_val);
          default: return SUCCESS;
        }
      }) );
      ASSERT_EQUAL(matched, 2);
      ASSERT_EQUAL(g_val, 7);
      ASSERT_EQUAL(c_val, 5);
      return true;
    }));
    TEST_SUCCEED();
  }

  // No bytes at a fixed position tell these keys apart, so for_each() takes the length of a key from the
  // position of its colon. Skips containers and a repeated key on the way.
  bool key_selector_length_for_each() {
    TEST_START();
    using sel_t = ondemand::key_selector<"id", "id_first", "id_other">;
    static_assert(!sel_t::is_length_free, "expected the path that needs the length of the key");
    auto json = R"({"skipped" : {"id": [1, {"id_first": 2}]}, "id"  : 3, "i": 4, "id_firs" : [5],
      "id": {"id_first": 6}, "": 7, "id_other"   :8, "id_first":9})"_padded;
    SUBTEST("for_each with keys that share a prefix", test_ondemand_doc(json, [&](auto doc_result) {
      ondemand::object object;
      ASSERT_SUCCESS( doc_result.get_object().get(object) );
      std::array<uint64_t, sel_t::size()> values{};
      auto result = object.for_each<sel_t>([&](std::size_t index, ondemand::value v) -> simdjson::error_code {
        return v.get(values[index]);
      });
      ASSERT_SUCCESS( result.error );
      ASSERT_EQUAL( result.matched_count, 3 );
      ASSERT_EQUAL( values[0], 3 );
      ASSERT_EQUAL( values[1], 9 );
      ASSERT_EQUAL( values[2], 8 );
      return true;
    }));
    TEST_SUCCEED();
  }

  // More than 64 keys, so that the matched keys take more than one word.
  bool key_selector_many_keys_for_each() {
    TEST_START();
    using sel_t = ondemand::key_selector<
      "aA", "aB", "aC", "aD", "aE", "aF", "aG", "aH", "bA", "bB",
      "bC", "bD", "bE", "bF", "bG", "bH", "cA", "cB", "cC", "cD",
      "cE", "cF", "cG", "cH", "dA", "dB", "dC", "dD", "dE", "dF",
      "dG", "dH", "eA", "eB", "eC", "eD", "eE", "eF", "eG", "eH",
      "fA", "fB", "fC", "fD", "fE", "fF", "fG", "fH", "gA", "gB",
      "gC", "gD", "gE", "gF", "gG", "gH", "hA", "hB", "hC", "hD",
      "hE", "hF", "hG", "hH", "iA">;
    // Every key in reverse order, the last and the first one twice, then another field.
    std::string json = "{";
    for (size_t i = sel_t::size(); i-- > 0;) {
      std::string field;
      field.append(1, '"').append(sel_t::key_at(i)).append("\":").append(std::to_string(i)).append(1, ',');
      json += field;
      if (i == sel_t::size() - 1) {
        json += field;
      }
    }
    json += "\"aA\":0,\"zz\":1}";
    const padded_string padded(json);
    ondemand::parser parser;
    ondemand::document doc;
    ondemand::object object;
    std::array<size_t, sel_t::size()> calls{};
    ASSERT_SUCCESS( parser.iterate(padded).get(doc) );
    ASSERT_SUCCESS( doc.get_object().get(object) );
    auto all = object.for_each<sel_t>([&](std::size_t index, ondemand::value) {
      calls[index]++;
    });
    ASSERT_SUCCESS( all.error );
    ASSERT_EQUAL( all.matched_count, sel_t::size() );
    for (size_t count : calls) {
      ASSERT_EQUAL( count, 1 );
    }

    // The keys in the order of the selector, so that the first word fills up first. Nothing after
    // the last one is read.
    std::string forward = "{";
    for (size_t i = 0; i < sel_t::size(); i++) {
      forward.append(1, '"').append(sel_t::key_at(i)).append("\":0,");
    }
    forward += "\"zz\" 1}";
    const padded_string forward_padded(forward);
    ASSERT_SUCCESS( parser.iterate(forward_padded).get(doc) );
    ASSERT_SUCCESS( doc.get_object().get(object) );
    auto in_order = object.for_each<sel_t>([](std::size_t, ondemand::value) {});
    ASSERT_SUCCESS( in_order.error );
    ASSERT_EQUAL( in_order.matched_count, sel_t::size() );

    // The key whose callback fails does not count, and the document stays usable.
    ASSERT_SUCCESS( parser.iterate(padded).get(doc) );
    ASSERT_SUCCESS( doc.get_object().get(object) );
    auto failed = object.for_each<sel_t>([&](std::size_t index, ondemand::value) -> simdjson::error_code {
      return index == 0 ? INCORRECT_TYPE : SUCCESS;
    });
    ASSERT_ERROR( failed.error, INCORRECT_TYPE );
    ASSERT_EQUAL( failed.matched_count, sel_t::size() - 1 );
    ASSERT_TRUE( doc.is_alive() );
    TEST_SUCCEED();
  }

  // Selectors that do not need the length of a key, end-to-end (via
  // object::for_each on real documents). "jo"/"joe" tests that the closing quote
  // tells a short key from a longer one that starts with it. Verifies dispatch to
  // the right index, matched_count, absent/short-circuit behavior, and that
  // prefix misses do not spuriously match.
  bool key_selector_prefix_quote_for_each() {
    TEST_START();
    using jo_sel = ondemand::key_selector<"jo", "joe">;
    static_assert(jo_sel::is_length_free, "the closing quote tells these keys apart");

    auto json_both = R"({ "jo": 10, "extra": 99, "joe": 20 })"_padded;
    SUBTEST("for_each jo/joe both present (prefix+quote boundary)", test_ondemand_doc(json_both, [&](auto doc_result) {
      ondemand::object obj;
      ASSERT_SUCCESS( doc_result.get(obj) );
      int jo_v = 0, joe_v = 0;
      std::size_t matched = 0;
      ASSERT_SUCCESS( obj.for_each<jo_sel>([&](std::size_t i, ondemand::value v) -> simdjson::error_code {
        ++matched;
        if (i == 0) return v.get(jo_v);
        if (i == 1) return v.get(joe_v);
        return SUCCESS;
      }) );
      ASSERT_EQUAL(matched, 2u);
      ASSERT_EQUAL(jo_v, 10);
      ASSERT_EQUAL(joe_v, 20);
      return true;
    }));

    auto json_joe_only = R"({ "joe": 42, "joker": 7 })"_padded;
    SUBTEST("for_each jo/joe (only longer; short prefix must not match)", test_ondemand_doc(json_joe_only, [&](auto doc_result) {
      ondemand::object obj;
      ASSERT_SUCCESS( doc_result.get(obj) );
      int jo_v = -1, joe_v = 0;
      auto res = obj.for_each<jo_sel>([&](std::size_t i, ondemand::value v) -> simdjson::error_code {
        if (i == 0) return v.get(jo_v);
        if (i == 1) return v.get(joe_v);
        return SUCCESS;
      });
      ASSERT_SUCCESS(res);
      ASSERT_EQUAL(res.matched_count, 1u);
      ASSERT_EQUAL(joe_v, 42);
      ASSERT_EQUAL(jo_v, -1); // short handler must not have run
      return true;
    }));

    using id_sel = ondemand::key_selector<"id", "screen_name">;
    static_assert(id_sel::is_length_free, "the first bytes tell these keys apart");
    auto json_id = R"({ "id": 123, "screen_name": "lemire", "followers": 5 })"_padded;
    SUBTEST("for_each id/screen_name (early stop, extra keys ignored)", test_ondemand_doc(json_id, [&](auto doc_result) {
      ondemand::object obj;
      ASSERT_SUCCESS( doc_result.get(obj) );
      uint64_t idv = 0;
      std::string_view sn{};
      auto res = obj.for_each<id_sel>(idv, sn);
      ASSERT_SUCCESS(res);
      ASSERT_EQUAL(res.matched_count, 2u);
      ASSERT_EQUAL(idv, 123u);
      ASSERT_EQUAL(sn, "lemire");
      return true;
    }));

    TEST_SUCCEED();
  }

  // Key I of a set in which every key differs from the others in another place.
  template <std::size_t Length, std::size_t I>
  static constexpr auto marked_key() {
    char text[Length + 1]{};
    for (std::size_t i = 0; i < Length; ++i) {
      text[i] = i == I ? 'y' : 'n';
    }
    return constevalutil::fixed_string<Length + 1>(text);
  }

  template <std::size_t Length, std::size_t... Is>
  static auto marked_selector(std::index_sequence<Is...>) -> ondemand::key_selector<marked_key<Length, Is>()...>;

  template <std::size_t... Is>
  static auto two_lengths_selector(std::index_sequence<Is...>)
      -> ondemand::key_selector<marked_key<20, Is>()..., marked_key<21, Is>()...>;

  // A key of four characters, or the same with a suffix.
  template <std::size_t Length, std::size_t I>
  static consteval auto suffixed_key() {
    char text[Length + 1] = {};
    constexpr std::string_view longest = "name_id";
    for (std::size_t i = 0; i < Length; ++i) {
      text[i] = i == 0 ? char('A' + I) : longest[i];
    }
    return constevalutil::fixed_string<Length + 1>(text);
  }

  template <std::size_t... Is>
  static auto suffixed_selector(std::index_sequence<Is...>)
      -> ondemand::key_selector<suffixed_key<4, Is>()..., suffixed_key<7, Is>()...>;

  // Compares match_raw with a search through all keys, for every key and for keys that differ from it a little.
  template <typename Selector>
  static bool selector_matches_search() {
    using length_use = ondemand::key_selector_detail::length_use;
    static_assert(Selector::is_length_free == (Selector::plan.length == length_use::none));
    // The hashes are read for every key, so they must not take more space than the table by length that they replace.
    static_assert(Selector::plan.length != length_use::added || sizeof(Selector::table.hash) <= sizeof(Selector::plan.entry));

    auto probe = [](const std::string &key) -> bool {
      std::size_t expected = Selector::size();
      for (std::size_t i = 0; i < Selector::size(); ++i) {
        if (Selector::key_at(i) == key) {
          expected = i;
        }
      }

      // Nothing before the key, and exactly the padding behind its closing quote.
      std::vector<char> buffer(key.begin(), key.end());
      buffer.push_back('"');
      buffer.resize(buffer.size() + SIMDJSON_PADDING, char(0xFF));
      const ondemand::raw_json_string raw(reinterpret_cast<const uint8_t *>(buffer.data()));
      ASSERT_EQUAL(Selector::match_raw(raw), expected);
      ASSERT_EQUAL(Selector::match_raw(buffer.data(), key.size()), expected);
      return true;
    };

    // No key can match an empty row, because its hash belongs to another slot.
    for (std::size_t row = 0; Selector::size() > 1 && row < Selector::table.hash.size(); ++row) {
      const std::size_t slot = ondemand::key_selector_detail::slot_of(Selector::table.hash[row], Selector::plan);
      const bool is_empty = Selector::table.index[row] == Selector::size();
      ASSERT_EQUAL(slot != row / Selector::plan.rows_per_slot, is_empty);
    }

    for (std::size_t i = 0; i < Selector::size(); ++i) {
      const std::string key(Selector::key_at(i));
      if (!probe(key) || !probe(key + 'n') || !probe(key + key) || !probe(key.substr(1)) ||
          !probe(key.substr(0, key.size() - 1))) {
        return false;
      }
      for (std::size_t c = 0; c < key.size(); ++c) {
        std::string other = key;
        other[c] = char(other[c] ^ 1);
        if (!probe(other)) {
          return false;
        }
      }
    }
    return probe("");
  }

  template <std::size_t... Lengths>
  static bool all_row_widths_match() {
    // Code that is compiled for different instruction sets shares the tables, so the layout must not depend on them.
    static_assert(((sizeof(ondemand::key_selector_detail::key_row<Lengths>) == 2 * std::bit_ceil(Lengths + std::size_t{1})) && ...));
    return (selector_matches_search<decltype(marked_selector<Lengths>(std::make_index_sequence<3>{}))>() && ...);
  }

  // Each form of the lookup: how many sections it needs, and what it needs the key length for.
  bool key_selector_sections() {
    TEST_START();
    using length_use = ondemand::key_selector_detail::length_use;
    using one = ondemand::key_selector<"only">;
    static_assert(one::is_length_free);
    ASSERT_TRUE(selector_matches_search<one>());
    ASSERT_TRUE(selector_matches_search<ondemand::key_selector<"a">>());
    ASSERT_TRUE(selector_matches_search<decltype(marked_selector<15>(std::make_index_sequence<1>{}))>());
    ASSERT_TRUE(selector_matches_search<decltype(marked_selector<16>(std::make_index_sequence<1>{}))>());
    ASSERT_TRUE(selector_matches_search<decltype(marked_selector<63>(std::make_index_sequence<1>{}))>());

    using fixed = ondemand::key_selector<"name", "city">;
    static_assert(fixed::plan.length == length_use::none && fixed::plan.sections == 1);
    ASSERT_TRUE(selector_matches_search<fixed>());

    // A few bits of the keys select the row, here the first bit.
    static_assert(fixed::plan.multiplier == 1 && fixed::plan.shift == 0 && fixed::plan.bits == 1);

    // Nothing is known about the byte behind the shortest key and its closing quote, so the hash drops it.
    using window_short = ondemand::key_selector<"id", "name", "url">;
    static_assert(window_short::plan.multiplier == 256 && window_short::plan.shift >= 8);
    ASSERT_TRUE(selector_matches_search<window_short>());

    // The bits are behind the bytes that all keys share.
    using window_at_offset = ondemand::key_selector<"key_one", "key_two", "key_six", "key_five">;
    static_assert(window_at_offset::plan.multiplier == 1 && window_at_offset::plan.fixed_offset == 4);
    ASSERT_TRUE(selector_matches_search<window_at_offset>());

    // No few bits tell these keys apart, but the hash of their first bytes does.
    using mixed = ondemand::key_selector<
        "created_at", "id", "text", "in_reply_to_status_id", "user", "retweet_count", "favorite_count">;
    static_assert(mixed::plan.length == length_use::none && mixed::plan.shift == 32 - mixed::plan.bits &&
                  !std::has_single_bit(mixed::plan.multiplier));
    ASSERT_TRUE(selector_matches_search<mixed>());

    // The keys start with the same bytes, but have different lengths.
    using added = ondemand::key_selector<"id", "id_first", "id_second">;
    static_assert(added::plan.length == length_use::added && added::plan.sections == 1);
    ASSERT_TRUE(selector_matches_search<added>());

    // Lengths that differ by 8 and 16 need more than 8 or 16 rows.
    using added_far_apart = ondemand::key_selector<"data", "data_set_one", "data_set_one_or_more">;
    static_assert(added_far_apart::plan.length == length_use::added && added_far_apart::plan.bits == 5);
    ASSERT_TRUE(selector_matches_search<added_far_apart>());

    // Only the keys of one length must have different sections, which they have from offset 2.
    using added_at_offset = ondemand::key_selector<"node_a", "node_b", "node_a_long", "node_a_longer">;
    static_assert(added_at_offset::plan.length == length_use::added && added_at_offset::plan.fixed_offset == 2);
    ASSERT_TRUE(selector_matches_search<added_at_offset>());

    // With more keys the added length would need too many rows.
    using few_suffixed = decltype(suffixed_selector(std::make_index_sequence<8>{}));
    static_assert(few_suffixed::plan.length == length_use::added);
    ASSERT_TRUE(selector_matches_search<few_suffixed>());
    using many_suffixed = decltype(suffixed_selector(std::make_index_sequence<18>{}));
    static_assert(many_suffixed::plan.length == length_use::table);
    ASSERT_TRUE(selector_matches_search<many_suffixed>());

    using by_length = ondemand::key_selector<"id", "id_first", "id_other">;
    static_assert(by_length::plan.length == length_use::table && by_length::plan.sections == 1);
    ASSERT_TRUE(selector_matches_search<by_length>());

    using two = ondemand::key_selector<
        "min_temperature_day", "min_temperature_eve", "max_temperature_day", "max_temperature_eve">;
    static_assert(two::plan.sections == 2 && two::plan.rows_per_slot == 1);
    ASSERT_TRUE(selector_matches_search<two>());

    using four = decltype(marked_selector<16>(std::make_index_sequence<16>{}));
    static_assert(four::plan.sections == 4 && four::plan.rows_per_slot == 1);
    ASSERT_TRUE(selector_matches_search<four>());

    // No four sections cover keys this long, so some keys share a slot.
    using shared = decltype(marked_selector<24>(std::make_index_sequence<24>{}));
    static_assert(shared::plan.rows_per_slot > 1);
    ASSERT_TRUE(selector_matches_search<shared>());

    // Keys of both lengths share slots, and the slots are nearly full.
    using shared_two_lengths = decltype(two_lengths_selector(std::make_index_sequence<18>{}));
    static_assert(shared_two_lengths::plan.rows_per_slot > 1);
    ASSERT_TRUE(selector_matches_search<shared_two_lengths>());

    using longest = ondemand::key_selector<
        "ggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggg",
        "gggggggggggggggggggggggggggggggggggggggggggggggggggggggggggggga">;
    ASSERT_TRUE(selector_matches_search<longest>());

    using non_ascii = ondemand::key_selector<"stra\xC3\x9F" "e", "stra\xC3\x9F" "en", "gr\xC3\xB6\xC3\x9F" "e", "\xE5\x90\x8D">;
    ASSERT_TRUE(selector_matches_search<non_ascii>());
    TEST_SUCCEED();
  }

  // The longest key and its closing quote just fill a row, or just need the next width.
  bool key_selector_row_widths() {
    TEST_START();
    ASSERT_TRUE((all_row_widths_match<7, 8, 15, 16, 31, 32, 47, 48, 63>()));
    TEST_SUCCEED();
  }

  bool key_selector_odd_keys() {
    TEST_START();
    using two = ondemand::key_selector<
        "min_temperature_day", "min_temperature_eve", "max_temperature_day", "max_temperature_eve">;
    static_assert(!two::is_length_free);
    using single = ondemand::key_selector<"a">;
    using pair = ondemand::key_selector<"a", "b">;
    using fields = ondemand::key_selector<"name", "city">;

    auto count = [](auto selector, const padded_string &json, std::size_t expected, uint64_t sum) -> bool {
      return test_ondemand_doc(json, [&](auto doc_result) {
        ondemand::object object;
        ASSERT_SUCCESS( doc_result.get(object) );
        uint64_t total = 0;
        auto result = object.for_each<decltype(selector)>([&](std::size_t, ondemand::value v) -> simdjson::error_code {
          uint64_t number{};
          if (auto error = v.get(number)) {
            return error;
          }
          total += number;
          return SUCCESS;
        });
        ASSERT_SUCCESS( result.error );
        ASSERT_EQUAL( result.matched_count, expected );
        ASSERT_EQUAL( total, sum );
        return true;
      });
    };

    SUBTEST("spaces before the colon", count(two{}, R"({"min_temperature_eve"   : 5, "max_temperature_day"
      : 6})"_padded, 2, 11));
    // The length modulo 64 is that of a selected key.
    SUBTEST("long key that starts with a selected key", count(two{}, padded_string(
      "{\"min_temperature_day" + std::string(64, 'x') + "\": 5}"), 0, 0));
    SUBTEST("shortest document, one key", count(single{}, R"({"a":1})"_padded, 1, 1));
    SUBTEST("shortest document, two keys", count(pair{}, R"({"a":1})"_padded, 1, 1));
    SUBTEST("empty and escaped keys", count(fields{}, R"({"":1,"n\u0061me":2,"\"name":3,"name\"":4,"city":5})"_padded, 1, 5));
    TEST_SUCCEED();
  }

  // key_selector::describe() returns a complete, compile-time-derived description
  // of the matching algorithm, and is a constant expression.
  bool key_selector_describe() {
    TEST_START();
    using fields = ondemand::key_selector<"name", "city">;
#if defined(__cpp_lib_constexpr_string) && __cpp_lib_constexpr_string >= 201907L
    // describe() is usable in a constant expression.
    static_assert(!fields::describe().empty(),
                  "describe() must be usable at compile time");
#endif
    // The exact text shown in doc/basics.md.
    ASSERT_EQUAL(fields::describe(),
        "key_selector: 2 keys, max key length 4\n"
        "keys:\n"
        "  [0] \"name\" (length 4)\n"
        "  [1] \"city\" (length 4)\n"
        "step 1: read 4 bytes at offset 0 as a little-endian number\n"
        "step 2: hash = number * 0x00000001 (32 bits); 1 bit(s) from bit 0 select a row\n"
        "step 3: the row must hold the same hash:\n"
        "  row 0: key 0, hash 0x656d616e\n"
        "  row 1: key 1, hash 0x79746963\n"
        "step 4: compare the key and its closing quote with the key of that row\n");

    // The second example of doc/basics.md: an offset for each key length, and two sections.
    using sensors = ondemand::key_selector<
        "min_temperature_day", "min_temperature_eve", "max_temperature_day", "max_temperature_eve">;
    ASSERT_EQUAL(sensors::describe(),
        "key_selector: 4 keys, max key length 19\n"
        "keys:\n"
        "  [0] \"min_temperature_day\" (length 19)\n"
        "  [1] \"min_temperature_eve\" (length 19)\n"
        "  [2] \"max_temperature_day\" (length 19)\n"
        "  [3] \"max_temperature_eve\" (length 19)\n"
        "step 1: read 4 bytes at each of 2 offset(s) as little-endian numbers and combine them, number = number * 8 + next:\n"
        "  key length 19: offsets 0 13, entry 0x00000340\n"
        "step 2: hash = number * 0x90d7a28b + entry (32 bits); 2 bit(s) from bit 30 select a row\n"
        "step 3: the row must hold the same hash:\n"
        "  row 0: key 1, hash 0x0d65fd9e\n"
        "  row 1: key 2, hash 0x65333d9e\n"
        "  row 2: key 0, hash 0x8265fd9e\n"
        "  row 3: key 3, hash 0xf0333d9e\n"
        "step 4: compare the key and its closing quote with the key of that row\n");

    // The numbers of other selectors follow from the search, so only the form is checked.
    using added = ondemand::key_selector<"id", "id_first", "id_second">;
    const std::string added_text = added::describe();
    ASSERT_TRUE(added_text.find("step 1: read 4 bytes at offset 0 as a little-endian number\n") != std::string::npos);
    ASSERT_TRUE(added_text.find(" + (key length << " + std::to_string(32 - added::plan.bits) + ") (32 bits); " + std::to_string(added::plan.bits) + " bit(s) from bit ") != std::string::npos);
    using single = ondemand::key_selector<"only">;
    ASSERT_EQUAL(single::describe(),
        "key_selector: 1 keys, max key length 4\n"
        "keys:\n"
        "  [0] \"only\" (length 4)\n"
        "compare the key and its closing quote with the only key\n");
    using long_single = ondemand::key_selector<"only_one_long_key">;
    ASSERT_EQUAL(long_single::describe(),
        "key_selector: 1 keys, max key length 17\n"
        "keys:\n"
        "  [0] \"only_one_long_key\" (length 17)\n"
        "step 1: read 4 bytes at offset 0 as a little-endian number\n"
        "step 2: hash = number * 0x00000001 (32 bits)\n"
        "step 3: the only row must hold the same hash:\n"
        "  row 0: key 0, hash 0x796c6e6f\n"
        "step 4: compare the key and its closing quote with the key of that row\n");
    using shared = decltype(marked_selector<24>(std::make_index_sequence<24>{}));
    const std::string text = shared::describe();
    ASSERT_TRUE(text.find("read 4 bytes at each of 4 offset(s)") != std::string::npos);
    ASSERT_TRUE(text.find(" select the first of " + std::to_string(shared::plan.rows_per_slot) + " rows\n") != std::string::npos);
    ASSERT_TRUE(text.find("step 3: one of the rows must hold the same hash:\n") != std::string::npos);
    TEST_SUCCEED();
  }
#endif

  bool object_default_if_missing() {
    TEST_START();
    ondemand::parser parser;
    auto json = R"({ "x": 1.5, "name": "point", "y": "not a number" })"_padded;
    ondemand::document doc;
    ASSERT_SUCCESS( parser.iterate(json).get(doc) );
    ondemand::object object;
    ASSERT_SUCCESS( doc.get_object().get(object) );

    // A present key returns its value, not the default.
    double x;
    ASSERT_SUCCESS( object["x"].get_double().default_if_missing(0.0).get(x) );
    ASSERT_EQUAL( x, 1.5 );
    // A missing key returns the default.
    double z;
    ASSERT_SUCCESS( object["z"].get_double().default_if_missing(-1.0).get(z) );
    ASSERT_EQUAL( z, -1.0 );
    // Other errors are not replaced by the default.
    double y;
    ASSERT_ERROR( object["y"].get_double().default_if_missing(0.0).get(y), INCORRECT_TYPE );
    // Strings work as well.
    std::string_view name;
    ASSERT_SUCCESS( object["name"].get_string().default_if_missing("none").get(name) );
    ASSERT_EQUAL( name, "point" );
    std::string_view color;
    ASSERT_SUCCESS( object["color"].get_string().default_if_missing("none").get(color) );
    ASSERT_EQUAL( color, "none" );
    // Lookups still work after a missing key.
    ASSERT_SUCCESS( object["x"].get_double().default_if_missing(0.0).get(x) );
    ASSERT_EQUAL( x, 1.5 );
    TEST_SUCCEED();
  }

  bool default_if_missing_keeps_document_errors() {
    TEST_START();
    ondemand::parser parser;
    auto json = R"({ "x": tru })"_padded;
    ondemand::document doc;
    ASSERT_SUCCESS( parser.iterate(json).get(doc) );
    // A malformed value is reported, not replaced by the default.
    bool x;
    ASSERT_ERROR( doc["x"].get_bool().default_if_missing(false).get(x), INCORRECT_TYPE );
    // Looking up a key on an array is not a missing key either.
    auto array_json = R"([1, 2])"_padded;
    ASSERT_SUCCESS( parser.iterate(array_json).get(doc) );
    int64_t v;
    ASSERT_ERROR( doc["x"].get_int64().default_if_missing(0).get(v), INCORRECT_TYPE );
    TEST_SUCCEED();
  }

#if SIMDJSON_EXCEPTIONS
  bool object_default_if_missing_exceptions() {
    TEST_START();
    ondemand::parser parser;
    auto json = R"({ "x": 1, "y": 2 })"_padded;
    ondemand::document doc = parser.iterate(json);
    ondemand::object object = doc.get_object();
    int64_t x = object["x"].get_int64().default_if_missing(0);
    int64_t z = object["z"].get_int64().default_if_missing(3);
    int64_t y = object["y"].get_int64().default_if_missing(0);
    ASSERT_EQUAL( x, 1 );
    ASSERT_EQUAL( y, 2 );
    ASSERT_EQUAL( z, 3 );
    TEST_SUCCEED();
  }
#endif

  bool run() {
    return
           object_default_if_missing() &&
           default_if_missing_keeps_document_errors() &&
#if SIMDJSON_EXCEPTIONS
           object_default_if_missing_exceptions() &&
#endif
           object_find_field_unordered() &&
           document_object_find_field_unordered() &&
           value_object_find_field_unordered() &&
           object_find_field() &&
           skip_container_boundaries() &&
           document_object_find_field() &&
           value_object_find_field() &&
#if SIMDJSON_SUPPORTS_CONCEPTS
           object_find_field_key_selector() &&
           object_for_each_callback_error() &&
           object_for_each_missing_comma() &&
           object_for_each_fatal_error() &&
           object_for_each_stops_early() &&
           object_for_each_changed_index() &&
           object_for_each_nested_error() &&
           object_for_each_targets_of_one_type() &&
           object_for_each_wrong_types() &&
#ifdef SIMDJSON_EXPERIMENTAL_ALLOW_INCOMPLETE_JSON
           object_for_each_incomplete_json() &&
#endif // SIMDJSON_EXPERIMENTAL_ALLOW_INCOMPLETE_JSON
           object_for_each_variadic_no_exceptions() &&
           key_selector_doc_bind_variables() &&
           key_selector_doc_matched_count() &&
           key_selector_doc_error_propagation() &&
           key_selector_matchers_agree() &&
           key_selector_long_keys() &&
           key_selector_long_keys_for_each() &&
           key_selector_length_for_each() &&
           key_selector_many_keys_for_each() &&
           key_selector_prefix_quote_for_each() &&
           key_selector_sections() &&
           key_selector_row_widths() &&
           key_selector_odd_keys() &&
           key_selector_describe() &&
#endif
#if SIMDJSON_EXCEPTIONS && SIMDJSON_SUPPORTS_CONCEPTS
           object_for_each_variadic_callbacks() &&
           key_selector_example_toplevel() &&
           key_selector_example_nested() &&
           key_selector_example_inner_object() &&
           key_selector_doc_mixed() &&
           key_selector_doc_index_callback() &&
           for_each_throwing_callback_propagates() &&
#endif
           true;
  }

} // namespace object_tests

int main(int argc, char *argv[]) {
  return test_main(argc, argv, object_tests::run);
}
