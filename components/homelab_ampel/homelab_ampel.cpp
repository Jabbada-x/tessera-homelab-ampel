#include "homelab_ampel.h"
#include "status_model.h"

#include <algorithm>
#include <cstdio>

namespace esphome::homelab_ampel {
namespace ui = tessera::ui;
using tessera::Font;
using tessera::Tone;
using model::Level;
using model::State;

namespace {
constexpr std::array keys{"internet", "proxmox", "nas", "paperless", "ups"};
constexpr std::array state_keys{"online", "offline", "no_data", "line", "battery", "low"};
constexpr std::array level_keys{"all_ok", "unknown", "warning", "critical"};
constexpr std::array tones{Tone::GOOD, Tone::NORMAL, Tone::BUSY, Tone::ALERT};
constexpr std::array marks{"OK", "?", "!", "!!"};

class AmpelTile : public tessera::Tile {
 public:
  explicit AmpelTile(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    w_ = c.width;
    h_ = c.height;
    for (size_t i = 0; i < keys.size(); ++i) configured_[i] = *(c.options[keys[i]] | "") != '\0';
    guard_ = *(c.options["heartbeat"] | "") != '\0';
    rail_ = ui::block(c.parent, theme::MUTED);
    title_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    summary_ = ui::label(c.parent, Font::BODY, theme::INK);
    detail_[0] = ui::label(c.parent, Font::BODY, theme::INK);
    expanded_ = c.columns > 2 || c.rows > 2;
    if (expanded_)
      for (size_t i = 1; i < detail_.size(); ++i) detail_[i] = ui::label(c.parent, Font::BODY, theme::INK);
    if (guard_) age_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    paint(tessera::epoch());
  }

  void on_state(JsonObjectConst data) override {
    const auto entities = data["entities"];
    for (size_t i = 0; i < 4; ++i)
      services_[i] = model::service(entities[keys[i]]["state"] | "", i != 3);
    charge_ = model::value(entities["charge"]["state"] | "");
    if (charge_ > 100) charge_ = -1;
    remaining_ = model::seconds(model::value(entities["runtime"]["state"] | ""),
                                entities["runtime"]["attributes"]["unit_of_measurement"] | "");
    services_[4] = model::ups(entities["ups"]["state"] | "", remaining_);
    stamp_ = model::value(entities["heartbeat"]["state"] | "");
    paint(tessera::epoch());
  }

  void on_tick(uint32_t now) override {
    if (guard_) paint(now);
  }
  void on_theme() override { paint(tessera::epoch()); }

 private:
  static void hide(lv_obj_t *obj) {
    if (obj) lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
  }

  void line(lv_obj_t *obj, const char *text, int x, int y, int width, Font font, Tone tone,
            theme::Role fallback) const {
    if (!obj) return;
    if (y + ui::line_height(font) > h_ || width < 1) {
      hide(obj);
      return;
    }
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
    ui::set_font(obj, font);
    ui::set_tone(obj, tone, fallback);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_width(obj, width);
    ui::set_text(obj, text);
  }

  void paint(uint32_t now) {
    if (!rail_) return;
    const bool fresh = !guard_ || model::recent(now, stamp_);
    auto states = services_;
    std::array<size_t, keys.size()> order{};
    size_t count = 0, faults = 0, unknown = 0;
    for (size_t i = 0; i < keys.size(); ++i) {
      if (!configured_[i]) continue;
      if (i < 4 && !fresh) states[i] = {Level::UNKNOWN, State::NO_DATA};
      order[count++] = i;
      faults += states[i].level >= Level::WARNING;
      unknown += states[i].level == Level::UNKNOWN;
    }
    model::rank(states, order, count);
    const auto overall = count ? states[order[0]].level : Level::UNKNOWN;
    const auto level = static_cast<size_t>(overall);
    const int gap = std::max(2, ui::px(4));
    const int bar = std::max(2, ui::px(3));
    const int x = bar + gap;
    const int avail = std::max(0, w_ - x);
    const int body = ui::line_height(Font::BODY);
    lv_obj_set_size(rail_, bar, h_);
    ui::set_fill(rail_, tones[level], theme::MUTED);
    for (auto *obj : detail_) hide(obj);
    hide(age_);
    hide(title_);
    int y = 0;
    if (h_ >= body * 3 + gap * 2) {
      line(title_, plugin_->text("heading"), x, y, avail, Font::BODY, Tone::NORMAL, theme::MUTED);
      y += body + gap;
    }

    char buffer[96];
    const char *heading = count ? plugin_->text(level_keys[level]) : plugin_->text("setup");
    if (faults > 1)
      std::snprintf(buffer, sizeof(buffer), "%s %u %s", marks[level], static_cast<unsigned>(faults), plugin_->text("faults"));
    else if (!count || overall == Level::OK)
      std::snprintf(buffer, sizeof(buffer), "%s", heading);
    else
      std::snprintf(buffer, sizeof(buffer), "%s %s", marks[level], heading);
    const bool needs_detail = count && overall != Level::OK;
    const int detail_space = needs_detail ? body + gap : 0;
    Font main_font = Font::BODY;
    for (const Font f : {!expanded_ ? Font::VALUE : Font::TITLE, Font::TITLE, Font::BODY}) {
      if (y + ui::line_height(f) + detail_space <= h_ && ui::text_width(buffer, f) <= avail) {
        main_font = f;
        break;
      }
    }
    if (!expanded_)
      y += std::max(0, (h_ - y - ui::line_height(main_font) - detail_space - (guard_ ? body + gap : 0)) / 2);
    line(summary_, buffer, x, y, avail, main_font, Tone::NORMAL, theme::INK);
    y += ui::line_height(main_font) + gap;
    if (!count) return;

    const bool columns = expanded_ && avail >= ui::px(315);
    const int columns_count = columns ? 2 : 1;
    const int item_w = (avail - (columns_count - 1) * gap) / columns_count;
    const size_t max_items = expanded_ ? detail_.size() : 1;
    size_t visible = 0;
    for (; visible < count && visible < max_items; ++visible) {
      if (!expanded_ && overall == Level::OK) break;
      const int row_y = y + static_cast<int>(visible / columns_count) * (body + gap);
      if (row_y + body > h_) break;
      const size_t i = order[visible];
      const auto status = states[i];
      const auto l = static_cast<size_t>(status.level);
      const char *name = plugin_->text(keys[i]);
      const char *reason = plugin_->text(state_keys[static_cast<size_t>(status.state)]);
      if (!expanded_ && faults + unknown > 1) {
        std::snprintf(buffer, sizeof(buffer), "%s %s +%u", name, reason, static_cast<unsigned>(faults + unknown - 1));
      } else if (i == 4 && status.state == State::BATTERY && remaining_ >= 0 && remaining_ <= 86400) {
        std::snprintf(buffer, sizeof(buffer), "%s %s %d min", name, reason, static_cast<int>(std::ceil(remaining_ / 60)));
      } else if (i == 4 && status.state == State::LINE && charge_ >= 0) {
        std::snprintf(buffer, sizeof(buffer), "%s %s %d%%", name, reason, static_cast<int>(std::lround(charge_)));
      } else {
        std::snprintf(buffer, sizeof(buffer), "%s %s", name, reason);
      }
      if (expanded_ && status.level != Level::OK) {
        char tagged[96];
        std::snprintf(tagged, sizeof(tagged), "%s %.90s", marks[l], buffer);
        std::snprintf(buffer, sizeof(buffer), "%s", tagged);
      }
      if (ui::text_width(buffer, Font::BODY) > item_w) {
        if (!expanded_ && faults + unknown > 1)
          std::snprintf(buffer, sizeof(buffer), "%s +%u", name, static_cast<unsigned>(faults + unknown - 1));
        else
          std::snprintf(buffer, sizeof(buffer), "%s %s", marks[l], name);
      }
      line(detail_[visible], buffer, x + static_cast<int>(visible % columns_count) * (item_w + gap),
           row_y, item_w, Font::BODY, Tone::NORMAL, theme::INK);
    }
    if (guard_ && fresh) {
      const int end_y = y + static_cast<int>((visible + columns_count - 1) / columns_count) * (body + gap);
      const auto age = static_cast<unsigned>(std::max(0.0, now - stamp_));
      std::snprintf(buffer, sizeof(buffer), "%s %us", plugin_->text("check"), age);
      line(age_, buffer, x, end_y, avail, Font::BODY, Tone::NORMAL, theme::MUTED);
    }
  }

  const tessera::Plugin *plugin_;
  std::array<bool, keys.size()> configured_{};
  std::array<model::Status, keys.size()> services_{
      model::Status{Level::UNKNOWN, State::NO_DATA}, {Level::UNKNOWN, State::NO_DATA},
      {Level::UNKNOWN, State::NO_DATA}, {Level::UNKNOWN, State::NO_DATA}, {Level::UNKNOWN, State::NO_DATA}};
  std::array<lv_obj_t *, keys.size()> detail_{};
  lv_obj_t *rail_{}, *title_{}, *summary_{}, *age_{};
  int w_{}, h_{};
  bool guard_{}, expanded_{};
  double stamp_{-1}, remaining_{-1}, charge_{-1};
};
}  // namespace

void HomelabAmpel::setup() { add_tile("status", [this]() { return new AmpelTile(this); }); }
}  // namespace esphome::homelab_ampel
