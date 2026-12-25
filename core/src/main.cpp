#include "JsonLineProtocol.h"

#include <iostream>

int main() {
  JsonLineProtocol::run(std::cin, std::cout);
  return 0;
}
