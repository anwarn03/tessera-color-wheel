#include "tessera_color_wheel.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace esphome::tessera_color_wheel {
using tessera::Font;
namespace ui = tessera::ui;

namespace {
constexpr float PI = 3.14159265358979323846f;
constexpr int SECTORS = 36;
int clamp_int(int v, int lo, int hi) { return std::max(lo, std::min(v, hi)); }
lv_color_t hue_color(int hue, int saturation = 100) {
  return lv_color_hsv_to_rgb(static_cast<uint16_t>(hue % 360),
                             static_cast<uint8_t>(clamp_int(saturation, 0, 100)),
                             100);
}
}  // namespace

// One independent full-page light tile. The core owns its LVGL children and lifetime.
class WheelTile : public tessera::Tile {
 public:
  explicit WheelTile(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    entity_ = c.entity ? c.entity : "";
    width_ = c.width;
    height_ = c.height;
    cx_ = width_ / 2;
    cy_ = std::max(95, height_ / 2 - 25);
    radius_ = std::min({(width_ - 34) / 2, (height_ - 112) / 2, 164});
    radius_ = std::max(52, radius_);

    title_ = ui::label(c.parent, Font::TITLE, theme::INK);
    lv_obj_set_size(title_, width_, ui::line_height(Font::TITLE));
    lv_obj_set_style_text_align(title_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(title_, 0, 5);
    ui::set_text(title_, c.name && c.name[0] ? c.name : plugin_->text("title"));

    power_ = ui::label(c.parent, Font::BODY, theme::INK);
    lv_obj_set_size(power_, 66, ui::line_height(Font::BODY));
    lv_obj_set_pos(power_, width_ - 68, 6);
    lv_obj_set_style_text_align(power_, LV_TEXT_ALIGN_RIGHT, 0);
    ui::set_text(power_, "ON/OFF");

    // A hue wheel drawn with 36 tiny LVGL arcs, not a 480x480 bitmap.
    // These are visual objects: Tessera handles the actual touch on the tile.
    for (int i = 0; i < SECTORS; ++i) {
      auto *a = lv_arc_create(c.parent);
      lv_obj_set_size(a, radius_ * 2, radius_ * 2);
      lv_obj_set_pos(a, cx_ - radius_, cy_ - radius_);
      lv_obj_clear_flag(a, LV_OBJ_FLAG_CLICKABLE);
      lv_obj_set_style_bg_opa(a, LV_OPA_TRANSP, LV_PART_MAIN);
      lv_obj_set_style_arc_opa(a, LV_OPA_TRANSP, LV_PART_MAIN);
      lv_obj_set_style_arc_width(a, 24, LV_PART_INDICATOR);
      lv_obj_set_style_arc_rounded(a, false, LV_PART_INDICATOR);
      lv_obj_set_style_arc_color(a, hue_color(i * 360 / SECTORS), LV_PART_INDICATOR);
      lv_arc_set_angles(a, i * 360 / SECTORS, (i + 1) * 360 / SECTORS + 1);
    }

    middle_ = lv_obj_create(c.parent);
    lv_obj_set_size(middle_, 94, 94);
    lv_obj_set_pos(middle_, cx_ - 47, cy_ - 47);
    lv_obj_set_style_radius(middle_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(middle_, 2, 0);
    lv_obj_set_style_border_color(middle_, ui::color(theme::INK), 0);
    lv_obj_set_style_bg_opa(middle_, LV_OPA_COVER, 0);
    lv_obj_clear_flag(middle_, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    percent_ = ui::label(c.parent, Font::BODY_LARGE, theme::INK);
    lv_obj_set_width(percent_, 90);
    lv_obj_set_pos(percent_, cx_ - 45, cy_ - ui::line_height(Font::BODY_LARGE) / 2);
    lv_obj_set_style_text_align(percent_, LV_TEXT_ALIGN_CENTER, 0);

    marker_ = lv_obj_create(c.parent);
    lv_obj_set_size(marker_, 16, 16);
    lv_obj_set_style_radius(marker_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(marker_, lv_color_white(), 0);
    lv_obj_set_style_border_color(marker_, ui::color(theme::MUTED), 0);
    lv_obj_set_style_border_width(marker_, 2, 0);
    lv_obj_clear_flag(marker_, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    // Bottom brightness control is intentionally static; tap to adjust it.
    bar_y_ = std::min(height_ - 56, cy_ + radius_ + 26);
    bar_x_ = 36;
    bar_w_ = std::max(30, width_ - 72);
    bar_ = lv_obj_create(c.parent);
    lv_obj_set_pos(bar_, bar_x_, bar_y_);
    lv_obj_set_size(bar_, bar_w_, 16);
    lv_obj_set_style_radius(bar_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(bar_, ui::color(theme::MUTED), 0);
    lv_obj_set_style_border_width(bar_, 0, 0);
    lv_obj_clear_flag(bar_, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    fill_ = lv_obj_create(c.parent);
    lv_obj_set_pos(fill_, bar_x_, bar_y_);
    lv_obj_set_size(fill_, bar_w_, 16);
    lv_obj_set_style_radius(fill_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(fill_, 0, 0);
    lv_obj_clear_flag(fill_, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    hint_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    lv_obj_set_size(hint_, width_, ui::line_height(Font::BODY));
    lv_obj_set_pos(hint_, 0, std::min(height_ - ui::line_height(Font::BODY), bar_y_ + 21));
    lv_obj_set_style_text_align(hint_, LV_TEXT_ALIGN_CENTER, 0);
    ui::set_text(hint_, plugin_->text("hint"));
    paint();
  }

  void on_state(JsonObjectConst state) override {
    std::string s = state["state"] | "";
    on_ = s == "on";
    if (state["attributes"]["brightness"].is<int>())
      brightness_ = clamp_int((state["attributes"]["brightness"].as<int>() * 100 + 127) / 255, 1, 100);
    JsonArrayConst hs = state["attributes"]["hs_color"].as<JsonArrayConst>();
    if (!hs.isNull() && hs.size() >= 2) {
      hue_ = clamp_int(static_cast<int>(hs[0].as<float>()), 0, 359);
      sat_ = clamp_int(static_cast<int>(hs[1].as<float>()), 0, 100);
    }
    paint();
  }

  void on_theme() override {
    ui::set_color(title_, theme::INK);
    ui::set_color(power_, theme::INK);
    ui::set_color(percent_, theme::INK);
    ui::set_color(hint_, theme::MUTED);
    paint();
  }

  void on_tap() override {
    if (entity_.empty()) return;
    auto p = tessera::tap_point();
    if (p.x < 0 || p.y < 0) return;
    const int dx = p.x - cx_, dy = p.y - cy_;
    const int rr = dx * dx + dy * dy;
    const int inner = std::max(4, radius_ - 34);

    // Tap the outer ring to set hue. Tap inside it to set saturation.
    if (rr <= (radius_ + 15) * (radius_ + 15)) {
      if (rr >= inner * inner) {
        float degrees = std::atan2(static_cast<float>(dy), static_cast<float>(dx)) * 180.f / PI;
        if (degrees < 0) degrees += 360.f;
        hue_ = clamp_int(static_cast<int>(degrees), 0, 359);
      } else {
        sat_ = clamp_int(static_cast<int>(std::sqrt(static_cast<float>(rr)) * 100.f / inner), 0, 100);
      }
      send_color();
      return;
    }
    if (p.y >= bar_y_ - 14 && p.y <= bar_y_ + 34) {
      brightness_ = clamp_int((p.x - bar_x_) * 100 / bar_w_, 1, 100);
      send_color();
      return;
    }
    // Top-right corner toggles power.
    if (p.y < 55 && p.x > width_ - 72)
      tessera::action(on_ ? "light.turn_off" : "light.turn_on", entity_);
  }

 private:
  void send_color() {
    JsonDocument params;
    auto hs = params["hs_color"].to<JsonArray>();
    hs.add(hue_);
    hs.add(sat_);
    params["brightness_pct"] = brightness_;
    tessera::action("light.turn_on", entity_, params);
  }

  void paint() {
    if (!middle_) return;
    lv_obj_set_style_bg_color(middle_, hue_color(hue_, sat_), 0);
    lv_obj_set_style_bg_color(fill_, hue_color(hue_, sat_), 0);
    lv_obj_set_width(fill_, std::max(1, bar_w_ * brightness_ / 100));
    const float rad = hue_ * PI / 180.f;
    lv_obj_set_pos(marker_, cx_ + static_cast<int>((radius_ - 4) * std::cos(rad)) - 8,
                           cy_ + static_cast<int>((radius_ - 4) * std::sin(rad)) - 8);
    char pct[24];
    snprintf(pct, sizeof(pct), "%d%%", brightness_);
    ui::set_text(percent_, on_ ? pct : plugin_->text("off"));
  }

  const tessera::Plugin *plugin_;
  std::string entity_;
  int width_=0, height_=0, cx_=0, cy_=0, radius_=0, bar_x_=0, bar_y_=0, bar_w_=0;
  int hue_=40, sat_=100, brightness_=70;
  bool on_=false;
  lv_obj_t *title_{}, *power_{}, *middle_{}, *percent_{}, *marker_{}, *bar_{}, *fill_{}, *hint_{};
};

void TesseraColorWheel::setup() {
  add_tile("wheel", [this]() { return new WheelTile(this); });
}
}  // namespace esphome::tessera_color_wheel
