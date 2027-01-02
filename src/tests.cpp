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
  expect_lua(
      R"(void empty(void) {}
)",
      R"(function empty()
end
)");

  expect_lua(
      R"(void f(int a, int b) {}
void g(int x) {}
)",
      R"(function f(a, b)
end
function g(x)
end
)");

  expect_lua(
      R"(void f(void);
void f(void) {}
)",
      R"(function f()
end
)");
}

static void test_locals() {
  expect_lua(
      R"(void f(int x) {
    int a, b = x, c = b;
    int d = 42;
}
)",
      R"(function f(x)
    local a
    local b = x
    local c = b
    local d = 42
end
)");

  expect_lua(
      R"(void f(void) {
    int x = 1;
    {
        int x = 2;
        {}
    }
    int y = x;
}
)",
      R"(function f()
    local x = 1
    do
        local x = 2
        do
        end
    end
    local y = x
end
)");
}

static void test_integers() {
  expect_lua(
      R"(void f(void) {
    int a = 0, b = 0xff;
    long long c = 9007199254740991LL;
}
)",
      R"(function f()
    local a = 0
    local b = 255
    local c = 9007199254740991
end
)");
}

int main() {
  test_functions();
  test_locals();
  test_integers();
  puts("All tests passed.");
}
