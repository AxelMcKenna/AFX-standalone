#pragma once
#include <cstdio>

inline int failures = 0;
#define CHECK(condition)                                                                                     \
    do {                                                                                                     \
        if (!(condition)) {                                                                                  \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #condition);                                 \
            ++failures;                                                                                      \
        }                                                                                                    \
    } while (0)
inline int finish(const char* name) {
    std::printf("%s: %s\n", name, failures ? "FAILED" : "ok");
    return failures ? 1 : 0;
}
