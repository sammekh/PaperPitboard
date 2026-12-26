// Runs all tests, or those whose name contains the second argument.
#include <string.h>

#include "support/Check.h"

std::string pictureFolder;

int main(int argc, char** argv) {
  pictureFolder = argc > 1 ? argv[1] : ".";
  int ran = 0, bad = 0;
  for (const TestCase& t : testCases()) {
    if (argc > 2 && !strstr(t.name, argv[2])) continue;
    const int before = failures;
    std::cout << t.name << std::endl;
    t.run();
    ran++;
    if (failures != before) bad++;
  }
  std::cout << ran - bad << " of " << ran << " tests passed\n";
  return bad ? 1 : 0;
}
