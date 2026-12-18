#include "observer.hpp"
#include <cassert>
using namespace methanol_observer;
int main() {
  Sample sample;
  assert(sample.status == Status::missing);
  sample.update(true, 13, 200);
  assert(sample.status == Status::baseline);
  sample.update(true, 13, 3199);
  assert(sample.status == Status::baseline);
  sample.update(true, 13, 3200);
  assert(sample.status == Status::quiet);
  sample.update(true, 14, 3201);
  assert(sample.status == Status::changed);
  sample.update(true, 2, 3202);
  assert(sample.status == Status::reset);
  sample.update(true, 3, 3201);
  assert(sample.status == Status::reset);
  sample.update(false, 0, 3300);
  assert(sample.status == Status::missing);
  sample.update(true, 3, 3400);
  assert(sample.status == Status::baseline);
}
