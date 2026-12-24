#include "simdjson.h"
#include "test_ondemand.h"

#include <cstddef>
#include <string>
#include <utility>

using namespace simdjson;

// These key sets have to compile with the default limits of the compilers for constant evaluation.
namespace key_selector_large_tests {
#if SIMDJSON_SUPPORTS_CONCEPTS
  // Four-letter keys over a small alphabet, one per index.
  template <std::size_t I>
  constexpr auto letters_key() {
    const char name[5] = {char('a' + I % 5), char('a' + I / 5 % 5), char('a' + I / 25 % 5), char('a' + I / 125), '\0'};
    return constevalutil::fixed_string<5>(name);
  }

  // Names as in a real schema: many lengths, and common starts and ends.
  template <std::size_t I>
  constexpr auto schema_key() {
    constexpr std::string_view first[] = {"user", "repository", "organization", "pull_request", "id"};
    constexpr std::string_view second[] = {"_url", "_count", "_created_at", "_name", "_id", "_full_name"};
    constexpr std::string_view a = first[I % 5];
    constexpr std::string_view b = second[I / 5 % 6];
    char name[a.size() + b.size() + 3]{};
    std::size_t length = 0;
    for (const char c : a) {
      name[length++] = c;
    }
    for (const char c : b) {
      name[length++] = c;
    }
    name[length++] = '_';
    name[length++] = char('a' + I / 30);
    return constevalutil::fixed_string<a.size() + b.size() + 3>(name);
  }

  // Names that are built from the same words, so that they need several sections.
  template <std::size_t I>
  constexpr auto measurement_key() {
    constexpr std::string_view words[4][4] = {{"home", "away", "left", "main"},
                                              {"_min", "_max", "_avg", "_sum"},
                                              {"_temperature", "_humidity", "_pressure", "_velocity"},
                                              {"_day", "_eve", "_night", "_week"}};
    constexpr std::size_t length = words[0][I / 64].size() + words[1][I / 16 % 4].size() +
                                   words[2][I / 4 % 4].size() + words[3][I % 4].size();
    char name[length + 1]{};
    std::size_t i = 0;
    for (const std::string_view word : {words[0][I / 64], words[1][I / 16 % 4], words[2][I / 4 % 4], words[3][I % 4]}) {
      for (const char c : word) {
        name[i++] = c;
      }
    }
    return constevalutil::fixed_string<length + 1>(name);
  }

  template <std::size_t... Is>
  auto letters_selector(std::index_sequence<Is...>) -> ondemand::key_selector<letters_key<Is>()...>;

  template <std::size_t... Is>
  auto schema_selector(std::index_sequence<Is...>) -> ondemand::key_selector<schema_key<Is>()...>;

  template <std::size_t... Is>
  auto measurement_selector(std::index_sequence<Is...>) -> ondemand::key_selector<measurement_key<Is>()...>;

  template <typename Selector>
  bool matches(const std::string &key, const std::size_t expected) {
    const padded_string json(key + '"');
    const ondemand::raw_json_string raw(reinterpret_cast<const uint8_t *>(json.data()));
    ASSERT_EQUAL(Selector::match_raw(raw), expected);
    ASSERT_EQUAL(Selector::match_raw(json.data(), key.size()), expected);
    return true;
  }

  template <typename Selector>
  bool finds_all_keys() {
    for (std::size_t i = 0; i < Selector::size(); ++i) {
      const std::string key(Selector::key_at(i));
      if (!matches<Selector>(key, i) || !matches<Selector>(key + "a", Selector::size()) ||
          !matches<Selector>(key.substr(0, key.size() - 1), Selector::size()) ||
          !matches<Selector>(key.substr(0, key.size() - 1) + "z", Selector::size())) {
        return false;
      }
    }
    return matches<Selector>("", Selector::size());
  }

  bool keys_of_one_length() {
    TEST_START();
    ASSERT_TRUE(finds_all_keys<decltype(letters_selector(std::make_index_sequence<64>{}))>());
    ASSERT_TRUE(finds_all_keys<decltype(letters_selector(std::make_index_sequence<127>{}))>());
    ASSERT_TRUE(finds_all_keys<decltype(letters_selector(std::make_index_sequence<255>{}))>());
    TEST_SUCCEED();
  }

  bool keys_of_many_lengths() {
    TEST_START();
    ASSERT_TRUE(finds_all_keys<decltype(schema_selector(std::make_index_sequence<64>{}))>());
    ASSERT_TRUE(finds_all_keys<decltype(schema_selector(std::make_index_sequence<127>{}))>());
    ASSERT_TRUE(finds_all_keys<decltype(schema_selector(std::make_index_sequence<255>{}))>());
    TEST_SUCCEED();
  }

  bool keys_of_the_same_words() {
    TEST_START();
    using words = decltype(measurement_selector(std::make_index_sequence<127>{}));
    static_assert(words::plan.sections > 2);
    ASSERT_TRUE(finds_all_keys<words>());
    ASSERT_TRUE(finds_all_keys<decltype(measurement_selector(std::make_index_sequence<255>{}))>());
    TEST_SUCCEED();
  }
#endif // SIMDJSON_SUPPORTS_CONCEPTS

  bool run() {
    return
#if SIMDJSON_SUPPORTS_CONCEPTS
           keys_of_one_length() &&
           keys_of_many_lengths() &&
           keys_of_the_same_words() &&
#endif // SIMDJSON_SUPPORTS_CONCEPTS
           true;
  }
} // namespace key_selector_large_tests

int main(int argc, char *argv[]) {
  return test_main(argc, argv, key_selector_large_tests::run);
}
