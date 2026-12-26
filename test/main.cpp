// Runs all tests, or those whose name contains the argument.
#include <string.h>

#include "support/Check.h"

int main(int argc, char** argv) {
  int ran = 0, bad = 0;
  for (const TestCase& t : testCases()) {
    if (argc > 1 && !strstr(t.name, argv[1])) continue;
    const int before = failures;
    std::cout << t.name << std::endl;
    t.run();
    ran++;
    if (failures != before) bad++;
  }
  std::cout << ran - bad << " of " << ran << " tests passed\n";
  return bad ? 1 : 0;
}
