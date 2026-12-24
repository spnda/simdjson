#ifndef SIMDJSON_GENERIC_ONDEMAND_KEY_SELECTOR_H
#define SIMDJSON_GENERIC_ONDEMAND_KEY_SELECTOR_H

#ifndef SIMDJSON_CONDITIONAL_INCLUDE
#include "simdjson/base.h"
#include "simdjson/common_defs.h"
#include "simdjson/constevalutil.h"
#include "simdjson/generic/ondemand/raw_json_string.h"
#endif // SIMDJSON_CONDITIONAL_INCLUDE

#include <array>
#include <string>      // std::string (key_selector::describe)
#include <string_view>
#include <cstddef>
#include <cstdint>
#include <cstring>     // std::memcpy (portable unaligned load)
#include <type_traits> // std::false_type (is_key_selector)

// AArch64 only: 32-bit ARM (ARMv7) defines __ARM_NEON too, but lacks the
// A64-only instructions (vpmaxq_u32) used below. See issue #2885.
#if defined(__aarch64__)
  #include <arm_neon.h>
  #define SIMDJSON_KEY_SELECTOR_HAS_NEON 1
#else
  #define SIMDJSON_KEY_SELECTOR_HAS_NEON 0
#endif
#if defined(__SSE2__)
  #include <emmintrin.h>
  #define SIMDJSON_KEY_SELECTOR_HAS_SSE2 1
#else
  #define SIMDJSON_KEY_SELECTOR_HAS_SSE2 0
#endif
#if defined(__SSE4_1__)
  #include <smmintrin.h>
  #define SIMDJSON_KEY_SELECTOR_HAS_SSE4_1 1
#else
  #define SIMDJSON_KEY_SELECTOR_HAS_SSE4_1 0
#endif
#if defined(__AVX2__)
  #include <immintrin.h>
  #define SIMDJSON_KEY_SELECTOR_HAS_AVX2 1
#else
  #define SIMDJSON_KEY_SELECTOR_HAS_AVX2 0
#endif
#if defined(__AVX512F__) && defined(__AVX512BW__)
  #include <immintrin.h>
  #define SIMDJSON_KEY_SELECTOR_HAS_AVX512 1
#else
  #define SIMDJSON_KEY_SELECTOR_HAS_AVX512 0
#endif
#if defined(__loongarch_sx)
  #include <lsxintrin.h>
  #define SIMDJSON_KEY_SELECTOR_HAS_LSX 1
#else
  #define SIMDJSON_KEY_SELECTOR_HAS_LSX 0
#endif

// Clang 15 and earlier reject a call to a consteval function from within a
// consteval function template when an argument refers to one of the caller's
// reference parameters ("function parameter 'keys' with unknown value cannot
// be used in a constant expression"). With those compilers, the helpers below
// are merely constexpr: the tables are still computed at compile
// time because they initialize static constexpr data members.
#ifndef SIMDJSON_KEY_SELECTOR_CONSTEVAL
#if defined(__clang__) && ((defined(__apple_build_version__) && __apple_build_version__ < 15000000) || (!defined(__apple_build_version__) && __clang_major__ < 16))
  #define SIMDJSON_KEY_SELECTOR_CONSTEVAL constexpr
#else
  #define SIMDJSON_KEY_SELECTOR_CONSTEVAL consteval
#endif
#endif

#if SIMDJSON_SUPPORTS_CONCEPTS

namespace simdjson {
namespace SIMDJSON_IMPLEMENTATION {
namespace ondemand {

namespace key_selector_detail {

// The bytes of a key that choose its row are read in sections of four.
static constexpr std::size_t SECTION_SIZE = 4;
static constexpr std::size_t MAX_SECTIONS = 4;

// An entry holds the offset of section i in the 6 bits from 6 * i, and what moves the row in its top 8 bits.
static constexpr std::size_t OFFSET_BITS = 6;
static constexpr std::size_t MAX_MOVE_BITS = 8;

// Sections are combined as number * 8 + next. The factor keeps a difference in one section apart from the same
// difference in another one.
static constexpr std::uint32_t SECTION_FACTOR = 8;

// No read of a key goes past its first 64 bytes, which the padding of a document covers.
static constexpr std::size_t MAX_READ = 64;
static_assert(SIMDJSON_PADDING >= MAX_READ, "key_selector reads up to 64 bytes from the start of a key");

// What the lookup needs the length of a key for.
enum class length_use : std::uint8_t {
  none,  // nothing: the section at fixed_offset tells all keys apart
  added, // keys with the same section at fixed_offset have different lengths, and the length moves the slot
  table, // the entry of the length holds the offsets of the sections, and what moves the slot
};

/**
 * How the bytes of a key become a row of the table. The sections of a key are combined into one number:
 *
 *   hash = number * multiplier                             (length_use::none)
 *   hash = number * multiplier + (length << (32 - bits))   (length_use::added)
 *   hash = number * multiplier + entry[length]             (length_use::table)
 *
 * A few neighboring bits of the hash are the slot, and a slot is one or more rows. Where such bits of the section itself
 * tell all keys apart, the multiplier only drops the bytes behind a short key. Otherwise it mixes all bits of the number
 * into the top bits, which are the slot then. A lookup that adds the length reads the bytes of the key without waiting
 * for the length, and needs no entry.
 */
struct slot_plan {
  std::uint32_t multiplier{1};
  std::uint32_t fixed_offset{0};
  std::uint8_t bits{0};  // of the hash that are the slot
  std::uint8_t shift{0}; // of the lowest of these bits
  std::uint8_t sections{1};
  std::uint16_t rows_per_slot{1};
  // Without a table there is one section, at fixed_offset, and no entry.
  length_use length{length_use::none};
  // By key length, in cache lines of 16 lengths.
  alignas(64) std::array<std::uint32_t, 64> entry{};
};

constexpr std::size_t offset_of(const std::uint32_t entry, const std::size_t section) noexcept {
  return (entry >> (OFFSET_BITS * section)) & ((1 << OFFSET_BITS) - 1);
}

constexpr std::size_t slot_of(const std::uint32_t hash, const slot_plan &plan) noexcept {
  return std::size_t{hash >> plan.shift} & ((std::size_t{1} << plan.bits) - 1);
}

// What moves the slot with length_use::added.
constexpr std::uint32_t length_in_hash(const std::size_t length, const std::size_t bits) noexcept {
  return std::uint32_t(length) << (32 - bits);
}

// The first `width` bytes from `offset` of a key and its closing quote, as a little-endian number.
constexpr std::uint32_t section_of(const std::string_view key, const std::size_t offset,
                                   const std::size_t width) noexcept {
  std::uint32_t section = 0;
  for (std::size_t i = 0; i < width; ++i) {
    const char c = offset + i == key.size() ? '"' : key[offset + i];
    section |= std::uint32_t(static_cast<unsigned char>(c)) << (8 * i);
  }
  return section;
}

simdjson_really_inline std::uint32_t load_section(const char *p) noexcept {
  std::uint32_t section;
  std::memcpy(&section, p, sizeof(section));
#if SIMDJSON_IS_BIG_ENDIAN
  section = (section >> 24) | ((section >> 8) & 0xFF00) | ((section << 8) & 0xFF0000) | (section << 24);
#endif
  return section;
}

/**
 * Finds the plan of a key set. The search always ends: when no plan gives every key a slot of its own, keys share
 * slots, and at the latest one slot holds them all.
 *
 * Compilers limit the work of a constant evaluation, and each operator[] of std::array counts as a function call. That
 * is why the data of the search is in plain arrays. Visual Studio runs out of memory when large arrays are cleared again
 * and again, so that only the part of an array that the key set needs is cleared.
 */
template <std::size_t N>
class plan_search {
public:
  constexpr explicit plan_search(const std::array<std::string_view, N> &all_keys) noexcept : keys(all_keys) {
    std::size_t count[64]{};
    for (const std::string_view key : keys) {
      shortest = key.size() < shortest ? key.size() : shortest;
      ++count[key.size()];
    }

    // Keys of one length move together. The largest group is the hardest to place and comes first.
    while (group_begin[groups] < N) {
      std::size_t length = 0;
      for (std::size_t l = 1; l < 64; ++l) {
        length = count[l] > count[length] ? l : length;
      }
      count[length] = 0;

      std::size_t end = group_begin[groups];
      for (std::size_t i = 0; i < N; ++i) {
        if (keys[i].size() == length) {
          order[end++] = i;
        }
      }
      group_begin[++groups] = end;
    }
  }

  constexpr slot_plan run() noexcept {
    slot_plan plan{};
    if constexpr (N == 1) {
      // The only row needs no bits of the hash. The multiplier drops the bytes behind a short key.
      plan.multiplier = std::uint32_t{1} << (8 * (SECTION_SIZE - section_width(0)));
      return plan;
    }

    read_sections();
    if (use_window(plan) || use_fixed_offset(plan)) {
      return plan;
    }

    plan = slot_plan{};
    plan.length = length_use::added;
    if (groups > 1 && use_fixed_offset(plan)) {
      return plan;
    }

    plan = slot_plan{};
    plan.length = length_use::table;
    for (std::uint32_t &number : numbers) {
      number = 0;
    }
    std::size_t sharing = N;
    for (std::size_t sections = 1; sections <= MAX_SECTIONS && sharing > 1; ++sections) {
      plan.sections = std::uint8_t(sections);
      sharing = choose_offsets(sections);
    }

    const std::size_t width = section_width(0);
    for (std::size_t rows = 1;; rows *= 2) {
      plan.rows_per_slot = std::uint16_t(rows);
      if (sharing <= rows && place(plan, groups, SECTION_SIZE - width)) {
        return plan;
      }
    }
  }

private:
  const std::array<std::string_view, N> &keys;
  std::size_t shortest{63};
  std::size_t order[N]{};
  std::size_t group_begin[N + 1]{}; // in order
  std::size_t groups{0};
  std::uint32_t section[MAX_READ][N]{}; // by offset, of each key in order
  std::uint32_t numbers[N]{};           // the combined sections of each key, in order
  std::uint32_t offsets[N]{};           // of each group, as in an entry
  std::size_t slots_tested{0};          // by place, for the current size of the table
  std::uint8_t filled[1024]{};          // by place, the keys in each slot
  std::uint8_t own[1024]{};             // by place_group, the keys of the group in each slot before it moves

  // Only bytes that belong to the shortest key or its closing quote are known for every key.
  constexpr std::size_t section_width(const std::size_t offset) const noexcept {
    const std::size_t left = shortest + 1 - offset;
    return left < SECTION_SIZE ? left : SECTION_SIZE;
  }

  // The bits of a section that only depend on such bytes.
  constexpr std::uint32_t known_bits(const std::size_t offset) const noexcept {
    return ~std::uint32_t{0} >> (8 * (SECTION_SIZE - section_width(offset)));
  }

  struct distinct_numbers {
    std::size_t count;   // of different numbers
    std::size_t sharing; // the most keys with the same number
  };

  // Counts how often each number was added.
  class number_counter {
  public:
    constexpr std::size_t add(const std::uint32_t number) noexcept {
      std::size_t place = (number * 0x9E3779B1U) >> (33 - std::bit_width(CAPACITY));
      while (uses[place] != 0 && values[place] != number) {
        place = (place + 1) % CAPACITY;
      }
      values[place] = number;
      return ++uses[place];
    }

  private:
    static constexpr std::size_t CAPACITY = std::bit_ceil(2 * N);

    std::uint16_t uses[CAPACITY]{};
    std::uint32_t values[CAPACITY]{};
  };

  // A few neighboring bits at the same place in every key that differ between all keys. They select the row without a
  // multiplication, so that a wrong guess of whether the key is selected ends sooner.
  constexpr bool use_window(slot_plan &plan) const noexcept {
    // At the offsets up to the last one, a section has as many known bytes as at the start of the key.
    const std::size_t last_offset = shortest + 1 - section_width(0);
    const std::size_t unknown_bits = 8 * (SECTION_SIZE - section_width(0));
    for (std::size_t bits = std::bit_width(N - 1); (std::size_t{1} << bits) <= plan.entry.size(); ++bits) {
      plan.bits = std::uint8_t(bits);
      for (std::size_t bit = 0; bit + bits <= 8 * (shortest + 1); ++bit) {
        const std::size_t offset = bit / 8 < last_offset ? bit / 8 : last_offset;
        plan.shift = std::uint8_t(unknown_bits + bit - 8 * offset);
        std::uint64_t used = 0;
        std::size_t i = 0;
        for (; i < N; ++i) {
          const std::uint64_t slot = std::uint64_t{1} << slot_of(section[offset][i] << unknown_bits, plan);
          if ((used & slot) != 0) {
            break;
          }
          used |= slot;
        }

        if (i == N) {
          plan.multiplier = std::uint32_t{1} << unknown_bits;
          plan.fixed_offset = std::uint32_t(offset);
          return true;
        }
      }
    }
    return false;
  }

  // One section at the same place in every key.
  constexpr bool use_fixed_offset(slot_plan &plan) noexcept {
    for (std::size_t offset = 0; offset <= shortest && offset + SECTION_SIZE <= MAX_READ; ++offset) {
      const std::uint32_t known = known_bits(offset);
      number_counter counter{};
      std::size_t i = 0;
      for (; i < N; ++i) {
        // Keys of one length follow each other. When the length is added, only they must have different numbers.
        if (plan.length == length_use::added && i != 0 && keys[order[i]].size() != keys[order[i - 1]].size()) {
          counter = number_counter{};
        }

        numbers[i] = section[offset][i] & known;
        if (counter.add(numbers[i]) != 1) {
          break;
        }
      }
      if (i == N) {
        plan.fixed_offset = std::uint32_t(offset);
        return place(plan, 1, SECTION_SIZE - section_width(offset));
      }
    }
    return false;
  }

  // The number of offsets at which a section lies inside a key of this length and its closing quote.
  constexpr std::size_t offset_count(const std::size_t length) const noexcept {
    const std::size_t inside = length + 2 - section_width(0);
    return inside < MAX_READ - SECTION_SIZE + 1 ? inside : MAX_READ - SECTION_SIZE + 1;
  }

  // Reads each key once, from its closing quote to its start. The bytes behind the quote are zeros.
  constexpr void read_sections() noexcept {
    for (std::size_t i = 0; i < N; ++i) {
      const std::string_view key = keys[order[i]];
      std::uint32_t bytes = '"';
      section[key.size()][i] = bytes;
      for (std::size_t offset = key.size(); offset-- > 0;) {
        bytes = (bytes << 8) | static_cast<unsigned char>(key[offset]);
        section[offset][i] = bytes;
      }
    }
  }

  // Chooses offsets for the keys of every length, given those for one section less. Returns the most keys of one
  // length that they do not tell apart.
  constexpr std::size_t choose_offsets(const std::size_t sections) noexcept {
    std::size_t sharing = 1;
    for (std::size_t g = 0; g < groups; ++g) {
      const std::size_t group_sharing = choose_group_offsets(g, sections);
      sharing = group_sharing > sharing ? group_sharing : sharing;
    }
    return sharing;
  }

  constexpr std::size_t choose_group_offsets(const std::size_t group, const std::size_t sections) noexcept {
    const std::size_t first = group_begin[group];
    const std::size_t last = group_begin[group + 1];
    const std::size_t count = offset_count(keys[order[first]].size());
    const std::uint32_t known = known_bits(0);

    // The best section to add to those chosen before.
    std::size_t best_offset = 0;
    distinct_numbers best{0, 0};
    for (std::size_t offset = 0; offset < count && best.sharing != 1; ++offset) {
      number_counter counter{};
      distinct_numbers result{0, 0};
      // An offset is given up as soon as it cannot be better than the best one.
      for (std::size_t i = first; i < last && result.count + (last - i) > best.count; ++i) {
        const std::size_t uses = counter.add((numbers[i] * SECTION_FACTOR + section[offset][i]) & known);
        result.count += uses == 1;
        result.sharing = uses > result.sharing ? uses : result.sharing;
      }
      if (result.count > best.count) {
        best = result;
        best_offset = offset;
      }
    }

    offsets[group] |= std::uint32_t(best_offset << (OFFSET_BITS * (sections - 1)));
    for (std::size_t i = first; i < last; ++i) {
      numbers[i] = (numbers[i] * SECTION_FACTOR + section[best_offset][i]) & known;
    }
    return best.sharing;
  }

  static constexpr std::uint64_t next_random(std::uint64_t &state) noexcept {
    state += 0x9E3779B97F4A7C15ULL;
    std::uint64_t z = state;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
  }

  // An odd number times 2^(8 * unknown_bytes), which drops the last bytes of a section that lie behind the shortest key
  // and no others: numbers that differ in the known bytes have different hashes.
  static constexpr std::uint32_t next_multiplier(std::uint64_t &state, const std::size_t unknown_bytes) noexcept {
    return (std::uint32_t(next_random(state)) | 1) << (8 * unknown_bytes);
  }

  // Whether random slots have a fair chance to hold a group of `count` keys: the expected number of slots with too
  // many keys is count^(rows + 1) / ((rows + 1)! * 2^(bits * rows)).
  static constexpr bool worth_trying(const std::size_t count, const std::size_t bits, const std::size_t rows) noexcept {
    double too_full = double(count);
    for (std::size_t r = 1; r <= rows; ++r) {
      too_full *= double(count) / double((r + 1) * (std::size_t{1} << bits));
    }
    return N <= (rows << bits) && too_full < 8;
  }

  // Finds a multiplier, and an entry for each group, that put no more than rows_per_slot keys into any slot. A larger
  // table is tried after a limited effort: when many keys nearly fill a table, each attempt takes long and most fail.
  constexpr bool place(slot_plan &plan, const std::size_t group_count, const std::size_t unknown_bytes) noexcept {
    const std::size_t largest = plan.length == length_use::table ? group_begin[1] : N;
    // The hashes are read for every key. Without the entries they must not take more space than the entries would.
    const std::size_t most_bits = plan.length == length_use::added ? std::bit_width(plan.entry.size() - 1) : 10;
    for (std::size_t bits = 1; bits <= most_bits; ++bits) {
      if (!worth_trying(largest, bits, plan.rows_per_slot)) {
        continue;
      }

      plan.bits = std::uint8_t(bits);
      plan.shift = std::uint8_t(32 - bits);
      slots_tested = 0;
      std::uint64_t state = 1;
      while (slots_tested < 4096) {
        plan.multiplier = next_multiplier(state, unknown_bytes);
        for (std::size_t slot = 0; slot < (std::size_t{1} << bits); ++slot) {
          filled[slot] = 0;
        }

        std::size_t placed = 0;
        while (placed < group_count && place_group(plan, placed)) {
          ++placed;
        }
        if (placed == group_count) {
          return true;
        }
      }
    }
    return false;
  }

  constexpr bool place_group(slot_plan &plan, const std::size_t group) noexcept {
    const bool by_length = plan.length == length_use::table;
    const std::size_t first = by_length ? group_begin[group] : 0;
    const std::size_t last = by_length ? group_begin[group + 1] : N;
    const std::uint32_t offsets_entry = by_length ? offsets[group] : 0;
    const std::size_t rows = plan.rows_per_slot;

    // Keys of a group that share a slot do so wherever the group moves.
    std::size_t slot[N]{};
    for (std::size_t i = 0; i < (std::size_t{1} << plan.bits); ++i) {
      own[i] = 0;
    }

    for (std::size_t i = first; i < last; ++i) {
      ++slots_tested;
      const std::uint32_t added =
          plan.length == length_use::added ? length_in_hash(keys[order[i]].size(), plan.bits) : offsets_entry;
      slot[i] = slot_of(numbers[i] * plan.multiplier + added, plan);
      if (++own[slot[i]] > rows) {
        return false;
      }
    }

    const std::size_t slots = std::size_t{1} << plan.bits;
    const std::size_t step = plan.bits > MAX_MOVE_BITS ? std::size_t{1} << (plan.bits - MAX_MOVE_BITS) : 1;
    for (std::size_t move = 0; move < (by_length ? slots : 1); move += step) {
      bool fits = true;
      for (std::size_t i = first; i < last && fits; ++i) {
        ++slots_tested;
        fits = std::size_t{filled[(slot[i] + move) % slots]} + own[slot[i]] <= rows;
      }
      if (!fits) {
        continue;
      }

      for (std::size_t i = first; i < last; ++i) {
        ++filled[(slot[i] + move) % slots];
      }
      if (by_length) {
        plan.entry[keys[order[first]].size()] = std::uint32_t(move << (32 - plan.bits)) | offsets_entry;
      }
      return true;
    }
    return false;
  }
};

template <std::size_t N>
SIMDJSON_KEY_SELECTOR_CONSTEVAL slot_plan make_plan(const std::array<std::string_view, N> &keys) noexcept {
  return plan_search<N>(keys).run();
}

/**
 * A key with its closing quote, padded to 8, 16, 32 or 64 bytes, and a mask of the bytes that belong to it. The key set
 * holds no quote and no backslash, so a match can only be the whole key.
 *
 * The layout is the same for every instruction set, because files of one program that are compiled for different
 * instruction sets share these tables. Each instruction set reads a row in steps of its own size.
 */
template <std::size_t MaxKeyLen>
struct key_row {
  static constexpr std::size_t WIDTH = MaxKeyLen < 8 ? 8 : std::bit_ceil(MaxKeyLen + 1);

  // Rows do not cross a cache line, or start at one.
  static constexpr std::size_t ALIGNMENT = WIDTH < 32 ? 2 * WIDTH : 64;

  alignas(ALIGNMENT) std::array<char, WIDTH> bytes{};
  std::array<char, WIDTH> mask{};

  simdjson_really_inline bool matches(const char *p) const noexcept {
#if SIMDJSON_KEY_SELECTOR_HAS_AVX512
    if constexpr (WIDTH == 64) {
      return matches_avx512(p);
    }
#endif // SIMDJSON_KEY_SELECTOR_HAS_AVX512
#if SIMDJSON_KEY_SELECTOR_HAS_AVX2
    if constexpr (WIDTH >= 32) {
      return matches_avx2(p);
    }
#endif // SIMDJSON_KEY_SELECTOR_HAS_AVX2
#if SIMDJSON_KEY_SELECTOR_HAS_NEON || SIMDJSON_KEY_SELECTOR_HAS_SSE2 || SIMDJSON_KEY_SELECTOR_HAS_LSX
    if constexpr (WIDTH >= 16) {
      return matches_16_bytes(p);
    }
#endif // SIMDJSON_KEY_SELECTOR_HAS_NEON || SIMDJSON_KEY_SELECTOR_HAS_SSE2 || SIMDJSON_KEY_SELECTOR_HAS_LSX
    return matches_8_bytes(p);
  }

private:
  simdjson_really_inline bool matches_8_bytes(const char *p) const noexcept {
    const auto load = [](const char *q) noexcept {
      std::uint64_t word;
      std::memcpy(&word, q, sizeof(word));
      return word;
    };

    std::uint64_t difference = 0;
    for (std::size_t i = 0; i <= MaxKeyLen; i += 8) {
      difference |= (load(p + i) ^ load(bytes.data() + i)) & load(mask.data() + i);
    }
    return difference == 0;
  }

#if SIMDJSON_KEY_SELECTOR_HAS_NEON
  simdjson_really_inline bool matches_16_bytes(const char *p) const noexcept {
    const auto load = [](const char *q) noexcept { return vld1q_u8(reinterpret_cast<const std::uint8_t *>(q)); };
    uint8x16_t difference = vdupq_n_u8(0);
    for (std::size_t i = 0; i <= MaxKeyLen; i += 16) {
      const uint8x16_t changed = veorq_u8(load(p + i), load(bytes.data() + i));
      const uint8x16_t in_key = vandq_u8(changed, load(mask.data() + i));
      difference = i == 0 ? in_key : vorrq_u8(difference, in_key);
    }
    const uint32x4_t words = vreinterpretq_u32_u8(difference);
    return vgetq_lane_u64(vreinterpretq_u64_u32(vpmaxq_u32(words, words)), 0) == 0;
  }
#elif SIMDJSON_KEY_SELECTOR_HAS_SSE4_1
  simdjson_really_inline bool matches_16_bytes(const char *p) const noexcept {
    const auto load = [](const char *q) noexcept { return _mm_loadu_si128(reinterpret_cast<const __m128i *>(q)); };
    __m128i difference = _mm_setzero_si128();
    for (std::size_t i = 0; i <= MaxKeyLen; i += 16) {
      const __m128i changed = _mm_xor_si128(load(p + i), load(bytes.data() + i));
      const __m128i in_key = _mm_and_si128(changed, load(mask.data() + i));
      difference = i == 0 ? in_key : _mm_or_si128(difference, in_key);
    }
    return _mm_testz_si128(difference, difference) != 0;
  }
#elif SIMDJSON_KEY_SELECTOR_HAS_SSE2
  simdjson_really_inline bool matches_16_bytes(const char *p) const noexcept {
    const auto load = [](const char *q) noexcept { return _mm_loadu_si128(reinterpret_cast<const __m128i *>(q)); };
    __m128i difference = _mm_setzero_si128();
    for (std::size_t i = 0; i <= MaxKeyLen; i += 16) {
      const __m128i equal = _mm_cmpeq_epi8(load(p + i), load(bytes.data() + i));
      const __m128i in_key = _mm_andnot_si128(equal, load(mask.data() + i));
      difference = i == 0 ? in_key : _mm_or_si128(difference, in_key);
    }
    return _mm_movemask_epi8(difference) == 0;
  }
#elif SIMDJSON_KEY_SELECTOR_HAS_LSX
  simdjson_really_inline bool matches_16_bytes(const char *p) const noexcept {
    __m128i difference = __lsx_vldi(0);
    for (std::size_t i = 0; i <= MaxKeyLen; i += 16) {
      const __m128i changed = __lsx_vxor_v(__lsx_vld(p + i, 0), __lsx_vld(bytes.data() + i, 0));
      const __m128i in_key = __lsx_vand_v(changed, __lsx_vld(mask.data() + i, 0));
      difference = i == 0 ? in_key : __lsx_vor_v(difference, in_key);
    }
    return __lsx_bz_v(difference);
  }
#endif // SIMDJSON_KEY_SELECTOR_HAS_NEON

#if SIMDJSON_KEY_SELECTOR_HAS_AVX2
  simdjson_really_inline bool matches_avx2(const char *p) const noexcept {
    const auto load = [](const char *q) noexcept { return _mm256_loadu_si256(reinterpret_cast<const __m256i *>(q)); };
    __m256i difference = _mm256_setzero_si256();
    for (std::size_t i = 0; i <= MaxKeyLen; i += 32) {
      const __m256i changed = _mm256_xor_si256(load(p + i), load(bytes.data() + i));
      const __m256i in_key = _mm256_and_si256(changed, load(mask.data() + i));
      difference = i == 0 ? in_key : _mm256_or_si256(difference, in_key);
    }
    return _mm256_testz_si256(difference, difference) != 0;
  }
#endif // SIMDJSON_KEY_SELECTOR_HAS_AVX2

#if SIMDJSON_KEY_SELECTOR_HAS_AVX512
  simdjson_really_inline bool matches_avx512(const char *p) const noexcept {
    const __m512i changed = _mm512_xor_si512(_mm512_loadu_si512(p), _mm512_loadu_si512(bytes.data()));
    return _mm512_test_epi8_mask(changed, _mm512_loadu_si512(mask.data())) == 0;
  }
#endif // SIMDJSON_KEY_SELECTOR_HAS_AVX512
};

/**
 * The hashes are read for every key of a document. A key whose hash is not that of a row is not in the key set, or it
 * would be in that row, so that the rows are only read for keys that very likely match.
 */
template <std::size_t N, std::size_t Rows, std::size_t MaxKeyLen>
struct key_table {
  alignas(64) std::array<std::uint32_t, Rows> hash{};
  std::array<std::uint8_t, Rows> index{};
  std::array<key_row<MaxKeyLen>, Rows> rows{};
  bool distinct{true}; // no key occurs twice
  bool complete{true}; // every key has a row in its slot
};

template <std::size_t N, std::size_t Rows, std::size_t MaxKeyLen>
SIMDJSON_KEY_SELECTOR_CONSTEVAL key_table<N, Rows, MaxKeyLen>
make_table(const std::array<std::string_view, N> &keys, const slot_plan &plan) noexcept {
  std::size_t shortest = MaxKeyLen;
  for (const std::string_view key : keys) {
    shortest = key.size() < shortest ? key.size() : shortest;
  }

  const bool by_length = plan.length == length_use::table;
  key_table<N, Rows, MaxKeyLen> table{};
  for (std::size_t row = 0; row < Rows; ++row) {
    table.index[row] = std::uint8_t(N);

    // The hash of an empty row belongs to another slot, so that no key matches it.
    if (plan.bits != 0) {
      table.hash[row] = std::uint32_t((row / plan.rows_per_slot) ^ 1) << plan.shift;
    }
  }

  for (std::size_t k = 0; k < N; ++k) {
    const std::uint32_t entry = by_length ? plan.entry[keys[k].size()] : 0;
    std::uint32_t number = 0;
    for (std::size_t s = 0; s < plan.sections; ++s) {
      const std::size_t offset = by_length ? offset_of(entry, s) : plan.fixed_offset;
      const std::size_t known = shortest + 1 - (by_length ? 0 : offset);
      number = number * SECTION_FACTOR + section_of(keys[k], offset, known < SECTION_SIZE ? known : SECTION_SIZE);
    }
    const std::uint32_t added =
        plan.length == length_use::added ? length_in_hash(keys[k].size(), plan.bits) : entry;
    const std::uint32_t hash = number * plan.multiplier + added;

    // Equal keys have the same slot, so it is enough to compare a key with those in its slot.
    std::size_t row = slot_of(hash, plan) * plan.rows_per_slot;
    const std::size_t next_slot = row + plan.rows_per_slot;
    for (; row < next_slot && table.index[row] != N; ++row) {
      if (keys[table.index[row]] == keys[k]) {
        table.distinct = false;
        return table;
      }
    }

    if (row == next_slot) {
      table.complete = false;
      return table;
    }

    table.hash[row] = hash;
    table.index[row] = std::uint8_t(k);
    for (std::size_t i = 0; i <= keys[k].size(); ++i) {
      table.rows[row].bytes[i] = i == keys[k].size() ? '"' : keys[k][i];
      table.rows[row].mask[i] = char(0xFF);
    }
  }
  return table;
}

#if SIMDJSON_KEY_SELECTOR_HAS_NEON || SIMDJSON_KEY_SELECTOR_HAS_SSE2 || SIMDJSON_KEY_SELECTOR_HAS_LSX
static constexpr std::size_t QUOTE_STEP = 16;
#else
static constexpr std::size_t QUOTE_STEP = 8;
#endif

// Where the first quote is among the QUOTE_STEP bytes at p, or QUOTE_STEP when there is none.
simdjson_really_inline std::size_t find_quote(const char *p) noexcept {
#if SIMDJSON_KEY_SELECTOR_HAS_NEON
  const uint8x16_t quotes = vceqq_u8(vld1q_u8(reinterpret_cast<const std::uint8_t *>(p)), vdupq_n_u8('"'));
  const uint8x8_t half_bytes = vshrn_n_u16(vreinterpretq_u16_u8(quotes), 4);
  return std::size_t(std::countr_zero(vget_lane_u64(vreinterpret_u64_u8(half_bytes), 0))) / 4;
#elif SIMDJSON_KEY_SELECTOR_HAS_SSE2
  const __m128i quotes = _mm_cmpeq_epi8(_mm_loadu_si128(reinterpret_cast<const __m128i *>(p)), _mm_set1_epi8('"'));
  return std::size_t(std::countr_zero(std::uint32_t(_mm_movemask_epi8(quotes)) | 0x10000));
#elif SIMDJSON_KEY_SELECTOR_HAS_LSX
  const __m128i quotes = __lsx_vseq_b(__lsx_vld(p, 0), __lsx_vreplgr2vr_b('"'));
  return std::size_t(std::countr_zero(std::uint32_t(__lsx_vpickve2gr_w(__lsx_vmskltz_b(quotes), 0)) | 0x10000));
#else
  // The lowest bit that is set in quotes belongs to the first byte that is a quote.
  const std::uint64_t bytes = load_section(p) | (std::uint64_t(load_section(p + 4)) << 32);
  const std::uint64_t difference = bytes ^ 0x2222222222222222;
  const std::uint64_t quotes = (difference - 0x0101010101010101) & ~difference & 0x8080808080808080;
  return std::size_t(std::countr_zero(quotes)) / 8;
#endif
}

// The length of the key at p, or more than MaxKeyLen when the key is longer than that.
template <std::size_t MaxKeyLen>
simdjson_really_inline std::size_t find_key_length(const char *p) noexcept {
  for (std::size_t i = 0; i <= MaxKeyLen; i += QUOTE_STEP) {
    const std::size_t quote = find_quote(p + i);
    if (quote != QUOTE_STEP) {
      return i + quote;
    }
  }
  return MaxKeyLen + 1;
}

template <std::size_t N>
constexpr std::size_t longest_key(const std::array<std::string_view, N> &keys) noexcept {
  std::size_t longest = 0;
  for (const std::string_view key : keys) {
    longest = key.size() > longest ? key.size() : longest;
  }
  return longest;
}

template <std::size_t N>
constexpr bool no_key_is_empty(const std::array<std::string_view, N> &keys) noexcept {
  for (const std::string_view key : keys) {
    if (key.empty()) {
      return false;
    }
  }
  return true;
}

template <std::size_t N>
constexpr bool no_key_has(const std::array<std::string_view, N> &keys, const char c) noexcept {
  for (const std::string_view key : keys) {
    if (key.find(c) != std::string_view::npos) {
      return false;
    }
  }
  return true;
}

// Append the decimal form of v to s. std::to_string is not constexpr.
inline SIMDJSON_CONSTEXPR_STRING void append_uint(std::string &s, std::size_t v) {
  if (v >= 10) {
    append_uint(s, v / 10);
  }
  s.push_back(char('0' + v % 10));
}

inline SIMDJSON_CONSTEXPR_STRING void append_hex(std::string &s, const std::uint32_t v) {
  s += "0x";
  for (int shift = 28; shift >= 0; shift -= 4) {
    s.push_back("0123456789abcdef"[(v >> shift) & 0xF]);
  }
}

} // namespace key_selector_detail

/**
 * Stateless, compile-time key selector.
 *
 * Usage:
 *   using sel_t = key_selector<"id", "text", "user">;
 *   std::size_t i = sel_t::match_raw(raw_key); // returns sel_t::size() on miss
 *
 * A few bytes of a key are hashed into a row of a table. The row holds the
 * hash of its key, which rejects nearly every key that is not selected, and the
 * key itself, which is compared once. Which bytes and which hash is searched at
 * compile time. In large sets of similar keys, a hash may select several rows.
 * All tables are static constexpr, so the lookup fully inlines.
 *
 * Limitations:
 *   - Each key must be at most 63 characters long. Longer keys trigger a
 *     compile-time error.
 *   - The number of keys should be moderate. The hard limit is 255 keys;
 *     compilation time grows with the number of keys, so prefer a few dozen at
 *     most per selector.
 *   - Keys must be distinct, non-empty, and free of backslash, double-quote and
 *     null bytes (matching is done against the raw, unescaped JSON key bytes).
 */
template <constevalutil::fixed_string... Keys>
struct key_selector {
  static constexpr std::size_t N = sizeof...(Keys);
  static_assert(N > 0, "key_selector requires at least one key");
  static_assert(N <= 255, "key_selector supports at most 255 keys");

  static constexpr std::array<std::string_view, N> keys{Keys.view()...};
  static constexpr std::size_t max_key_len = key_selector_detail::longest_key<N>(keys);
  static_assert(max_key_len <= 63, "key_selector keys must be at most 63 characters long");
  static_assert(key_selector_detail::no_key_is_empty<N>(keys), "key_selector keys must not be empty");
  static_assert(key_selector_detail::no_key_has<N>(keys, '\\'), "key_selector keys must not contain a backslash");
  static_assert(key_selector_detail::no_key_has<N>(keys, '"'), "key_selector keys must not contain a double quote");
  static_assert(key_selector_detail::no_key_has<N>(keys, '\0'), "key_selector keys must not contain a null byte");

  static constexpr key_selector_detail::slot_plan plan = key_selector_detail::make_plan<N>(keys);
  static constexpr auto table =
      key_selector_detail::make_table<N, (std::size_t{1} << plan.bits) * plan.rows_per_slot, max_key_len>(keys, plan);
  static_assert(table.distinct, "key_selector keys must be distinct");
  static_assert(table.complete, "key_selector lost a key. This is a bug in simdjson");

  // Whether match_raw(raw_json_string) does not have to look for the end of the key.
  static constexpr bool is_length_free = plan.length == key_selector_detail::length_use::none;

  // A single key that is compared in one step of 16 bytes: comparing its hash first would only add a branch.
  static constexpr bool is_compared_directly = N == 1 && max_key_len < 16;

  static constexpr std::size_t size() noexcept { return N; }

  // A key is known by its row while an object is walked, as long as one word has a bit for every row: that saves
  // loading the index. Otherwise by its index.
  static constexpr std::size_t row_count = table.index.size();
  static constexpr bool is_known_by_row = row_count <= 64;
  static constexpr std::size_t id_count = is_known_by_row ? row_count : N;

  // The id of the key at selector index i.
  static constexpr std::size_t id_of(const std::size_t i) noexcept {
    if (!is_known_by_row) {
      return i;
    }

    std::size_t row = 0;
    while (table.index[row] != i) {
      ++row;
    }
    return row;
  }

  // The selector index of the key with this id.
  static simdjson_really_inline std::size_t index_of(const std::size_t id) noexcept {
    const std::size_t index = is_known_by_row ? table.index[id] : id;
    SIMDJSON_ASSUME(index < N); // empty rows never match
    return index;
  }

  // Like match_raw(), but returns the id of the key, or id_count on miss.
  static simdjson_really_inline std::size_t match_id(const char *p, std::size_t len) noexcept {
    if constexpr (is_known_by_row) {
      return match_row(p, len);
    } else {
      return match_raw(p, len);
    }
  }

  /**
   * Look up a JSON key. p must point just after an opening quote in a padded
   * simdjson buffer, and len must be the length of the key (the distance to its
   * closing quote). Returns the selector index in [0, N) on match, or N on miss.
   */
  static simdjson_really_inline std::size_t match_raw(const char *p, std::size_t len) noexcept {
    const std::size_t row = match_row(p, len);
    if (row == row_count) {
      return N;
    }
    const std::size_t index = table.index[row];
    SIMDJSON_ASSUME(index < N); // empty rows never match
    return index;
  }

  // The row of the key in the table, or row_count on miss.
  static simdjson_really_inline std::size_t match_row(const char *p, [[maybe_unused]] std::size_t len) noexcept {
    if constexpr (is_compared_directly) {
      return table.rows[0].matches(p) ? 0 : row_count;
    }

    std::uint32_t hash = 0;
    if constexpr (plan.length == key_selector_detail::length_use::table) {
      const std::uint32_t entry = plan.entry[len % plan.entry.size()];
      std::uint32_t number = 0;
      for (std::size_t s = 0; s < plan.sections; ++s) {
        const std::size_t offset = key_selector_detail::offset_of(entry, s);
        number = number * key_selector_detail::SECTION_FACTOR + key_selector_detail::load_section(p + offset);
      }
      hash = number * plan.multiplier + entry;
    } else {
      hash = key_selector_detail::load_section(p + plan.fixed_offset) * plan.multiplier;
      if constexpr (plan.length == key_selector_detail::length_use::added) {
        hash += key_selector_detail::length_in_hash(len, plan.bits);
      }
    }

    std::size_t row = key_selector_detail::slot_of(hash, plan) * plan.rows_per_slot;
    for (std::size_t i = 0; i < plan.rows_per_slot; ++i, ++row) {
      if (table.hash[row] == hash && table.rows[row].matches(p)) {
        return row;
      }
    }
    return row_count;
  }

  /**
   * Look up a JSON key. rjs must point just after an opening quote in a padded
   * simdjson buffer. Returns the selector index in [0, N) on match, or N on miss.
   * If the lookup needs the key length, this searches for the closing quote;
   * callers that already know the length should use the (p, len) overload above.
   */
  static simdjson_really_inline std::size_t match_raw(raw_json_string rjs) noexcept {
    const char *p = rjs.raw();
    if constexpr (is_length_free) {
      return match_raw(p, 0);
    } else {
      return match_raw(p, key_selector_detail::find_key_length<max_key_len>(p));
    }
  }

  /** Return the key text at selector index i (i in [0, N)). */
  static constexpr std::string_view key_at(std::size_t i) noexcept {
    return keys[i];
  }

  /**
   * Return a complete, human-readable, multi-line description of how this
   * selector looks up a key. The text mirrors what match_raw() does step by step.
   *
   * Everything it reports is derived from the compile-time tables, so describe()
   * is itself usable in a constant expression when the standard library supports
   * constexpr std::string (__cpp_lib_constexpr_string):
   *
   *   static_assert(!key_selector<"name", "city">::describe().empty());
   *
   * It allocates a std::string and is meant for documentation, debugging and
   * tests, not for any hot path.
   */
  static SIMDJSON_CONSTEXPR_STRING std::string describe() {
    std::string s = "key_selector: ";
    key_selector_detail::append_uint(s, N);
    s += " keys, max key length ";
    key_selector_detail::append_uint(s, max_key_len);
    s += "\nkeys:\n";
    for (std::size_t i = 0; i < N; ++i) {
      s += "  [";
      key_selector_detail::append_uint(s, i);
      s += "] \"";
      s += keys[i];
      s += "\" (length ";
      key_selector_detail::append_uint(s, keys[i].size());
      s += ")\n";
    }
    if constexpr (is_compared_directly) {
      s += "compare the key and its closing quote with the only key\n";
      return s;
    }

    if constexpr (plan.length == key_selector_detail::length_use::table) {
      s += "step 1: read 4 bytes at each of ";
      key_selector_detail::append_uint(s, plan.sections);
      s += " offset(s) as little-endian numbers and combine them, number = number * 8 + next:\n";
      for (std::size_t length = 1; length <= max_key_len; ++length) {
        append_offsets(s, length);
      }
    } else {
      s += "step 1: read 4 bytes at offset ";
      key_selector_detail::append_uint(s, plan.fixed_offset);
      s += " as a little-endian number\n";
    }

    s += "step 2: hash = number * ";
    key_selector_detail::append_hex(s, plan.multiplier);
    if constexpr (plan.length == key_selector_detail::length_use::table) {
      s += " + entry";
    } else if constexpr (plan.length == key_selector_detail::length_use::added) {
      s += " + (key length << ";
      key_selector_detail::append_uint(s, 32 - plan.bits);
      s += ")";
    }
    s += " (32 bits)";
    if constexpr (plan.bits != 0) {
      s += "; ";
      key_selector_detail::append_uint(s, plan.bits);
      s += " bit(s) from bit ";
      key_selector_detail::append_uint(s, plan.shift);
    }
    if constexpr (plan.bits == 0) {
      s += "\nstep 3: the only row must hold the same hash:\n";
    } else if constexpr (plan.rows_per_slot == 1) {
      s += " select a row\nstep 3: the row must hold the same hash:\n";
    } else {
      s += " select the first of ";
      key_selector_detail::append_uint(s, plan.rows_per_slot);
      s += " rows\nstep 3: one of the rows must hold the same hash:\n";
    }
    for (std::size_t row = 0; row < table.index.size(); ++row) {
      if (table.index[row] != N) {
        s += "  row ";
        key_selector_detail::append_uint(s, row);
        s += ": key ";
        key_selector_detail::append_uint(s, table.index[row]);
        s += ", hash ";
        key_selector_detail::append_hex(s, table.hash[row]);
        s += "\n";
      }
    }
    s += "step 4: compare the key and its closing quote with the key of that row\n";
    return s;
  }

private:
  // The line of describe() for the keys of one length, if there are any.
  static SIMDJSON_CONSTEXPR_STRING void append_offsets(std::string &s, const std::size_t length) {
    bool used = false;
    for (const std::string_view key : keys) {
      used = used || key.size() == length;
    }
    if (!used) {
      return;
    }

    s += "  key length ";
    key_selector_detail::append_uint(s, length);
    s += ": offsets";
    for (std::size_t i = 0; i < plan.sections; ++i) {
      s += " ";
      key_selector_detail::append_uint(s, key_selector_detail::offset_of(plan.entry[length], i));
    }
    s += ", entry ";
    key_selector_detail::append_hex(s, plan.entry[length]);
    s += "\n";
  }
};

namespace key_selector_detail {
template <typename> struct is_key_selector : std::false_type {};
template <constevalutil::fixed_string... Keys>
struct is_key_selector<key_selector<Keys...>> : std::true_type {};
} // namespace key_selector_detail

/**
 * Matches any instantiation of key_selector<Keys...>. Used to constrain
 * object::for_each so that passing a non-selector type yields a clear
 * constraint error rather than a cascade of failures inside for_each.
 */
template <typename T>
concept key_selector_type = key_selector_detail::is_key_selector<T>::value;

} // namespace ondemand
} // namespace SIMDJSON_IMPLEMENTATION
} // namespace simdjson

#endif // SIMDJSON_SUPPORTS_CONCEPTS

#endif // SIMDJSON_GENERIC_ONDEMAND_KEY_SELECTOR_H
