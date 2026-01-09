#include <pebble.h>
#include "pebble-gbc-graphics-advanced-lite/pebble-gbc-graphics-advanced-lite.h"
#include "defines.h"

// UI and stuff
static Window *s_main_window;
static TextLayer *s_time_text_layer;
static GBC_Graphics *s_gbc_graphics;
static AppTimer *s_frame_timer;

// Sprite vars
static int walk_frame = 0;
static uint8_t walk_frame_idx = 1;

static void time_cb() {
  time_t temp = time(NULL);
  struct tm *tick_time = localtime(&temp);
  static char time_buffer[6];
  strftime(time_buffer, sizeof(time_buffer), clock_is_24h_style() ? "%H:%M" : "%I:%M", tick_time);
  text_layer_set_text(s_time_text_layer, time_buffer);
}

static void frame_timer_handle(void* context) {
  // Make everyone take a step
  s_frame_timer = app_timer_register(FRAME_DURATION, frame_timer_handle, NULL); // WARNING: this may add instability if everything else can't finish. If so, move to the end of this function
  walk_frame = (walk_frame + 1) % NUM_WALK_FRAMES;
  walk_frame_idx = WALK_FRAMES[walk_frame];
  for (int i = 0; i < NUM_SPRITES; i++) {
    GBC_Graphics_oam_set_sprite_tile(s_gbc_graphics, i, i * SPRITE_TOTAL_TILES + walk_frame_idx * SPRITE_NUM_TILES);
  }
  // Update the time
  time_cb();
}

static void load_sprites() {
  Layer *window_layer = window_get_root_layer(s_main_window);
  GRect bounds = layer_get_bounds(window_layer);
  uint8_t vram_offset = 0;
  int x, y;
  uint8_t attrs;
  for (int i = 0; i < NUM_SPRITES; i++) {
    // Set up positions
    x = ((i % 4)) * (bounds.size.w / 5) + (bounds.size.w / 10) + SPRITE_PX_WIDTH / 2;
    y = (i / 4) * (SPRITE_HEIGHT * GBC_TILE_HEIGHT + 20) + (bounds.size.h / 5) + SPRITE_PX_HEIGHT / 2;
    vram_offset = i * SPRITE_TOTAL_TILES;
    // Load tilesheet into VRAM 0
    GBC_Graphics_load_entire_tilesheet_into_vram(s_gbc_graphics, RESOURCE_IDS[i], vram_offset, 0);
    // Set sprite <i>
    // First make the attributes
    attrs = GBC_Graphics_attr_make(
      0,     // palette #, although in this version of the library the palettes are tied to sprites, so it should just be 0
      0,     // tiles are in VRAM 0
      false, // don't flip sprite horizontally
      false, // don't flip sprite vertically
      false  // sprite is not hidden
    );
    // Then make the sprite
    GBC_Graphics_oam_set_sprite(s_gbc_graphics, 
      i,                       // sprite #
      x + GBC_SPRITE_OFFSET_X, // x position, make sure to offset by GBC_SPRITE_OFFSET_X! (unless you are rendering partially off-screen)
      y + GBC_SPRITE_OFFSET_Y, // y position, make sure to offset by GBC_SPRITE_OFFSET_Y! (unless you are rendering partially off-screen)
      vram_offset,             // The VRAM position, each sprite has 18 total tiles so we offset by that
      attrs,                   // the attributes we created above
      SPRITE_WIDTH-1,            // width of the sprite (in tiles)
      SPRITE_HEIGHT-1,           // height of the sprite (in tiles)
      0,                       // mosaic x, removed in this version of the library
      0                        // mosaic y, removed in this version of the library
    );
    // Set palette for sprite <i>
    GBC_Graphics_set_sprite_palette_array(s_gbc_graphics, i, TILESHEET_PALETTES[i]);
  }
}

static void main_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);
  window_set_background_color(s_main_window, GColorWhite);

  // GBC Graphics Layer
  uint16_t vram_sizes[] = {TOTAL_TILES * GBC_TILE_NUM_BYTES};
  // Creating like this:
  // * only 1 vram since we have < 256 tiles to load (216)
  // * the size of the vram calculated above
  // * 0 backgrounds (sprites only)
  s_gbc_graphics = GBC_Graphics_ctor(s_main_window, 1, vram_sizes, 0);
  GBC_Graphics_set_screen_bounds(s_gbc_graphics, GBC_SCREEN_BOUNDS_FULL);
  load_sprites();

  // Time text
  s_time_text_layer = text_layer_create(GRect(bounds.origin.x, bounds.origin.y, bounds.size.w, bounds.size.h));
  GFont main_font = fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD);
  text_layer_set_overflow_mode(s_time_text_layer, GTextOverflowModeWordWrap);
  text_layer_set_text_alignment(s_time_text_layer, GTextAlignmentCenter);
  text_layer_set_font(s_time_text_layer, main_font);
  text_layer_set_background_color(s_time_text_layer, GColorClear);
  time_cb();

  // Add to Window
  layer_add_child(window_layer, text_layer_get_layer(s_time_text_layer));

  // and start animating!
  app_timer_register(FRAME_DURATION, frame_timer_handle, NULL); 
}

static void main_window_unload(Window *window) {
  if (s_time_text_layer != NULL)
    text_layer_destroy(s_time_text_layer);
  if (s_gbc_graphics != NULL)
    GBC_Graphics_destroy(s_gbc_graphics);
}

static void init() {
  s_main_window = window_create();

  window_set_window_handlers(s_main_window, (WindowHandlers) {
    .load = main_window_load,
    .unload = main_window_unload
  });

  window_stack_push(s_main_window, true);
}

static void deinit() {
  if (s_main_window != NULL)
    window_destroy(s_main_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
