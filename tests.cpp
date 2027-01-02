#include "compiler.h"
#undef NDEBUG
#include <cassert>
#include <cstdio>

static void expect_lua(const char *source, const char *expected) {
  auto lua = compile(source);
  if (!lua || *lua != expected) {
    fprintf(stderr, "Input:\n%s\nExpected:\n%sActual:\n%s\n", source, expected,
            lua ? lua->c_str() : "<compilation failed>");
  }
  assert(lua && *lua == expected);
}

static void test_functions() {
  expect_lua("void empty(void) {}", "function empty()\nend\n");
  expect_lua("void f(int a, int b) {} void g(int x) {}",
             "function f(a, b)\nend\n"
             "function g(x)\nend\n");
  expect_lua("void f(void); void f(void) {}",
             "function f()\nend\n");
}

static void test_locals() {
  expect_lua("void f(int x) { int a, b = x, c = b; int d = 42; }",
             "function f(x)\n"
             "    local a\n"
             "    local b = x\n"
             "    local c = b\n"
             "    local d = 42\n"
             "end\n");
  expect_lua("void f(void) { int x = 1; { int x = 2; {} } int y = x; }",
             "function f()\n"
             "    local x = 1\n"
             "    do\n"
             "        local x = 2\n"
             "        do\n"
             "        end\n"
             "    end\n"
             "    local y = x\n"
             "end\n");
}

static void test_integers() {
  expect_lua("void f(void) { int a = 0, b = 0xff; long long c = 9007199254740991LL; }",
             "function f()\n"
             "    local a = 0\n"
             "    local b = 255\n"
             "    local c = 9007199254740991\n"
             "end\n");
}

int main() {
  test_functions();
  test_locals();
  test_integers();
  puts("All tests passed.");
}
