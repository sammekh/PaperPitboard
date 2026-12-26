#include "Activity.h"

#include <HalSystem.h>
#include <Log.h>
#include <string.h>

ActivityManager activities;

void ActivityManager::open(std::unique_ptr<Activity> a) {
  next = std::move(a);
  close = 0;
}

void ActivityManager::replace(std::unique_ptr<Activity> a) {
  next = std::move(a);
  close = 1;
}

void ActivityManager::back(int screens) {
  const int most = static_cast<int>(stack.size()) - 1;
  close = screens < most ? screens : most;
}

void ActivityManager::backTo(const char* name) {
  int n = 0;
  for (auto a = stack.rbegin(); a != stack.rend(); ++a, n++) {
    if (strcmp((*a)->name(), name) == 0) {
      back(n);
      return;
    }
  }
}

void ActivityManager::home() { back(static_cast<int>(stack.size())); }

bool ActivityManager::apply() {
  if (!close && !next) return false;
  for (; close > 0 && !stack.empty(); close--) stack.pop_back();
  const bool opened = next != nullptr;
  if (opened) stack.push_back(std::move(next));
  LOG_INF("ACT", "%s, heap %u", top().name(), static_cast<unsigned>(HalSystem::freeHeap()));
  HalSystem::noteScreen(top().name());
  if (opened) {
    top().onEnter();
  } else {
    top().onResume();
  }
  return true;
}
