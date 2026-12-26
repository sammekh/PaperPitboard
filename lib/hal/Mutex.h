#pragma once

// A lock between tasks. Take it with Lock, which gives it back by itself.
class Mutex {
 public:
  Mutex();
  void lock();
  void unlock();

 private:
  void* handle;
};

class Lock {
 public:
  explicit Lock(Mutex& m) : m(m) { m.lock(); }
  ~Lock() { m.unlock(); }
  Lock(const Lock&) = delete;
  Lock& operator=(const Lock&) = delete;

 private:
  Mutex& m;
};
