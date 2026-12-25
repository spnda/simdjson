#ifndef SIMDJSON_GENERIC_ONDEMAND_OBJECT_INL_H

#ifndef SIMDJSON_CONDITIONAL_INCLUDE
#define SIMDJSON_GENERIC_ONDEMAND_OBJECT_INL_H
#include "simdjson/generic/ondemand/base.h"
#include "simdjson/generic/ondemand/field.h"
#include "simdjson/generic/ondemand/object.h"
#include "simdjson/generic/ondemand/object_iterator.h"
#include "simdjson/generic/ondemand/raw_json_string.h"
#include "simdjson/generic/ondemand/json_iterator.h"
#include "simdjson/generic/ondemand/value-inl.h"
#include "simdjson/jsonpathutil.h"
#include <utility>
#if SIMDJSON_SUPPORTS_CONCEPTS
#include <bit> // std::popcount for the number of matched keys in for_each
#include <tuple> // std::forward_as_tuple/get for the variadic for_each adapter
#endif
#if SIMDJSON_STATIC_REFLECTION
#include "simdjson/generic/ondemand/json_string_builder.h"  // for constevalutil::fixed_string
#include <meta>
#endif
#endif // SIMDJSON_CONDITIONAL_INCLUDE

namespace simdjson {
namespace SIMDJSON_IMPLEMENTATION {
namespace ondemand {

simdjson_inline simdjson_result<value> object::find_field_unordered(const std::string_view key) & noexcept {
  bool has_value;
  SIMDJSON_TRY( iter.find_field_unordered_raw(key).get(has_value) );
  if (!has_value) {
    logger::log_line(iter.json_iter(), "ERROR: ", "Cannot find key %.*s", "", -1, 0, logger::log_level::error, static_cast<int>(key.size()), key.data());
    return NO_SUCH_FIELD;
  }
  return value(iter.child());
}
simdjson_inline simdjson_result<value> object::find_field_unordered(const std::string_view key) && noexcept {
  bool has_value;
  SIMDJSON_TRY( iter.find_field_unordered_raw(key).get(has_value) );
  if (!has_value) {
    logger::log_line(iter.json_iter(), "ERROR: ", "Cannot find key %.*s", "", -1, 0, logger::log_level::error, static_cast<int>(key.size()), key.data());
    return NO_SUCH_FIELD;
  }
  return value(iter.child());
}
simdjson_inline simdjson_result<value> object::operator[](const std::string_view key) & noexcept {
#if SIMDJSON_DEVELOPMENT_CHECKS
  if (locked) return OUT_OF_ORDER_ITERATION;
#endif
  return find_field_unordered(key);
}
simdjson_inline simdjson_result<value> object::operator[](const std::string_view key) && noexcept {
#if SIMDJSON_DEVELOPMENT_CHECKS
  if (locked) return OUT_OF_ORDER_ITERATION;
#endif
  return std::forward<object>(*this).find_field_unordered(key);
}
simdjson_inline simdjson_result<value> object::find_field(const std::string_view key) & noexcept {
#if SIMDJSON_DEVELOPMENT_CHECKS
  if (locked) return OUT_OF_ORDER_ITERATION;
#endif
  bool has_value;
  SIMDJSON_TRY( iter.find_field_raw(key).get(has_value) );
  if (!has_value) {
    logger::log_line(iter.json_iter(), "ERROR: ", "Cannot find key %.*s", "", -1, 0, logger::log_level::error, static_cast<int>(key.size()), key.data());
    return NO_SUCH_FIELD;
  }
  return value(iter.child());
}
simdjson_inline simdjson_result<value> object::find_field(const std::string_view key) && noexcept {
#if SIMDJSON_DEVELOPMENT_CHECKS
  if (locked) return OUT_OF_ORDER_ITERATION;
#endif
  bool has_value;
  SIMDJSON_TRY( iter.find_field_raw(key).get(has_value) );
  if (!has_value) {
    logger::log_line(iter.json_iter(), "ERROR: ", "Cannot find key %.*s", "", -1, 0, logger::log_level::error, static_cast<int>(key.size()), key.data());
    return NO_SUCH_FIELD;
  }
  return value(iter.child());
}

#if SIMDJSON_SUPPORTS_CONCEPTS
namespace key_selector_for_each_detail {

// The handlers of a walk know the keys by the ids of the selector. They offer
//
//   scalar_ids               a bit for every id whose value read_scalar() can read
//   read_scalar(id, json, it) reads a value in place, returns false if that fails
//   handle(id, v)            passes any other value to its callback or target
//   report(id, v)            returns the error of a value that read_scalar() could not read

// One callback for all keys, which takes the index of the key and the value.
template <typename Selector, typename Func>
struct index_handler {
  static constexpr std::uint64_t scalar_ids = 0;

  Func &on_match;

  simdjson_really_inline bool read_scalar(std::size_t, const uint8_t *, value_iterator &) const noexcept {
    return false;
  }

  // Inlines the callback: it is called from this one place.
  simdjson_flatten simdjson_inline error_code handle(std::size_t id, value v) const {
    // The callback gets a temporary: it may take the index by reference and change it.
    if constexpr (std::is_convertible_v<decltype(on_match(Selector::index_of(id), v)), error_code>) {
      return on_match(Selector::index_of(id), v);
    } else {
      on_match(Selector::index_of(id), v);
      return SUCCESS;
    }
  }

  simdjson_really_inline error_code report(std::size_t, value) const noexcept {
    return SUCCESS;
  }
};

// One callback or target for each key. Targets of the same type share their code, and the id
// selects the address: with one copy of the code for each key, a random order of the fields
// makes the choice between the copies hard to predict.
template <typename Selector, typename... Handlers>
struct field_handlers {
  static constexpr std::size_t N = sizeof...(Handlers);

  template <std::size_t I>
  using handler = std::tuple_element_t<I, std::tuple<std::remove_reference_t<Handlers>...>>;

  // The bits of the ids need one word.
  static constexpr bool has_id_bits = Selector::id_count <= 64;

  static constexpr std::uint64_t id_bit(const std::size_t i) noexcept {
    return std::uint64_t{1} << (Selector::id_of(i) % 64);
  }

  template <std::size_t I>
  static constexpr bool is_scalar = has_id_bits && value_iterator::is_scalar_type<handler<I>>;

  static constexpr std::uint64_t scalar_ids = []<std::size_t... J>(std::index_sequence<J...>) {
    return ((is_scalar<J> ? id_bit(J) : 0) | ...);
  }(std::make_index_sequence<N>{});

  // Whether the code of handler I serves handler J as well.
  template <std::size_t I, std::size_t J>
  static constexpr bool serves = I == J ||
      (has_id_bits && !std::is_invocable_v<handler<I>&, value> && std::is_same_v<handler<I>, handler<J>>);

  // The ids that the code of handler I serves.
  template <std::size_t I>
  static constexpr std::uint64_t served_ids = []<std::size_t... J>(std::index_sequence<J...>) {
    return ((serves<I, J> ? id_bit(J) : 0) | ...);
  }(std::make_index_sequence<N>{});

  // Whether the code of an earlier handler serves handler I.
  template <std::size_t I>
  static constexpr bool is_served = []<std::size_t... J>(std::index_sequence<J...>) {
    return (serves<J, I> || ...);
  }(std::make_index_sequence<I>{});

  template <std::size_t I>
  static constexpr bool is_shared = std::popcount(served_ids<I>) > 1;

  static constexpr bool uses_targets = []<std::size_t... I>(std::index_sequence<I...>) {
    return (is_shared<I> || ...);
  }(std::make_index_sequence<N>{});

  // The addresses of the targets that share their code, by id.
  using target_table = std::array<void*, uses_targets ? Selector::id_count : 0>;

  std::tuple<Handlers&&...> &handlers;
  target_table &targets;

  simdjson_really_inline field_handlers(std::tuple<Handlers&&...> &h, target_table &t) noexcept
    : handlers(h), targets(t) {
    set_targets(std::make_index_sequence<N>{});
  }

  template <std::size_t... I>
  simdjson_really_inline void set_targets(std::index_sequence<I...>) noexcept {
    (set_target<I>(), ...);
  }

  template <std::size_t I>
  simdjson_really_inline void set_target() noexcept {
    if constexpr (is_shared<I>) {
      targets[Selector::id_of(I)] = std::addressof(std::get<I>(handlers));
    }
  }

  template <std::size_t I>
  static simdjson_really_inline bool serves_id(std::size_t id) noexcept {
    if constexpr (is_shared<I>) {
      return (served_ids<I> >> id) & 1;
    } else {
      constexpr std::size_t id_of_handler = Selector::id_of(I);
      return id == id_of_handler;
    }
  }

  template <std::size_t I>
  simdjson_really_inline handler<I> &get(std::size_t id) const noexcept {
    if constexpr (is_shared<I>) {
      return *static_cast<handler<I>*>(targets[id]);
    } else {
      return std::get<I>(handlers);
    }
  }

  template <std::size_t I = 0>
  simdjson_really_inline bool read_scalar(std::size_t id, const uint8_t *json, value_iterator &it) const noexcept {
    if constexpr (I == N) {
      SIMDJSON_UNREACHABLE();
      return false;
    } else {
      if constexpr (is_scalar<I> && !is_served<I>) {
        if (serves_id<I>(id)) {
          return it.read_scalar(json, get<I>(id));
        }
      }
      return read_scalar<I + 1>(id, json, it);
    }
  }

  template <std::size_t I = 0>
  simdjson_really_inline error_code handle(std::size_t id, value v) const {
    if constexpr (I == N) {
      SIMDJSON_UNREACHABLE();
      return SUCCESS;
    } else {
      if constexpr (!is_scalar<I> && !is_served<I>) {
        if (serves_id<I>(id)) {
          return call(get<I>(id), v);
        }
      }
      return handle<I + 1>(id, v);
    }
  }

  template <std::size_t I = 0>
  simdjson_really_inline error_code report(std::size_t id, value v) const noexcept {
    if constexpr (I == N) {
      SIMDJSON_UNREACHABLE();
      return SUCCESS;
    } else {
      if constexpr (is_scalar<I> && !is_served<I>) {
        if (serves_id<I>(id)) {
          return v.get(get<I>(id));
        }
      }
      return report<I + 1>(id, v);
    }
  }

  template <typename Handler>
  static simdjson_really_inline error_code call(Handler &h, value v) {
    if constexpr (!std::is_invocable_v<Handler&, value>) {
      // A target: assign the value to it.
      return v.get(h);
    } else if constexpr (std::is_convertible_v<decltype(h(v)), error_code>) {
      // Anything convertible to error_code (error_code, or a for_each_result from a nested
      // for_each) has its error captured and propagated.
      return h(v);
    } else {
      // A handler returning void runs for its side effects.
      h(v);
      return SUCCESS;
    }
  }
};

} // namespace key_selector_for_each_detail

template <typename Selector, typename Handlers>
simdjson_flatten simdjson_inline for_each_result object::walk_fields(const Handlers &handlers) {
#if SIMDJSON_DEVELOPMENT_CHECKS
  // Mirror object::begin(): for_each must start at the beginning of the object,
  // not from some position left behind by a prior find_field on the same object.
  if (!iter.is_at_iterator_start()) { return {OUT_OF_ORDER_ITERATION, 0}; }
#endif
  // We operate on a copy of the iterator, as object::begin() would.
  value_iterator it = iter;
  if (!it.is_open()) {
    return {SUCCESS, 0};
  }

  // Track which keys have already matched, by their ids, in a bitset of fixed size (one 64-bit
  // word per 64 ids): every key is handled once, on its first occurrence, and we stop as soon
  // as every key has matched.
  constexpr std::size_t SEEN_WORDS = (Selector::id_count + 63) / 64;
  std::array<std::uint64_t, SEEN_WORDS> seen{};
  constexpr std::array<std::uint64_t, SEEN_WORDS> ALL_SEEN = []() {
    std::array<std::uint64_t, SEEN_WORDS> words{};
    for (std::size_t i = 0; i < Selector::size(); ++i) {
      const std::size_t id = Selector::id_of(i);
      words[id / 64] |= std::uint64_t{1} << (id % 64);
    }
    return words;
  }();

  // Compare the whole bitset only once the word of this key is full, so that a match does
  // not read back every word.
  const auto has_seen_all = [&](std::size_t id) simdjson_lambda_really_inline {
    return seen[id / 64] == ALL_SEEN[id / 64] && seen == ALL_SEEN;
  };

  // Counted from the bits only when the walk ends: a counter would be one more
  // value that has to survive every callback.
  const auto matched = [&seen]() noexcept {
    std::size_t count = 0;
    for (const std::uint64_t word : seen) {
      count += std::size_t(std::popcount(word));
    }
    return count;
  };

  // The position stays in a register while the values are scalars that are skipped or read in
  // place. It is written back to the iterator for callbacks, arrays and objects, at the end and
  // for errors, which are all left to the functions of the iterator.
  json_iterator &tokens = it.json_iter();
  const uint8_t *const json = tokens.token.buf;
  token_position position = tokens.position();
  const bool look_ahead = it.can_look_ahead();
#if SIMDJSON_DEVELOPMENT_CHECKS
  constexpr bool read_in_place = false; // the getters check that no string is read twice
#else
  const bool read_in_place = look_ahead;
#endif // SIMDJSON_DEVELOPMENT_CHECKS

  const auto enter_value = [&]() simdjson_lambda_really_inline {
    tokens.token.set_position(position + 2);
    tokens.descend_to(it.depth() + 1);
  };

  error_code error;
  while (true) {
    raw_json_string key(&json[*position] + 1);
    if (simdjson_unlikely(!look_ahead || json[*position] != '"' || json[position[1]] != ':')) {
      tokens.token.set_position(position);
      if ((error = it.field_key_and_colon(key))) {
        break;
      }
      tokens.ascend_to(it.depth());
      position = tokens.position() - 2;
    }

    // Either the raw bytes alone tell the keys apart (the closing quote bounds a key), or the
    // colon after the key gives its length to the hash, avoiding a forward SIMD scan.
    std::size_t length = 0;
    if constexpr (!Selector::is_length_free) {
      length = value_iterator::key_length(key, &json[position[1]]);
    }
    const std::size_t id = Selector::match_id(key.raw(), length);

    // A repeated key counts as not selected.
    if (id < Selector::id_count && (seen[id / 64] & (std::uint64_t{1} << (id % 64))) == 0) {
      seen[id / 64] |= std::uint64_t{1} << (id % 64);

      const bool is_scalar = Handlers::scalar_ids != 0 && ((Handlers::scalar_ids >> (id % 64)) & 1);
      if (is_scalar && simdjson_likely(read_in_place && handlers.read_scalar(id, &json[position[2]], it))) {
        position += 3;
        if (has_seen_all(id)) {
          tokens.token.set_position(position);
          return {SUCCESS, Selector::size()};
        }
      } else {
        enter_value();
        value v(it.child());
        // Unlike a parse error, the error of a handler does not abandon the iterator:
        // the caller can go on with the parent of the object.
        // The key whose handler failed does not count as matched.
        error = is_scalar ? handlers.report(id, v) : handlers.handle(id, v);
        if (error) {
          return {error, matched() - 1};
        }
        if (has_seen_all(id)) {
          return {SUCCESS, Selector::size()};
        }
        // Mirror object_iterator::operator++'s safety rail: if the callback consumed
        // the value and left the iterator closed or in error (e.g. a void callback
        // that swallowed a fatal sub-iteration error), stop here rather than calling
        // skip_child on a closed iterator.
        if (!it.is_open()) {
          return {SUCCESS, matched()};
        }
        // Skip the value (a no-op if the callback consumed it).
        if ((error = it.skip_field_child())) {
          break;
        }
        position = tokens.position();
      }
    } else if (simdjson_likely(look_ahead && json_iterator::is_scalar_start(json[position[2]]))) {
      position += 3;
    } else {
      enter_value();
      if ((error = it.skip_field_value())) {
        break;
      }
      position = tokens.position();
    }

    if (simdjson_likely(look_ahead && json[*position] == ',')) {
      ++position;
    } else {
      // has_next_field() ends the object on '}'.
      tokens.token.set_position(position);
      bool has_next;
      if ((error = it.has_next_field().get(has_next))) {
        break;
      }
      if (!has_next) {
        return {SUCCESS, matched()};
      }
      position = tokens.position();
    }
  }

  it.abandon();
  return {error, matched()};
}

template <typename Selector, typename Func>
  requires key_selector_type<Selector> &&
           std::is_invocable_v<Func&, std::size_t, value>
simdjson_flatten simdjson_inline for_each_result object::for_each(Func&& on_match)
    noexcept(std::is_nothrow_invocable_v<Func&, std::size_t, value>) {
  using handler = key_selector_for_each_detail::index_handler<Selector, std::remove_reference_t<Func>>;
  return walk_fields<Selector>(handler{on_match});
}

template <typename Selector, typename... Handlers>
  requires key_selector_type<Selector> &&
           (sizeof...(Handlers) == Selector::size()) &&
           (key_selector_for_each_detail::field_handler<Handlers> && ...)
simdjson_flatten simdjson_inline for_each_result object::for_each(Handlers&&... on_match)
    noexcept(key_selector_for_each_detail::nothrow_field_handlers_v<Handlers...>) {
  using field_handlers = key_selector_for_each_detail::field_handlers<Selector, Handlers...>;
  std::tuple<Handlers&&...> handlers(std::forward<Handlers>(on_match)...);
  simdjson_indeterminate typename field_handlers::target_table targets;
  return walk_fields<Selector>(field_handlers(handlers, targets));
}

template <constevalutil::fixed_string... Keys, typename... Handlers>
  requires (sizeof...(Handlers) == sizeof...(Keys)) &&
           (sizeof...(Keys) >= 1) && (sizeof...(Keys) <= 255) &&
           (key_selector_for_each_detail::field_handler<Handlers> && ...)
simdjson_inline for_each_result object::for_each(Handlers&&... on_match)
    noexcept(key_selector_for_each_detail::nothrow_field_handlers_v<Handlers...>) {
  using Selector = key_selector<Keys...>;
  return this->template for_each<Selector>(std::forward<Handlers>(on_match)...);
}
#endif

simdjson_inline simdjson_result<object> object::start(value_iterator &iter) noexcept {
  SIMDJSON_TRY( iter.start_object().error() );
  return object(iter);
}
simdjson_inline simdjson_result<object> object::start_root(value_iterator &iter) noexcept {
  SIMDJSON_TRY( iter.start_root_object().error() );
  return object(iter);
}
simdjson_warn_unused simdjson_inline error_code object::consume() noexcept {
  if(iter.is_at_key()) {
    /**
     * whenever you are pointing at a key, calling skip_child() is
     * unsafe because you will hit a string and you will assume that
     * it is string value, and this mistake will lead you to make bad
     * depth computation.
     */
    /**
     * We want to 'consume' the key. We could really
     * just do _json_iter->return_current_and_advance(); at this
     * point, but, for clarity, we will use the high-level API to
     * eat the key. We assume that the compiler optimizes away
     * most of the work.
     */
    simdjson_unused raw_json_string actual_key;
    auto error = iter.field_key().get(actual_key);
    if (error) { iter.abandon(); return error; };
    // Let us move to the value while we are at it.
    if ((error = iter.field_value())) { iter.abandon(); return error; }
  }
  auto error_skip = iter.json_iter().skip_child(iter.depth()-1);
  if(error_skip) { iter.abandon(); }
  return error_skip;
}

simdjson_inline simdjson_result<std::string_view> object::raw_json() noexcept {
#if SIMDJSON_DEVELOPMENT_CHECKS
  if (locked) return OUT_OF_ORDER_ITERATION;
#endif
  const uint8_t * starting_point{iter.peek_start()};
  auto error = consume();
  if(error) { return error; }
  // After 'consume()', the last token consumed is the closing brace: we end on it
  // rather than on the next token, which may follow white space.
  const uint8_t * final_point{iter._json_iter->token.peek(-1) + 1};
  return std::string_view(reinterpret_cast<const char*>(starting_point), size_t(final_point - starting_point));
}

simdjson_inline simdjson_result<object> object::started(value_iterator &iter) noexcept {
  SIMDJSON_TRY( iter.started_object().error() );
  return object(iter);
}

simdjson_inline object object::resume(const value_iterator &iter) noexcept {
  return iter;
}

simdjson_inline object::object(const value_iterator &_iter) noexcept
  : iter{_iter}
{
}

simdjson_inline simdjson_result<object_iterator> object::begin() & noexcept {
#if SIMDJSON_DEVELOPMENT_CHECKS
  if (!iter.is_at_iterator_start() || locked) { return OUT_OF_ORDER_ITERATION; }
  return object_iterator(iter, this);
#endif
  return object_iterator(iter);
}
simdjson_inline simdjson_result<object_iterator> object::begin() && noexcept {
#if SIMDJSON_DEVELOPMENT_CHECKS
  // The object is a temporary that the iterator may outlive: do not lock it.
  if (!iter.is_at_iterator_start() || locked) { return OUT_OF_ORDER_ITERATION; }
#endif
  return object_iterator(iter);
}
simdjson_inline simdjson_result<object_iterator> object::end() noexcept {
  return object_iterator(iter);
}

inline simdjson_result<value> object::at_pointer(std::string_view json_pointer) noexcept {
  // An empty pointer has no json_pointer[0]: with a default-constructed
  // std::string_view, reading it dereferences a null pointer.
  if (json_pointer.empty() || json_pointer[0] != '/') { return INVALID_JSON_POINTER; }
  json_pointer = json_pointer.substr(1);
  size_t slash = json_pointer.find('/');
  std::string_view key = json_pointer.substr(0, slash);
  // Grab the child with the given key
  value child;
  error_code error;

  // If there is an escape character in the key, unescape it and then get the child.
  size_t escape = key.find('~');
  if (escape != std::string_view::npos) {
    // Unescape the key
    std::string unescaped(key);
    do {
      switch (unescaped[escape+1]) {
        case '0':
          unescaped.replace(escape, 2, "~");
          break;
        case '1':
          unescaped.replace(escape, 2, "/");
          break;
        default:
          return INVALID_JSON_POINTER; // "Unexpected ~ escape character in JSON pointer");
      }
      escape = unescaped.find('~', escape+1);
    } while (escape != std::string::npos);
    error = find_field(unescaped).get(child);  // Take note find_field does not unescape keys when matching
  } else {
    error = find_field(key).get(child);
  }
  if(error) {
    return error; // we do not continue if there was an error
  }
  // If there is a /, we have to recurse and look up more of the path
  if (slash != std::string_view::npos) {
    return child.at_pointer(json_pointer.substr(slash));
  }
  return child;
}

inline simdjson_result<value> object::at_path(std::string_view json_path) noexcept {
  auto json_pointer = json_path_to_pointer_conversion(json_path);
  if (json_pointer == "-1") {
    return INVALID_JSON_POINTER;
  }
  return at_pointer(json_pointer);
}

#if SIMDJSON_SUPPORTS_CONCEPTS
template <typename Func>
  requires std::invocable<Func, value>
#else
template <typename Func>
#endif
inline error_code object::for_each_at_path_with_wildcard(std::string_view json_path, Func&& callback) noexcept {
  // The path is split once: every field reached by a wildcard sees the same
  // remaining path, so re-parsing it at each one would be quadratic.
  const std::vector<internal::json_path_segment> path = internal::split_json_path(json_path);
  // A path that cannot be parsed matches nothing, whatever the document: say
  // so rather than letting the walk skip it as a mismatch below a wildcard.
  if (path.back().key.empty()) {
    return INVALID_JSON_POINTER;
  }
  return for_each_at_path_segments(path, 0, callback);
}

template <typename Func>
inline error_code object::for_each_at_path_segments(const std::vector<internal::json_path_segment> &path, size_t index, Func &callback) noexcept {
  std::string_view key = path[index].key;
  const bool last = index + 1 == path.size();
  // Empty key means the path segment could not be parsed (including malformed
  // bracket-quoted keys). Match DOM at_path_with_wildcard and avoid treating
  // "no progress" as a recursive lookup of "".
  if (key.empty()) {
    return INVALID_JSON_POINTER;
  }
  // Handle when its the case for wildcard
  if (key == "*") {
    // Loop through each field in the object
    for (auto field : *this) {
      value val;
      SIMDJSON_TRY(field.value().get(val));
      if (last) {
        callback(val);
      } else {
        // A field that does not match the rest of the path is skipped.
        error_code err = val.for_each_at_path_segments(path, index + 1, callback);
        if (err && !internal::is_matching_failure_error(err)) { return err; }
      }
    }
    return SUCCESS;
  } else {
    value val;
    error_code error = find_field(key).get(val);
    if (error) {
      if (error == NO_SUCH_FIELD && path[index].wildcard_follows) {
        return SUCCESS;
      }
      return error;
    }

    if (last) {
      callback(val);
      return SUCCESS;
    } else {
      return val.for_each_at_path_segments(path, index + 1, callback);
    }
  }
}

simdjson_inline simdjson_result<size_t> object::count_fields() & noexcept {
  size_t count{0};
  // Important: we do not consume any of the values.
  for(simdjson_unused auto v : *this) { count++; }
  // The above loop will always succeed, but we want to report errors.
  if(iter.error()) { return iter.error(); }
  // We need to move back at the start because we expect users to iterate through
  // the object after counting the number of elements.
  iter.reset_object();
  return count;
}

simdjson_inline simdjson_result<bool> object::is_empty() & noexcept {
#if SIMDJSON_DEVELOPMENT_CHECKS
  if (locked) return OUT_OF_ORDER_ITERATION;
#endif
  bool is_not_empty;
  auto error = iter.reset_object().get(is_not_empty);
  if(error) { return error; }
  return !is_not_empty;
}

simdjson_inline simdjson_result<bool> object::reset() & noexcept {
#if SIMDJSON_DEVELOPMENT_CHECKS
  if (locked) return OUT_OF_ORDER_ITERATION;
#endif
  return iter.reset_object();
}

simdjson_inline object_position object::get_current_position() const noexcept {
  return object_position{iter.position(), iter.json_iter().depth()};
}

simdjson_inline error_code object::revert_position(object_position position) noexcept {
#if SIMDJSON_DEVELOPMENT_CHECKS
  if (locked) return OUT_OF_ORDER_ITERATION;
#endif
  // json_iterator::reenter_child() requires the live depth to be exactly
  // one level shallower than the target (matching how every other depth
  // transition in this iterator works), and under SIMDJSON_DEVELOPMENT_CHECKS
  // additionally validates against the parser's per-depth container-start
  // bookkeeping. Neither applies here: depending on what was captured and
  // what has happened since (a scalar field fully consumed, a compound
  // value left open, a find_field() miss that scanned past everything),
  // the live depth when reverting can be any number of levels away from
  // the captured one, and the captured depth is not necessarily a
  // container's own start. reenter_at() moves directly, matching how
  // reset_object() itself repositions without going through reenter_child().
  iter.reenter_at(position.position, position.depth);
  return SUCCESS;
}

#if SIMDJSON_DEVELOPMENT_CHECKS
simdjson_inline void object::set_locked(bool _locked) noexcept {
  locked = _locked;
}
#endif

#if SIMDJSON_SUPPORTS_CONCEPTS && SIMDJSON_STATIC_REFLECTION

template<constevalutil::fixed_string... FieldNames, typename T>
  requires(std::is_class_v<T> && (sizeof...(FieldNames) > 0))
simdjson_warn_unused simdjson_inline error_code object::extract_into(T& out) & noexcept {
  static_assert(simdjson::detail::requested_json_keys_match_members<FieldNames...>(^^T, true),
                "extract_into: a requested field name does not match exactly one member of T (after rename, alias and skip)");

  if constexpr (!key_selector_reflection_detail::cached_members_to_extract<T, FieldNames...>.empty()) {
    if (iter.is_at_iterator_start()) {
      return key_selector_reflection_detail::extract_members_at_once<FieldNames...>(*this, out);
    }
  }
  return key_selector_reflection_detail::extract_members<false, FieldNames...>(*this, out);
}

#endif // SIMDJSON_SUPPORTS_CONCEPTS && SIMDJSON_STATIC_REFLECTION

} // namespace ondemand
} // namespace SIMDJSON_IMPLEMENTATION
} // namespace simdjson

namespace simdjson {

simdjson_inline simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::simdjson_result(SIMDJSON_IMPLEMENTATION::ondemand::object &&value) noexcept
    : implementation_simdjson_result_base<SIMDJSON_IMPLEMENTATION::ondemand::object>(std::forward<SIMDJSON_IMPLEMENTATION::ondemand::object>(value)) {}
simdjson_inline simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::simdjson_result(error_code error) noexcept
    : implementation_simdjson_result_base<SIMDJSON_IMPLEMENTATION::ondemand::object>(error) {}

simdjson_inline simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object_iterator> simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::begin() & noexcept {
  if (error()) { return error(); }
  return first.begin();
}
simdjson_inline simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object_iterator> simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::begin() && noexcept {
  if (error()) { return error(); }
  return std::move(first).begin();
}
simdjson_inline simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object_iterator> simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::end() noexcept {
  if (error()) { return error(); }
  return first.end();
}
simdjson_inline simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::value> simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::find_field_unordered(std::string_view key) & noexcept {
  if (error()) { return error(); }
  return first.find_field_unordered(key);
}
simdjson_inline simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::value> simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::find_field_unordered(std::string_view key) && noexcept {
  if (error()) { return error(); }
  return std::forward<SIMDJSON_IMPLEMENTATION::ondemand::object>(first).find_field_unordered(key);
}
simdjson_inline simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::value> simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::operator[](std::string_view key) & noexcept {
  if (error()) { return error(); }
  return first[key];
}
simdjson_inline simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::value> simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::operator[](std::string_view key) && noexcept {
  if (error()) { return error(); }
  return std::forward<SIMDJSON_IMPLEMENTATION::ondemand::object>(first)[key];
}
simdjson_inline simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::value> simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::find_field(std::string_view key) & noexcept {
  if (error()) { return error(); }
  return first.find_field(key);
}
simdjson_inline simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::value> simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::find_field(std::string_view key) && noexcept {
  if (error()) { return error(); }
  return std::forward<SIMDJSON_IMPLEMENTATION::ondemand::object>(first).find_field(key);
}

simdjson_inline simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::value> simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::at_pointer(std::string_view json_pointer) noexcept {
  if (error()) { return error(); }
  return first.at_pointer(json_pointer);
}

simdjson_inline simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::value> simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::at_path(
    std::string_view json_path) noexcept {
  if (error()) {
    return error();
  }
  return first.at_path(json_path);
}

#if SIMDJSON_SUPPORTS_CONCEPTS
template <typename Func>
  requires std::invocable<Func, SIMDJSON_IMPLEMENTATION::ondemand::value>
#else
template <typename Func>
#endif
simdjson_inline error_code simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::for_each_at_path_with_wildcard(std::string_view json_path, Func&& callback) noexcept {
  if (error()) { return error(); }
  return first.for_each_at_path_with_wildcard(json_path, std::forward<Func>(callback));
}

#if SIMDJSON_SUPPORTS_CONCEPTS
template <typename Selector, typename Func>
  requires SIMDJSON_IMPLEMENTATION::ondemand::key_selector_type<Selector> &&
           std::is_invocable_v<Func&, std::size_t, SIMDJSON_IMPLEMENTATION::ondemand::value>
simdjson_inline SIMDJSON_IMPLEMENTATION::ondemand::for_each_result
simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::for_each(Func&& on_match)
    noexcept(std::is_nothrow_invocable_v<Func&, std::size_t, SIMDJSON_IMPLEMENTATION::ondemand::value>) {
  if (error()) { return {error(), 0}; }
  return first.template for_each<Selector>(std::forward<Func>(on_match));
}

template <typename Selector, typename... Handlers>
  requires SIMDJSON_IMPLEMENTATION::ondemand::key_selector_type<Selector> &&
           (sizeof...(Handlers) == Selector::size()) &&
           (SIMDJSON_IMPLEMENTATION::ondemand::key_selector_for_each_detail::field_handler<Handlers> && ...)
simdjson_inline SIMDJSON_IMPLEMENTATION::ondemand::for_each_result
simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::for_each(Handlers&&... on_match)
    noexcept(SIMDJSON_IMPLEMENTATION::ondemand::key_selector_for_each_detail::nothrow_field_handlers_v<Handlers...>) {
  if (error()) { return {error(), 0}; }
  return first.template for_each<Selector>(std::forward<Handlers>(on_match)...);
}

template <constevalutil::fixed_string... Keys, typename... Handlers>
  requires (sizeof...(Handlers) == sizeof...(Keys)) &&
           (sizeof...(Keys) >= 1) && (sizeof...(Keys) <= 255) &&
           (SIMDJSON_IMPLEMENTATION::ondemand::key_selector_for_each_detail::field_handler<Handlers> && ...)
simdjson_inline SIMDJSON_IMPLEMENTATION::ondemand::for_each_result
simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::for_each(Handlers&&... on_match)
    noexcept(SIMDJSON_IMPLEMENTATION::ondemand::key_selector_for_each_detail::nothrow_field_handlers_v<Handlers...>) {
  if (error()) { return {error(), 0}; }
  return first.template for_each<Keys...>(std::forward<Handlers>(on_match)...);
}
#endif

inline simdjson_result<bool> simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::reset() noexcept {
  if (error()) { return error(); }
  return first.reset();
}

inline simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object_position> simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::get_current_position() noexcept {
  if (error()) { return error(); }
  return first.get_current_position();
}

inline error_code simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::revert_position(SIMDJSON_IMPLEMENTATION::ondemand::object_position position) noexcept {
  if (error()) { return error(); }
  return first.revert_position(position);
}

inline simdjson_result<bool> simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::is_empty() noexcept {
  if (error()) { return error(); }
  return first.is_empty();
}

simdjson_inline  simdjson_result<size_t> simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::count_fields() & noexcept {
  if (error()) { return error(); }
  return first.count_fields();
}

simdjson_inline  simdjson_result<std::string_view> simdjson_result<SIMDJSON_IMPLEMENTATION::ondemand::object>::raw_json() noexcept {
  if (error()) { return error(); }
  return first.raw_json();
}

} // namespace simdjson

#endif // SIMDJSON_GENERIC_ONDEMAND_OBJECT_INL_H
