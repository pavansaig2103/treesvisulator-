#pragma once

#include <iosfwd>

class JsonLineProtocol {
 public:
  static void run(std::istream& input, std::ostream& output);
};
