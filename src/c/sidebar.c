#include <pebble.h>
#include "settings.h"
#include "sidebar.h"
#include "sidebar_widgets.h"

#define V_PADDING_DEFAULT 8
#define V_PADDING_COMPACT 4

static Layer *s_sidebar_layer;
static GRect s_screen_rect;

static void update_sidebar(Layer *l, GContext *ctx);

static GRect sidebar_frame() {
  int x = settings.sidebarOnLeft ? 0 : s_screen_rect.size.w - ACTION_BAR_WIDTH;
  return GRect(x, s_screen_rect.origin.y, ACTION_BAR_WIDTH, s_screen_rect.size.h);
}

void Sidebar_init(Window *window) {
  s_screen_rect = layer_get_bounds(window_get_root_layer(window));

  SidebarWidgets_init();

  s_sidebar_layer = layer_create(sidebar_frame());
  layer_set_update_proc(s_sidebar_layer, update_sidebar);
  layer_add_child(window_get_root_layer(window), s_sidebar_layer);
}

void Sidebar_deinit() {
  layer_destroy(s_sidebar_layer);
  SidebarWidgets_deinit();
}

void Sidebar_redraw() {
  layer_mark_dirty(s_sidebar_layer);
}

void Sidebar_update_layout(GRect unobstructed_bounds) {
  s_screen_rect = unobstructed_bounds;
  layer_set_frame(s_sidebar_layer, sidebar_frame());
  layer_mark_dirty(s_sidebar_layer);
}

void Sidebar_updateTime(struct tm *timeInfo) {
  SidebarWidgets_updateTime(timeInfo);
}

static bool is_auto_battery_shown() {
  if (settings.disableAutobattery || !dynamicSettings.enableAutoBatteryWidget) {
    return false;
  }
  BatteryChargeState charge = battery_state_service_peek();
  return charge.charge_percent <= 10 || charge.is_charging;
}

// Picks the slot that the automatic battery / disconnect icon should take over:
// an empty slot if there is one, then a weather widget (useless while
// disconnected anyway), otherwise the second slot.
static int replaceable_slot() {
  for (int i = 0; i < SIDEBAR_WIDGET_COUNT; i++) {
    if (settings.widgets[i] == EMPTY) return i;
  }
  for (int i = 0; i < SIDEBAR_WIDGET_COUNT; i++) {
    if (settings.widgets[i] == WEATHER_CURRENT || settings.widgets[i] == WEATHER_FORECAST_TODAY) return i;
  }
  return 1;
}

static int total_height(SidebarWidget *w, int count) {
  int h = 0;
  for (int i = 0; i < count; i++) h += w[i].getHeight();
  return h;
}

static void update_sidebar(Layer *l, GContext *ctx) {
  GRect bounds = layer_get_bounds(l);

  // centers the 30px-wide widgets in the wider emery action bar
  SidebarWidgets_xOffset = (ACTION_BAR_WIDTH - 30) / 2;
  SidebarWidgets_updateFonts();

  graphics_context_set_fill_color(ctx, settings.sidebarColor);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);
  graphics_context_set_text_color(ctx, settings.sidebarTextColor);

  // which widget goes in each slot
  SidebarWidgetType types[SIDEBAR_WIDGET_COUNT];
  for (int i = 0; i < SIDEBAR_WIDGET_COUNT; i++) {
    types[i] = settings.widgets[i];
  }

  bool showDisconnect = settings.activateDisconnectIcon && !connection_service_peek_pebble_app_connection();
  if (is_auto_battery_shown()) {
    types[replaceable_slot()] = BATTERY_METER;
  } else if (showDisconnect) {
    types[replaceable_slot()] = BLUETOOTH_DISCONNECT;
  }

  // gather the non-empty widgets
  SidebarWidget widgets[SIDEBAR_WIDGET_COUNT];
  int count = 0;
  SidebarWidgets_useCompactMode = false;
  for (int i = 0; i < SIDEBAR_WIDGET_COUNT; i++) {
    SidebarWidget w = getSidebarWidgetByType(types[i]);
    if (w.getHeight() > 0) widgets[count++] = w;
  }
  if (count == 0) return;

  // shrink to fit: compact widgets, then drop middle widgets, then tighten padding
  int threshold = bounds.size.h - V_PADDING_DEFAULT * 2 - 3;
  int v_padding = V_PADDING_DEFAULT;

  if (total_height(widgets, count) > threshold) {
    SidebarWidgets_useCompactMode = true;
  }
  while (count > 2 && total_height(widgets, count) > threshold) {
    int drop = count / 2;
    for (int i = drop; i < count - 1; i++) widgets[i] = widgets[i + 1];
    count--;
  }
  if (total_height(widgets, count) > threshold) {
    v_padding = V_PADDING_COMPACT;
  }

  if (count == 1) {
    widgets[0].draw(ctx, (bounds.size.h - widgets[0].getHeight()) / 2);
    return;
  }

  // spread the widgets evenly from top to bottom
  int gap = bounds.size.h - v_padding * 2 - total_height(widgets, count);
  if (gap < 0) gap = 0;
  gap /= (count - 1);

  int y = v_padding;
  for (int i = 0; i < count; i++) {
    widgets[i].draw(ctx, y);
    y += widgets[i].getHeight() + gap;
  }
}
