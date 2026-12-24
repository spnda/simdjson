// Reading chosen fields of JSON objects into structs: from the open array of objects to the last value written. This is
// the part of a parse that ondemand::object::for_each and its key_selector change. Stage 1 runs before every walk, which
// brings the document into the cache as in a program, but its time is not counted.
//
// twitter       : 7 fields of a tweet and 2 of its user, most fields are skipped
// update_center : 4 fields of a Jenkins plugin, most fields are skipped, among them small arrays
// citm          : 5 fields of a performance and 2 of each of its prices, large arrays are skipped
// accessors     : 7 fields of a generated glTF accessor, nothing is skipped and some fields are optional
//
// <workload>          : the fields of every object are in the order of the file
// <workload>_shuffled : the fields of every object are in a random order of their own
//
// for_each   : one object.for_each<"a", "b">(a, b)
// find_field : one object.find_field("a") per field. Only where it finds all fields: it needs them in order.
// unordered  : one object["a"] per field
//
// Every walk reads another document than the one before it, made of randomly drawn objects: branch predictors learn a
// document that is read again and again. All ways to read the fields must give the same structs before anything runs.
//
// Cycles, instructions and branch misses are given per object where the system lets the process count them.

#include <benchmark/benchmark.h>
#include <counters/event_counter.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>
#include "simdjson.h"

#if SIMDJSON_SUPPORTS_CONCEPTS && SIMDJSON_EXCEPTIONS

namespace {

using namespace simdjson;

constexpr std::size_t DOCUMENTS = 16;
constexpr std::size_t DOCUMENT_SIZE = 512 * 1024;

enum class method {
  for_each,   // object.for_each<"a", "b">(a, b)
  find_field, // object.find_field("a")
  unordered   // object["a"]
};

// --- reading the fields ------------------------------------------------------------------------------------------

template <typename Target>
simdjson_inline error_code assign(ondemand::value value, Target &target) {
  if constexpr (std::is_invocable_v<Target &, ondemand::value>) {
    return target(value);
  } else {
    return value.get(target);
  }
}

template <method Method, typename Target>
simdjson_inline error_code read_field(ondemand::object &object, const std::string_view key, Target &target) {
  ondemand::value value;
  error_code error;
  if constexpr (Method == method::find_field) {
    error = object.find_field(key).get(value);
  } else {
    error = object[key].get(value);
  }

  // Fields may be missing, as they may for for_each().
  if (error) {
    return error == NO_SUCH_FIELD ? SUCCESS : error;
  }
  return assign(value, target);
}

template <method Method, constevalutil::fixed_string... Keys, typename... Targets>
simdjson_inline error_code read_fields(ondemand::object object, Targets &&...targets) {
  if constexpr (Method == method::for_each) {
    return object.for_each<Keys...>(targets...);
  } else {
    error_code error = SUCCESS;
    static_cast<void>(((error = read_field<Method>(object, Keys.view(), targets)) || ...));
    return error;
  }
}

// --- workloads ---------------------------------------------------------------------------------------------------

using random_engine = std::mt19937_64;

// The distributions of the standard library differ between implementations, and so would the documents.
std::size_t pick(random_engine &random, const std::size_t count) {
  return static_cast<std::size_t>(random() % count);
}

struct twitter {
  struct record {
    std::string_view created_at{};
    std::uint64_t id{};
    std::string_view text{};
    std::uint64_t in_reply_to_status_id{};
    std::uint64_t user_id{};
    std::string_view screen_name{};
    std::uint64_t retweet_count{};
    std::uint64_t favorite_count{};

    bool operator==(const record &) const = default;
  };

  template <method Method>
  static simdjson_inline error_code read(ondemand::object tweet, record &out) {
    const auto nullable_id = [&](ondemand::value value) -> error_code {
      bool is_null;
      SIMDJSON_TRY(value.is_null().get(is_null));
      return is_null ? SUCCESS : value.get(out.in_reply_to_status_id);
    };
    const auto user = [&](ondemand::value value) -> error_code {
      ondemand::object object;
      SIMDJSON_TRY(value.get(object));
      return read_fields<Method, "id", "screen_name">(object, out.user_id, out.screen_name);
    };
    return read_fields<Method, "created_at", "id", "text", "in_reply_to_status_id", "user", "retweet_count",
        "favorite_count">(tweet, out.created_at, out.id, out.text, nullable_id, user, out.retweet_count,
        out.favorite_count);
  }

  static std::vector<dom::element> objects(dom::parser &parser) {
    std::vector<dom::element> out;
    for (dom::element tweet : parser.load(SIMDJSON_BENCHMARK_DATA_DIR "twitter.json")["statuses"]) {
      out.push_back(tweet);
    }
    return out;
  }
};

struct update_center {
  struct record {
    std::string_view name{};
    std::string_view required_core{};
    std::string_view url{};
    std::string_view version{};

    bool operator==(const record &) const = default;
  };

  template <method Method>
  static simdjson_inline error_code read(ondemand::object plugin, record &out) {
    return read_fields<Method, "name", "requiredCore", "url", "version">(plugin, out.name, out.required_core, out.url,
        out.version);
  }

  static std::vector<dom::element> objects(dom::parser &parser) {
    std::vector<dom::element> out;
    dom::element file;
    // This file is only in the downloaded data and not in jsonexamples/.
    if (parser.load(SIMDJSON_BENCHMARK_DATA_DIR "update-center.json").get(file)) {
      std::fprintf(stderr, "update-center.json is missing: no update_center\n");
      return out;
    }
    for (dom::key_value_pair plugin : dom::object(file["plugins"])) {
      out.push_back(plugin.value);
    }
    return out;
  }
};

struct citm {
  struct record {
    std::uint64_t event_id{};
    std::uint64_t id{};
    std::uint64_t amounts{};
    std::uint64_t seat_categories{};
    std::uint64_t start{};
    std::string_view venue_code{};

    bool operator==(const record &) const = default;
  };

  template <method Method>
  static simdjson_inline error_code read(ondemand::object performance, record &out) {
    const auto prices = [&](ondemand::value value) -> error_code {
      ondemand::array array;
      SIMDJSON_TRY(value.get(array));
      for (auto element : array) {
        ondemand::object price;
        SIMDJSON_TRY(element.get(price));
        std::uint64_t amount = 0;
        std::uint64_t seat_category = 0;
        SIMDJSON_TRY((read_fields<Method, "amount", "seatCategoryId">(price, amount, seat_category)));
        out.amounts += amount;
        out.seat_categories += seat_category;
      }
      return SUCCESS;
    };
    return read_fields<Method, "eventId", "id", "prices", "start", "venueCode">(performance, out.event_id, out.id,
        prices, out.start, out.venue_code);
  }

  static std::vector<dom::element> objects(dom::parser &parser) {
    std::vector<dom::element> out;
    for (dom::element performance : parser.load(SIMDJSON_BENCHMARK_DATA_DIR "citm_catalog.json")["performances"]) {
      out.push_back(performance);
    }
    return out;
  }
};

struct accessors {
  struct record {
    std::uint64_t buffer_view{};
    std::uint64_t byte_offset{};
    std::uint64_t component_type{};
    std::uint64_t count{};
    double max{};
    double min{};
    std::string_view type{};

    bool operator==(const record &) const = default;
  };

  template <method Method>
  static simdjson_inline error_code read(ondemand::object accessor, record &out) {
    const auto sum_into = [](double &sum) {
      return [&sum](ondemand::value value) -> error_code {
        ondemand::array array;
        SIMDJSON_TRY(value.get(array));
        for (auto element : array) {
          double number;
          SIMDJSON_TRY(element.get(number));
          sum += number;
        }
        return SUCCESS;
      };
    };
    return read_fields<Method, "bufferView", "byteOffset", "componentType", "count", "max", "min", "type">(accessor,
        out.buffer_view, out.byte_offset, out.component_type, out.count, sum_into(out.max), sum_into(out.min),
        out.type);
  }

  static std::vector<dom::element> objects(dom::parser &parser) {
    random_engine random(1);
    const auto number = [&](const std::size_t end) { return std::to_string(pick(random, end)); };
    const auto corner = [&] { return "[" + number(9) + ".25,-" + number(9) + ".5," + number(99) + ".125]"; };
    std::string json;
    for (std::size_t i = 0; i < 1000; ++i) {
      json += json.empty() ? "[" : ",";
      json += "{\"bufferView\":" + number(1000);
      if (pick(random, 2) == 0) {
        json += ",\"byteOffset\":" + number(100000);
      }

      // Positions have bounds, indices and normals usually do not.
      const std::size_t kind = pick(random, 3);
      json += kind == 0 ? ",\"componentType\":5123,\"count\":" : ",\"componentType\":5126,\"count\":";
      json += number(100000);
      if (kind == 1) {
        json += ",\"max\":" + corner() + ",\"min\":" + corner();
      }
      json += kind == 0 ? ",\"type\":\"SCALAR\"}" : ",\"type\":\"VEC3\"}";
    }
    json += "]";

    std::vector<dom::element> out;
    for (dom::element accessor : parser.parse(json)) {
      out.push_back(accessor);
    }
    return out;
  }
};

// --- documents ---------------------------------------------------------------------------------------------------

enum class field_order {
  file,    // as in the file
  shuffled // random, for every object at every level
};

void append(std::string &out, const dom::element element, const field_order order, random_engine &random) {
  if (element.is_array()) {
    out += '[';
    bool first = true;
    for (dom::element child : dom::array(element)) {
      if (!first) {
        out += ',';
      }
      first = false;
      append(out, child, order, random);
    }
    out += ']';
  } else if (element.is_object()) {
    std::vector<dom::key_value_pair> fields;
    for (dom::key_value_pair field : dom::object(element)) {
      fields.push_back(field);
    }
    if (order == field_order::shuffled) {
      for (std::size_t i = fields.size(); i > 1; --i) {
        std::swap(fields[i - 1], fields[pick(random, i)]);
      }
    }

    // No key of these files needs escaping.
    out += '{';
    for (std::size_t i = 0; i < fields.size(); ++i) {
      out += i == 0 ? "\"" : ",\"";
      out += fields[i].key;
      out += "\":";
      append(out, fields[i].value, order, random);
    }
    out += '}';
  } else {
    out += to_string(element);
  }
}

std::vector<padded_string> make_documents(const std::vector<dom::element> &objects, const field_order order) {
  random_engine random(7);
  std::vector<padded_string> documents;
  while (documents.size() < DOCUMENTS) {
    std::string json;
    while (json.size() < DOCUMENT_SIZE) {
      json += json.empty() ? '[' : ',';
      append(json, objects[pick(random, objects.size())], order, random);
    }
    json += ']';
    documents.emplace_back(json);
  }
  return documents;
}

// --- runs --------------------------------------------------------------------------------------------------------

template <typename Workload, method Method>
simdjson_never_inline error_code read_all(ondemand::document &document,
    std::vector<typename Workload::record> &records) {
  ondemand::array objects;
  SIMDJSON_TRY(document.get(objects));
  for (auto element : objects) {
    ondemand::object object;
    SIMDJSON_TRY(element.get(object));
    SIMDJSON_TRY(Workload::template read<Method>(object, records.emplace_back()));
  }
  return SUCCESS;
}

template <typename Workload, method Method>
void run(benchmark::State &state, const std::vector<padded_string> &documents) {
  ondemand::parser parser;
  std::vector<typename Workload::record> records;
  counters::event_collector collector;
  std::size_t next = 0;
  std::size_t bytes = 0;
  std::size_t objects = 0;
  double cycles = 0;
  double instructions = 0;
  double branch_misses = 0;
  for (auto _ : state) {
    const padded_string &json = documents[next];
    next = (next + 1) % documents.size();
    records.clear();
    ondemand::document document;
    error_code error = parser.iterate(json).get(document);

    collector.start();
    if (!error) {
      error = read_all<Workload, Method>(document, records);
    }
    benchmark::DoNotOptimize(records.data());
    benchmark::ClobberMemory();
    const counters::event_count event = collector.end();

    if (error) {
      state.SkipWithError(error_message(error));
      return;
    }
    state.SetIterationTime(event.elapsed_sec());
    bytes += json.size();
    objects += records.size();
    cycles += event.cycles();
    instructions += event.instructions();
    branch_misses += event.branch_misses();
  }
  state.SetBytesProcessed(static_cast<std::int64_t>(bytes));
  state.counters["ns/object"] = benchmark::Counter(static_cast<double>(objects),
      benchmark::Counter::kIsRate | benchmark::Counter::kInvert);
  if (collector.has_events()) {
    state.counters["cycles/object"] = cycles / static_cast<double>(objects);
    state.counters["instructions/object"] = instructions / static_cast<double>(objects);
    state.counters["branch_misses/object"] = branch_misses / static_cast<double>(objects);
  }
}

template <typename Workload, method Method>
bool agrees_with_unordered(const std::vector<padded_string> &documents) {
  for (const padded_string &json : documents) {
    // The strings of the records are in the buffer of the parser.
    ondemand::parser parser;
    ondemand::parser expected_parser;
    ondemand::document document;
    ondemand::document expected_document;
    std::vector<typename Workload::record> records;
    std::vector<typename Workload::record> expected;
    if (parser.iterate(json).get(document) || expected_parser.iterate(json).get(expected_document) ||
        read_all<Workload, Method>(document, records) ||
        read_all<Workload, method::unordered>(expected_document, expected) || expected.empty() ||
        records != expected) {
      return false;
    }
  }
  return true;
}

template <typename Workload, method Method>
void add(const std::string &name, const std::vector<padded_string> &documents) {
  benchmark::RegisterBenchmark(name.c_str(), [&documents](benchmark::State &state) {
    run<Workload, Method>(state, documents);
  })->UseManualTime();
}

template <typename Workload>
void add_workload(const std::string &name, const std::vector<padded_string> &documents) {
  if (!agrees_with_unordered<Workload, method::for_each>(documents)) {
    std::fprintf(stderr, "%s: for_each and unordered read different values\n", name.c_str());
    std::exit(EXIT_FAILURE);
  }
  add<Workload, method::for_each>(name + "/for_each", documents);
  if (agrees_with_unordered<Workload, method::find_field>(documents)) {
    add<Workload, method::find_field>(name + "/find_field", documents);
  }
  add<Workload, method::unordered>(name + "/unordered", documents);
}

template <typename Workload>
void add_workload(const std::string &name) {
  dom::parser parser;
  const std::vector<dom::element> objects = Workload::objects(parser);
  if (objects.empty()) {
    return;
  }

  static const std::vector<padded_string> in_order = make_documents(objects, field_order::file);
  static const std::vector<padded_string> shuffled = make_documents(objects, field_order::shuffled);
  add_workload<Workload>(name, in_order);
  add_workload<Workload>(name + "_shuffled", shuffled);
}

} // namespace

int main(int argc, char **argv) {
  add_workload<twitter>("twitter");
  add_workload<update_center>("update_center");
  add_workload<citm>("citm");
  add_workload<accessors>("accessors");
  benchmark::Initialize(&argc, argv);
  benchmark::RunSpecifiedBenchmarks();
  benchmark::Shutdown();
  return EXIT_SUCCESS;
}

#else
int main() {
  std::printf("bench_key_selector needs C++20 concepts and exceptions.\n");
  return EXIT_SUCCESS;
}
#endif
