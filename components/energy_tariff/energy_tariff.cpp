#include "energy_tariff.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace esphome::energy_tariff {

using tessera::Font;
namespace ui = tessera::ui;

// Draw a compact price history from a Home Assistant sensor's `prices`
// attribute: a list of {time, value} objects. The sensor is selected by the
// person in the tile inspector; no provider is named or contacted by this plugin.
class TariffTile : public tessera::Tile {
 public:
  void create(const tessera::TileContext &c) override {
    width_ = c.width;
    height_ = c.height;
    title_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    lv_obj_set_width(title_, width_);
    lv_obj_set_pos(title_, 0, 0);
    lv_obj_set_height(title_, ui::line_height(Font::BODY));
    lv_obj_set_style_text_align(title_, LV_TEXT_ALIGN_CENTER, 0);

    chart_ = lv_line_create(c.parent);
    lv_obj_set_size(chart_, width_, height_);
    lv_obj_set_style_line_width(chart_, 2, 0);
    lv_obj_set_style_line_rounded(chart_, true, 0);
    lv_obj_set_style_line_color(chart_, ui::color(theme::ACCENT), 0);
    lv_obj_set_style_line_opa(chart_, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_opa(chart_, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(chart_, 0, 0);

    status_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    lv_obj_set_width(status_, width_);
    lv_obj_set_pos(status_, 0, height_ - ui::line_height(Font::BODY));
    lv_obj_set_height(status_, ui::line_height(Font::BODY));
    lv_obj_set_style_text_align(status_, LV_TEXT_ALIGN_CENTER, 0);
    sensor_ = c.options["sensor"] | "";
  }

  void on_state(JsonObjectConst data) override {
    // Tessera keys entity-option updates by the option id ("sensor"), not
    // by the selected Home Assistant entity id stored in sensor_.
    JsonObjectConst entity = data["entities"]["sensor"].as<JsonObjectConst>();
    JsonArrayConst prices = entity["attributes"]["prices"].as<JsonArrayConst>();
    values_.clear();
    append_values(prices);
    if (values_.size() > kMaxPoints) values_.resize(kMaxPoints);
    ready_ = values_.size() >= 2;
  }

  void on_tick(uint32_t) override {
    const int top = ui::line_height(Font::BODY) + 2;
    const int bottom = std::max(top + 1, height_ - ui::line_height(Font::BODY) - 3);
    ui::set_text(title_, "Energy price");
    if (!ready_) {
      ui::set_text(status_, sensor_.empty() ? "Choose a price sensor" : "No price data");
      lv_obj_add_flag(chart_, LV_OBJ_FLAG_HIDDEN);
      return;
    }

    float low = values_[0], high = values_[0];
    for (float value : values_) {
      low = std::min(low, value);
      high = std::max(high, value);
    }
    if (std::fabs(high - low) < 0.0001f) { low -= 0.01f; high += 0.01f; }

    const int plot_w = std::max(2, width_ - 8);
    for (size_t i = 0; i < values_.size(); ++i) {
      points_[i].x = static_cast<lv_coord_t>(4 + i * (plot_w - 1) / (values_.size() - 1));
      points_[i].y = static_cast<lv_coord_t>(bottom - (values_[i] - low) * (bottom - top) / (high - low));
    }
    lv_line_set_points(chart_, points_, static_cast<uint16_t>(values_.size()));
    lv_obj_set_pos(chart_, 0, 0);
    lv_obj_clear_flag(chart_, LV_OBJ_FLAG_HIDDEN);

    char range[48];
    std::snprintf(range, sizeof(range), "%.3g – %.3g", static_cast<double>(low), static_cast<double>(high));
    ui::set_text(status_, range);
  }

  void on_theme() override {
    if (chart_ != nullptr) lv_obj_set_style_line_color(chart_, ui::color(theme::ACCENT), 0);
    if (title_ != nullptr) ui::set_color(title_, theme::MUTED);
    if (status_ != nullptr) ui::set_color(status_, theme::MUTED);
  }

 private:
  static constexpr size_t kMaxPoints = 192;
  void append_values(JsonArrayConst entries) {
    for (JsonVariantConst entry : entries) {
      if (values_.size() >= kMaxPoints) return;
      JsonVariantConst raw = entry["value"];
      if (raw.is<const char *>()) {
        const char *text = raw.as<const char *>();
        char *end = nullptr;
        const float value = std::strtof(text, &end);
        if (end != text && std::isfinite(value)) values_.push_back(value);
      } else if (raw.is<float>() || raw.is<int>()) {
        values_.push_back(raw.as<float>());
      }
    }
  }

  int width_ = 0, height_ = 0;
  std::string sensor_;
  std::vector<float> values_;
  lv_point_precise_t points_[kMaxPoints]{};
  bool ready_ = false;
  lv_obj_t *title_{}, *chart_{}, *status_{};
};

void EnergyTariff::setup() {
  add_tile("prices", [this]() { return new TariffTile(); });
}

}  // namespace esphome::energy_tariff
