#pragma once

#include <cstdio>
#include <cstdlib>

inline int failures = 0;

inline void check(bool condition, const char* description) {
  std::printf("%s  %s\n", condition ? "ok  " : "FAIL", description);
  if (!condition) ++failures;
}

inline int finish() {
  std::printf("%d failed\n\n", failures);
  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
