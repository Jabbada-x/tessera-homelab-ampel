#include "status_model.h"
#include <cassert>
using namespace esphome::homelab_ampel::model;
int main() {
  assert(service("on", true).level == Level::OK);
  assert(service("up", true).level == Level::OK);
  assert(service("down", true).level == Level::CRITICAL);
  assert(service("down", false).level == Level::WARNING);
  assert(service("pending", true).level == Level::UNKNOWN);
  assert(service("maintenance", true).level == Level::UNKNOWN);
  assert(service("up", true, false).level == Level::UNKNOWN);
  assert(service("12.3", true).level == Level::UNKNOWN);
  assert(service("off", false).level == Level::WARNING);
  assert(service("off", true).level == Level::CRITICAL);
  assert(service("unavailable", true).level == Level::UNKNOWN);
  assert(service("on", true, false).level == Level::UNKNOWN);
  assert(service("off", false, false).level == Level::UNKNOWN);
  assert(ups("OL CHRG", 60).level == Level::OK);
  assert(ups("OB DISCHRG", 300).level == Level::WARNING);
  assert(ups("OB", 299).level == Level::CRITICAL);
  assert(ups("OB", -1).level == Level::WARNING);
  assert(ups("OB LB", 1200).level == Level::CRITICAL);
  assert(ups("OL LB", -1).level == Level::CRITICAL);
  assert(ups("XOB", 0).level == Level::UNKNOWN);
  assert(ups("unavailable", 60).level == Level::UNKNOWN);
  assert(seconds(4.5, "min") == 270);
  assert(seconds(1, "h") == 3600);
  assert(seconds(1, "ms") == -1);
  assert(value("") < 0 && value("nan") < 0 && value("inf") < 0 && value("12x") < 0);
  assert(recent(1180, 1000) && !recent(1181, 1000));
  assert(recent(1000, 1005) && !recent(1000, 1006) && !recent(0, 1000));
  std::array items{service("off", false), service("unavailable", true), service("off", true), ups("OB", 700)};
  std::array<size_t, 4> order{0, 1, 2, 3};
  rank(items, order, 4);
  assert((order == std::array<size_t, 4>{2, 0, 3, 1}));
}
