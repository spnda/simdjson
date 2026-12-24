// The keys of an ondemand::key_selector must be distinct. A repeated key must be
// reported as such.
#include "simdjson.h"

#if SIMDJSON_SUPPORTS_CONCEPTS

#if COMPILATION_TEST_USE_FAILING_CODE
using fields = simdjson::ondemand::key_selector<"username", "location", "username">;
#else
using fields = simdjson::ondemand::key_selector<"username", "location", "language">;
#endif

int main() {
  return static_cast<int>(fields::size()) - 3;
}

#else

// key_selector requires C++20 concepts; without them there is nothing to check.
int main() { return 0; }

#endif
