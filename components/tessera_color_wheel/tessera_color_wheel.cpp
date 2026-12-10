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
// Fine overlapping arcs keep the spectrum visually continuous without a bitmap.
constexpr int SECTORS = 180;
constexpr int ARC_OVERLAP_DEGREES = 1;
constexpr int RADIAL_LAYERS = 36;
constexpr uint32_t PREVIEW_INTERVAL_MS = 80;
int clamp_int(int v, int lo, int hi) { return std::max(lo, std::min(v, hi)); }
lv_color_t hue_color(int hue, int saturation = 100, int value = 100) {
  return lv_color_hsv_to_rgb(static_cast<uint16_t>(hue % 360),
                             static_cast<uint8_t>(clamp_int(saturation, 0, 100)),
                             static_cast<uint8_t>(value));
}
}  // namespace

// The colour picker lives in Tessera's full-screen card.
class WheelCard : public tessera::Card {
 public:
  explicit WheelCard(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void open(const tessera::CardContext &c) override {
    entity_ = c.entity ? c.entity : "";
    width_ = c.width;
    height_ = c.height;
    cx_ = width_ / 2;
    cy_ = std::max(95, height_ / 2 - 25);
    radius_ = std::min({(width_ - 34) / 2, (height_ - 112) / 2, 164});
    radius_ = std::max(52, radius_);

    auto *disc_base = lv_obj_create(c.parent);
    lv_obj_set_size(disc_base, radius_ * 2, radius_ * 2);
    lv_obj_set_pos(disc_base, cx_ - radius_, cy_ - radius_);
    lv_obj_set_style_radius(disc_base, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(disc_base, lv_color_white(), 0);
    lv_obj_set_style_border_width(disc_base, 0, 0);
    lv_obj_remove_flag(disc_base, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(disc_base, LV_OBJ_FLAG_SCROLLABLE);

    auto *ring = lv_obj_create(c.parent);
    lv_obj_remove_style_all(ring);
    lv_obj_remove_flag(ring, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(ring, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(ring, radius_ * 2, radius_ * 2);
    lv_obj_set_pos(ring, cx_ - radius_, cy_ - radius_);
    lv_obj_add_event_cb(ring, draw_ring, LV_EVENT_DRAW_MAIN, this);

    percent_ = ui::label(c.parent, Font::BODY_LARGE, theme::INK);
    marker_ = lv_obj_create(c.parent);
    lv_obj_set_size(marker_, 20, 20);
    lv_obj_set_style_radius(marker_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(marker_, lv_color_white(), 0);
    lv_obj_set_style_border_color(marker_, ui::color(theme::MUTED), 0);
    lv_obj_set_style_border_width(marker_, 2, 0);
    lv_obj_remove_flag(marker_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(marker_, LV_OBJ_FLAG_SCROLLABLE);

    // The invisible input area extends above and below the visible track.
    bar_y_ = std::min(height_ - 56, cy_ + radius_ + 26);
    bar_x_ = 36;
    bar_w_ = std::max(30, width_ - 128);
    lv_obj_set_width(percent_, 58);
    lv_obj_set_pos(percent_, bar_x_ + bar_w_ + 3, bar_y_ + 8 - ui::line_height(Font::BODY_LARGE) / 2);
    lv_obj_set_style_text_align(percent_, LV_TEXT_ALIGN_RIGHT, 0);
    bar_ = lv_obj_create(c.parent);
    lv_obj_set_pos(bar_, bar_x_, bar_y_);
    lv_obj_set_size(bar_, bar_w_, 16);
    lv_obj_set_style_radius(bar_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(bar_, ui::color(theme::MUTED), 0);
    lv_obj_set_style_border_width(bar_, 0, 0);
    lv_obj_remove_flag(bar_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(bar_, LV_OBJ_FLAG_SCROLLABLE);

    fill_ = lv_obj_create(c.parent);
    lv_obj_set_pos(fill_, bar_x_, bar_y_);
    lv_obj_set_size(fill_, bar_w_, 16);
    lv_obj_set_style_radius(fill_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(fill_, 0, 0);
    lv_obj_remove_flag(fill_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(fill_, LV_OBJ_FLAG_SCROLLABLE);

    // Raised thumb makes the brightness level clear over both track and fill.
    brightness_thumb_ = lv_obj_create(c.parent);
    lv_obj_set_size(brightness_thumb_, 22, 22);
    lv_obj_set_style_radius(brightness_thumb_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(brightness_thumb_, lv_color_white(), 0);
    lv_obj_set_style_border_color(brightness_thumb_, ui::color(theme::LINE), 0);
    lv_obj_set_style_border_width(brightness_thumb_, 2, 0);
    lv_obj_remove_flag(brightness_thumb_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(brightness_thumb_, LV_OBJ_FLAG_SCROLLABLE);

    hint_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    lv_obj_set_size(hint_, width_, ui::line_height(Font::BODY));
    lv_obj_set_pos(hint_, 0, std::min(height_ - ui::line_height(Font::BODY), bar_y_ + 21));
    lv_obj_set_style_text_align(hint_, LV_TEXT_ALIGN_CENTER, 0);
    ui::set_text(hint_, plugin_->text("hint"));
    // Only the two drawing controls capture drags. Power and page margins use Tessera taps.
    dial_pad_ = touch_pad(c.parent, cx_ - radius_, cy_ - radius_, radius_ * 2, radius_ * 2);
    touch_pad(c.parent, bar_x_, bar_y_ - 8, bar_w_, 32);
    paint();
  }

  void on_state(JsonObjectConst state) override {
    if (control_ != Control::none) return;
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
    ui::set_color(percent_, theme::INK);
    ui::set_color(hint_, theme::MUTED);
    lv_obj_set_style_border_color(marker_, ui::color(theme::MUTED), 0);
    lv_obj_set_style_border_color(brightness_thumb_, ui::color(theme::LINE), 0);
    lv_obj_set_style_bg_color(bar_, ui::color(theme::MUTED), 0);
    paint();
  }

 private:
  static void draw_ring(lv_event_t *event) {
    auto *wheel = static_cast<WheelCard *>(lv_event_get_user_data(event));
    lv_area_t bounds;
    lv_obj_get_coords(lv_event_get_current_target_obj(event), &bounds);
    lv_draw_arc_dsc_t arc;
    lv_draw_arc_dsc_init(&arc);
    arc.center = {bounds.x1 + wheel->radius_, bounds.y1 + wheel->radius_};
    arc.width = std::max(2, (wheel->radius_ - 2) / RADIAL_LAYERS + 1);
    for (int layer = 0; layer < RADIAL_LAYERS; ++layer) {
      const int radius = std::max(1, (wheel->radius_ - 2) * (layer + 1) / RADIAL_LAYERS);
      const int saturation = (layer + 1) * 100 / RADIAL_LAYERS;
      arc.radius = radius;
      for (int i = 0; i < SECTORS; ++i) {
        arc.start_angle = i * 360 / SECTORS;
        arc.end_angle = (i + 1) * 360 / SECTORS + ARC_OVERLAP_DEGREES;
        arc.color = hue_color(i * 360 / SECTORS, saturation);
        lv_draw_arc(lv_event_get_layer(event), &arc);
      }
    }
  }

  enum class Control { none, hue, brightness };
  Control control_ = Control::none;
  lv_obj_t *dial_pad_{};
  uint32_t last_preview_{};
  bool preview_sent_{}, dirty_{};

  lv_obj_t *touch_pad(lv_obj_t *parent, int x, int y, int w, int h) {
    auto *pad = lv_obj_create(parent);
    lv_obj_remove_style_all(pad);
    lv_obj_set_pos(pad, x, y);
    lv_obj_set_size(pad, w, h);
    lv_obj_remove_flag(pad, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(pad, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_add_flag(pad, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(pad, LV_OBJ_FLAG_PRESS_LOCK);
    for (auto code : {LV_EVENT_PRESSING, LV_EVENT_RELEASED, LV_EVENT_PRESS_LOST})
      lv_obj_add_event_cb(pad, touch_event, code, this);
    return pad;
  }

  static void touch_event(lv_event_t *event) {
    auto *wheel = static_cast<WheelCard *>(lv_event_get_user_data(event));
    wheel->touch(event);
  }

  void touch(lv_event_t *event) {
    const auto code = lv_event_get_code(event);
    if (code == LV_EVENT_PRESS_LOST) {
      control_ = Control::none;
      return;
    }
    auto *input = lv_event_get_indev(event);
    if (!input) return;
    auto *pad = lv_event_get_current_target_obj(event);
    lv_area_t bounds;
    lv_obj_get_coords(pad, &bounds);
    lv_point_t point;
    lv_indev_get_point(input, &point);
    const int dx = point.x - bounds.x1 - radius_, dy = point.y - bounds.y1 - radius_;
    const int distance = static_cast<int>(std::hypot(dx, dy));
    const int max_saturation_radius = std::max(1, radius_ - 10);
    if (control_ == Control::none) {
      if (code == LV_EVENT_RELEASED) return;
      if (pad == dial_pad_ && distance > radius_) return;
      control_ = pad != dial_pad_ ? Control::brightness : Control::hue;
      dirty_ = true;
    }
    const int old_hue = hue_, old_sat = sat_, old_brightness = brightness_;
    if (control_ == Control::brightness)
      brightness_ = clamp_int((point.x - bounds.x1) * 100 / std::max(1, bar_w_ - 1), 1, 100);
    else {
      sat_ = clamp_int(distance * 100 / max_saturation_radius, 0, 100);
      if (distance > 4)
        hue_ = (static_cast<int>(std::lround(std::atan2(dy, dx) * 180.f / PI)) + 360) % 360;
    }
    if (!on_ || old_hue != hue_ || old_sat != sat_ || old_brightness != brightness_) {
      on_ = true;
      dirty_ = true;
      paint();
    }
    const uint32_t now = lv_tick_get();
    if (code == LV_EVENT_RELEASED ||
        (dirty_ && (!preview_sent_ || now - last_preview_ >= PREVIEW_INTERVAL_MS))) {
      send_color();
      last_preview_ = now;
      preview_sent_ = true;
      dirty_ = false;
    }
    if (code == LV_EVENT_RELEASED) control_ = Control::none;
  }

  void send_color() {
    // Keep the on-screen preview responsive even when the tile has not yet
    // been linked to a Home Assistant light. There is simply nowhere to send it.
    if (entity_.empty()) return;
    JsonDocument params;
    auto hs = params["hs_color"].to<JsonArray>();
    hs.add(hue_);
    hs.add(sat_);
    params["brightness_pct"] = brightness_;
    tessera::action("light.turn_on", entity_, params);
  }

  void paint() {
    if (!marker_) return;
    lv_obj_set_style_bg_color(fill_, hue_color(hue_, sat_), 0);
    lv_obj_set_width(fill_, std::max(1, bar_w_ * brightness_ / 100));
    lv_obj_set_pos(brightness_thumb_, bar_x_ + (bar_w_ - 1) * brightness_ / 100 - 11, bar_y_ - 3);
    const float rad = hue_ * PI / 180.f;
    const int selected_radius = (radius_ - 10) * sat_ / 100;
    lv_obj_set_pos(marker_, cx_ + static_cast<int>(selected_radius * std::cos(rad)) - 10,
                           cy_ + static_cast<int>(selected_radius * std::sin(rad)) - 10);
    char pct[24];
    snprintf(pct, sizeof(pct), "%d%%", brightness_);
    ui::set_text(percent_, on_ ? pct : plugin_->text("off"));
  }

  const tessera::Plugin *plugin_;
  std::string entity_;
  int width_=0, height_=0, cx_=0, cy_=0, radius_=0, bar_x_=0, bar_y_=0, bar_w_=0;
  int hue_=40, sat_=100, brightness_=70;
  bool on_=false;
  lv_obj_t *percent_{}, *marker_{}, *bar_{}, *fill_{}, *brightness_thumb_{}, *hint_{};
};

// The page tile stays compact: a short tap switches the light, a hold opens the picker card.
class LightTile : public tessera::Tile {
 public:
  explicit LightTile(const tessera::Plugin *plugin) : plugin_(plugin) {}
  ~LightTile() override {
    if (root_) lv_obj_remove_event_cb(root_, hold_event);
  }

  void create(const tessera::TileContext &c) override {
    entity_ = c.entity ? c.entity : "";
    tile_ = c.tile;
    root_ = lv_obj_get_parent(c.parent);
    if (root_) lv_obj_add_event_cb(root_, hold_event, LV_EVENT_LONG_PRESSED, this);

    int side = std::min(c.width, c.height);
    int dot = std::max(16, std::min(34, side / 3));
    icon_ = ui::label(c.parent, Font::ICON_SMALL, theme::MUTED);
    lv_obj_set_size(icon_, dot + 8, dot + 8);
    lv_obj_set_style_text_align(icon_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(icon_, LV_ALIGN_TOP_MID, 0, std::max(3, side / 12));

    name_ = ui::label(c.parent, Font::BODY_LARGE, theme::INK);
    lv_obj_set_width(name_, c.width - 12);
    lv_obj_set_style_text_align(name_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(name_, LV_ALIGN_CENTER, 0, 8);
    ui::set_text(name_, c.name && c.name[0] ? c.name : plugin_->text("tile_name"));

    state_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    lv_obj_set_width(state_, c.width - 12);
    lv_obj_set_style_text_align(state_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(state_, LV_ALIGN_BOTTOM_MID, 0, -std::max(4, side / 12));
    paint();
  }

  void on_state(JsonObjectConst data) override {
    std::string state = data["state"] | "";
    on_ = state == "on";
    JsonArrayConst hs = data["attributes"]["hs_color"].as<JsonArrayConst>();
    if (!hs.isNull() && hs.size() >= 2) {
      hue_ = clamp_int(static_cast<int>(hs[0].as<float>()), 0, 359);
      sat_ = clamp_int(static_cast<int>(hs[1].as<float>()), 0, 100);
    }
    if (data["attributes"]["brightness"].is<int>())
      brightness_ = clamp_int((data["attributes"]["brightness"].as<int>() * 100 + 127) / 255, 1, 100);
    paint();
  }

  void on_theme() override {
    ui::set_color(name_, theme::INK);
    ui::set_color(state_, theme::MUTED);
    paint();
  }

  void on_tap() override {
    if (entity_.empty()) return;
    tessera::action(on_ ? "light.turn_off" : "light.turn_on", entity_);
  }

 private:
  static void hold_event(lv_event_t *event) {
    auto *tile = static_cast<LightTile *>(lv_event_get_user_data(event));
    if (!tile || tile->entity_.empty()) return;
    tessera::open_card(tile->plugin_->plugin_id(), "control", tile->entity_, tile->tile_);
  }

  void paint() {
    if (icon_) {
      ui::set_text(icon_, ui::icon(on_ ? 0xF0335 : 0xF0E4F));
      lv_obj_set_style_text_color(icon_, on_ ? hue_color(hue_, sat_, std::max(55, brightness_))
                                             : ui::color(theme::MUTED), 0);
    }
    if (state_) ui::set_text(state_, plugin_->text(on_ ? "on" : "off"));
  }

  const tessera::Plugin *plugin_;
  std::string entity_;
  int tile_ = -1, hue_ = 40, sat_ = 100, brightness_ = 70;
  bool on_ = false;
  lv_obj_t *root_{}, *icon_{}, *name_{}, *state_{};
};

void TesseraColorWheel::setup() {
  add_tile("wheel", [this]() { return new LightTile(this); });
  add_card("control", [this]() { return new WheelCard(this); }, true);
}
}  // namespace esphome::tessera_color_wheel
