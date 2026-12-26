#pragma once

// A test framework in a few lines. A test is TEST(name) { ... CHECK_EQ(a, b); ... }.
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct TestCase {
  const char* file;
  const char* name;
  std::function<void()> run;
};
inline std::vector<TestCase>& testCases() {
  static std::vector<TestCase> all;
  return all;
}
inline int failures = 0;

struct AddTest {
  AddTest(const char* file, const char* name, std::function<void()> f) {
    testCases().push_back({file, name, std::move(f)});
  }
};

inline void report(const char* file, int line, const std::string& what) {
  failures++;
  std::cout << "    " << file << ":" << line << ": " << what << "\n";
}

template <class A, class B>
void checkEqual(const char* file, int line, const char* text, const A& a, const B& b) {
  if (a == b) return;
  std::ostringstream s;
  s << text << ": got " << a << ", expected " << b;
  report(file, line, s.str());
}

#define TEST(name)                                        \
  static void name();                                     \
  static const AddTest add_##name(__FILE__, #name, name); \
  static void name()
#define CHECK(x) \
  if (!(x)) report(__FILE__, __LINE__, #x)
#define CHECK_EQ(a, b) checkEqual(__FILE__, __LINE__, #a, a, b)
#define CHECK_TEXT(a, b) checkEqual(__FILE__, __LINE__, #a, std::string(a), std::string(b))
