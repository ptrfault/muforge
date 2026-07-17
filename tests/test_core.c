#include <stdio.h>
#include <string.h>
#include "muforge.h"

#define check(x) do { if (!(x)) { return __LINE__; } } while (0)

typedef int (*test_fn)(void);

typedef struct {
  const char *name;
  test_fn fn;
} test_case;

static int text_width(muf_Font font, const char *str, int len) {
  (void) font;
  if (len < 0) { len = (int) strlen(str); }
  return len * 8;
}

static int text_height(muf_Font font) {
  (void) font;
  return 16;
}

static void init(muf_Context *ctx) {
  muf_init(ctx);
  ctx->text_width = text_width;
  ctx->text_height = text_height;
}

static int test_values(void) {
  muf_Vec2 v = muf_vec2(1, 2);
  muf_Rect r = muf_rect(3, 4, 5, 6);
  muf_Color c = muf_color(7, 8, 9, 10);
  check(v.x == 1 && v.y == 2);
  check(r.x == 3 && r.y == 4 && r.w == 5 && r.h == 6);
  check(c.r == 7 && c.g == 8 && c.b == 9 && c.a == 10);
  return 0;
}

static int test_ids(void) {
  muf_Context ctx;
  muf_Id a, b, c;
  init(&ctx);
  a = muf_get_id(&ctx, "item", 4);
  b = muf_get_id(&ctx, "item", 4);
  muf_push_id(&ctx, "scope", 5);
  c = muf_get_id(&ctx, "item", 4);
  muf_pop_id(&ctx);
  check(a == b);
  check(a != c);
  check(ctx.id_stack.idx == 0);
  return 0;
}

static int test_pool(void) {
  muf_Context ctx;
  muf_PoolItem items[4];
  int idx;
  memset(items, 0, sizeof(items));
  init(&ctx);
  ctx.frame = 1;
  idx = muf_pool_init(&ctx, items, 4, 123);
  check(idx >= 0);
  check(muf_pool_get(&ctx, items, 4, 123) == idx);
  check(items[idx].last_update == 1);
  ctx.frame = 2;
  muf_pool_update(&ctx, items, idx);
  check(items[idx].last_update == 2);
  return 0;
}

static int test_input(void) {
  muf_Context ctx;
  init(&ctx);
  muf_input_mousemove(&ctx, 12, 20);
  muf_input_mousedown(&ctx, 12, 20, MUF_MOUSE_LEFT);
  muf_input_keydown(&ctx, MUF_KEY_CTRL);
  muf_input_scroll(&ctx, 2, -3);
  muf_input_text(&ctx, "abc");
  muf_begin(&ctx);
  check(ctx.mouse_delta.x == 12 && ctx.mouse_delta.y == 20);
  check(ctx.mouse_down == MUF_MOUSE_LEFT);
  check(ctx.mouse_pressed == MUF_MOUSE_LEFT);
  check(ctx.key_down == MUF_KEY_CTRL);
  check(ctx.key_pressed == MUF_KEY_CTRL);
  check(ctx.scroll_delta.x == 2 && ctx.scroll_delta.y == -3);
  check(strcmp(ctx.input_text, "abc") == 0);
  muf_end(&ctx);
  check(ctx.mouse_pressed == 0);
  check(ctx.key_pressed == 0);
  check(ctx.scroll_delta.x == 0 && ctx.scroll_delta.y == 0);
  check(ctx.input_text[0] == '\0');
  muf_input_mouseup(&ctx, 12, 20, MUF_MOUSE_LEFT);
  muf_input_keyup(&ctx, MUF_KEY_CTRL);
  check(ctx.mouse_down == 0);
  check(ctx.key_down == 0);
  return 0;
}

static int begin_test_window(muf_Context *ctx, const char *name, int w, int h) {
  int opt = MUF_OPT_NOFRAME | MUF_OPT_NOTITLE | MUF_OPT_NORESIZE | MUF_OPT_NOSCROLL;
  return muf_begin_window_ex(ctx, name, muf_rect(0, 0, w, h), opt);
}

static int test_layout(void) {
  muf_Context ctx;
  muf_Rect a, b;
  int widths[] = { 40, -1 };
  init(&ctx);
  muf_begin(&ctx);
  check(begin_test_window(&ctx, "layout", 200, 100));
  muf_layout_row(&ctx, 2, widths, 20);
  a = muf_layout_next(&ctx);
  b = muf_layout_next(&ctx);
  check(a.x == 5 && a.y == 5 && a.w == 40 && a.h == 20);
  check(b.x == 49 && b.y == 5 && b.w == 146 && b.h == 20);
  muf_end_window(&ctx);
  muf_end(&ctx);
  return 0;
}

static int test_clip(void) {
  muf_Context ctx;
  init(&ctx);
  muf_begin(&ctx);
  check(begin_test_window(&ctx, "clip", 100, 100));
  check(muf_check_clip(&ctx, muf_rect(10, 10, 20, 20)) == 0);
  check(muf_check_clip(&ctx, muf_rect(-5, 0, 10, 10)) == MUF_CLIP_PART);
  check(muf_check_clip(&ctx, muf_rect(200, 200, 10, 10)) == MUF_CLIP_ALL);
  muf_end_window(&ctx);
  muf_end(&ctx);
  return 0;
}

static int test_commands(void) {
  muf_Context ctx;
  muf_Command *cmd = NULL;
  int rects = 0;
  int texts = 0;
  int icons = 0;
  init(&ctx);
  muf_begin(&ctx);
  check(begin_test_window(&ctx, "commands", 200, 100));
  muf_draw_rect(&ctx, muf_rect(10, 10, 20, 20), muf_color(1, 2, 3, 4));
  muf_draw_text(&ctx, NULL, "abc", 3, muf_vec2(20, 20), muf_color(5, 6, 7, 8));
  muf_draw_icon(&ctx, MUF_ICON_CHECK, muf_rect(30, 30, 10, 10), muf_color(9, 10, 11, 12));
  muf_end_window(&ctx);
  muf_end(&ctx);
  while (muf_next_command(&ctx, &cmd)) {
    if (cmd->type == MUF_COMMAND_RECT) { rects++; }
    if (cmd->type == MUF_COMMAND_TEXT) {
      texts++;
      check(strcmp(cmd->text.str, "abc") == 0);
    }
    if (cmd->type == MUF_COMMAND_ICON) { icons++; }
  }
  check(rects == 1);
  check(texts == 1);
  check(icons == 1);
  return 0;
}

static int button_frame(muf_Context *ctx) {
  int result = 0;
  muf_begin(ctx);
  if (begin_test_window(ctx, "button", 100, 100)) {
    result = muf_button(ctx, "button");
    muf_end_window(ctx);
  }
  muf_end(ctx);
  return result;
}

static int test_button(void) {
  muf_Context ctx;
  int result;
  init(&ctx);
  muf_input_mousemove(&ctx, 10, 10);
  button_frame(&ctx);
  button_frame(&ctx);
  muf_input_mousedown(&ctx, 10, 10, MUF_MOUSE_LEFT);
  result = button_frame(&ctx);
  muf_input_mouseup(&ctx, 10, 10, MUF_MOUSE_LEFT);
  check(result & MUF_RES_SUBMIT);
  return 0;
}

static int run_test(const test_case *test) {
  int line = test->fn();
  if (line) {
    fprintf(stderr, "%s failed at line %d\n", test->name, line);
    return 1;
  }
  printf("%s passed\n", test->name);
  return 0;
}

int main(void) {
  int i;
  int failed = 0;
  test_case tests[] = {
    { "values", test_values },
    { "ids", test_ids },
    { "pool", test_pool },
    { "input", test_input },
    { "layout", test_layout },
    { "clip", test_clip },
    { "commands", test_commands },
    { "button", test_button }
  };
  for (i = 0; i < (int) (sizeof(tests) / sizeof(tests[0])); i++) {
    failed += run_test(&tests[i]);
  }
  return failed ? 1 : 0;
}
