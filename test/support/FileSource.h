#pragma once

#include <DataSource.h>
#include <ctype.h>
#include <stdio.h>

#include <map>
#include <string>
#include <vector>

// A data service made of files: the answer to a path is the file of the same
// name, with everything but letters and digits as '_'. A missing file is a 404.
class FileSource : public DataSource {
 public:
  explicit FileSource(std::string prefix, std::string suffix = "")
      : prefix(std::move(prefix)), suffix(std::move(suffix)) {}

  std::map<std::string, std::string> canned;  // path -> answer, instead of a file
  std::map<int, Problem> failAt;              // the nth request (from 1) fails like this
  std::vector<std::string> asked;
  size_t pieces = 700;  // answers arrive in pieces this large

  Problem get(const char* path, ByteSink& sink) override {
    asked.push_back(path);
    if (const auto f = failAt.find(static_cast<int>(asked.size())); f != failAt.end()) return f->second;
    std::string body;
    if (const auto c = canned.find(path); c != canned.end()) {
      body = c->second;
    } else {
      std::string name = prefix;
      for (const char* p = path; *p; p++) name += isalnum(static_cast<unsigned char>(*p)) ? *p : '_';
      FILE* f = fopen((name + suffix).c_str(), "rb");
      if (!f) return Problem::NotFound;
      char buf[4096];
      for (size_t n; (n = fread(buf, 1, sizeof buf, f)) > 0;) body.append(buf, n);
      fclose(f);
    }
    sink.restart();
    for (size_t at = 0; at < body.size(); at += pieces) sink.feed(body.data() + at, std::min(pieces, body.size() - at));
    return sink.finish() ? Problem::None : Problem::BadAnswer;
  }

 private:
  std::string prefix, suffix;
};

class QuietProgress : public Progress {
 public:
  std::vector<std::string> said;
  void say(const char* text) override { said.push_back(text); }
  bool stopped() const override { return false; }
};
