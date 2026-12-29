// test_main.cpp — entry point for the unit test binary (make test-unit).
#include "test_harness.h"
#include <cstdlib>
#include <cstring>

int g_checks = 0;
int g_failures = 0;

void test_json();
void test_serialize();
void test_events();
void test_determinism();
void test_scene_load();
void test_text();
void test_quest();
void test_world();
void test_dialogue();
void test_game();
void test_solstice();

int main() {
    const char* part = std::getenv("SOL_PART"); // k/n: only a share of the Solstice tests (make test-unit runs them side by side)
    if (std::getenv("SOL_ONLY") || (part && std::strncmp(part, "0/", 2) != 0)) { test_solstice(); goto done; }
    test_json();
    test_serialize();
    test_events();
    test_determinism();
    test_scene_load();
    test_text();
    test_quest();
    test_world();
    test_dialogue();
    test_game();
    test_solstice();

done:
    std::printf("%s: %d checks, %d failures\n",
                g_failures == 0 ? "OK" : "FAILED", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
