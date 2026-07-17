/*
** Copyright (c) 2024 rxi
**
** Permission is hereby granted, free of charge, to any person obtaining a copy
** of this software and associated documentation files (the "Software"), to
** deal in the Software without restriction, including without limitation the
** rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
** sell copies of the Software, and to permit persons to whom the Software is
** furnished to do so, subject to the following conditions:
**
** The above copyright notice and this permission notice shall be included in
** all copies or substantial portions of the Software.
**
** THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
** IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
** FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
** AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
** LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
** FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
** IN THE SOFTWARE.
*/

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "muforge.h"

#define unused(x) ((void) (x))

#define expect(x) do {                                               \
    if (!(x)) {                                                      \
      fprintf(stderr, "Fatal error: %s:%d: assertion '%s' failed\n", \
        __FILE__, __LINE__, #x);                                     \
      abort();                                                       \
    }                                                                \
  } while (0)

#define push(stk, val) do {                                                 \
    expect((stk).idx < (int) (sizeof((stk).items) / sizeof(*(stk).items))); \
    (stk).items[(stk).idx] = (val);                                         \
    (stk).idx++; /* incremented after incase `val` uses this value */       \
  } while (0)

#define pop(stk) do {      \
    expect((stk).idx > 0); \
    (stk).idx--;           \
  } while (0)


typedef struct {
  char padding;
  muf_Command command;
} muf_CommandAlignment;


static size_t command_alignment(void) {
  return offsetof(muf_CommandAlignment, command);
}


static size_t align_size(size_t size, size_t alignment) {
  size_t remainder = size % alignment;
  return remainder ? size + alignment - remainder : size;
}


static size_t align_command_offset(const muf_Context *ctx, size_t offset) {
  uintptr_t address = (uintptr_t) (ctx->command_list.items + offset);
  size_t alignment = command_alignment();
  size_t remainder = address % alignment;
  return remainder ? offset + alignment - remainder : offset;
}


static char* command_list_begin(muf_Context *ctx) {
  return ctx->command_list.items + align_command_offset(ctx, 0);
}


static muf_Rect unclipped_rect = { 0, 0, 0x1000000, 0x1000000 };

static muf_Style default_style = {
  /* font | size | padding | spacing | indent */
  NULL, { 68, 10 }, 5, 4, 24,
  /* title_height | scrollbar_size | thumb_size */
  24, 12, 8,
  {
    { 230, 230, 230, 255 }, /* MUF_COLOR_TEXT */
    { 25,  25,  25,  255 }, /* MUF_COLOR_BORDER */
    { 50,  50,  50,  255 }, /* MUF_COLOR_WINDOWBG */
    { 25,  25,  25,  255 }, /* MUF_COLOR_TITLEBG */
    { 240, 240, 240, 255 }, /* MUF_COLOR_TITLETEXT */
    { 0,   0,   0,   0   }, /* MUF_COLOR_PANELBG */
    { 75,  75,  75,  255 }, /* MUF_COLOR_BUTTON */
    { 95,  95,  95,  255 }, /* MUF_COLOR_BUTTONHOVER */
    { 115, 115, 115, 255 }, /* MUF_COLOR_BUTTONFOCUS */
    { 30,  30,  30,  255 }, /* MUF_COLOR_BASE */
    { 35,  35,  35,  255 }, /* MUF_COLOR_BASEHOVER */
    { 40,  40,  40,  255 }, /* MUF_COLOR_BASEFOCUS */
    { 43,  43,  43,  255 }, /* MUF_COLOR_SCROLLBASE */
    { 30,  30,  30,  255 }  /* MUF_COLOR_SCROLLTHUMB */
  }
};


muf_Vec2 muf_vec2(int x, int y) {
  muf_Vec2 res;
  res.x = x; res.y = y;
  return res;
}


muf_Rect muf_rect(int x, int y, int w, int h) {
  muf_Rect res;
  res.x = x; res.y = y; res.w = w; res.h = h;
  return res;
}


muf_Color muf_color(int r, int g, int b, int a) {
  muf_Color res;
  res.r = r; res.g = g; res.b = b; res.a = a;
  return res;
}


static muf_Rect expand_rect(muf_Rect rect, int n) {
  return muf_rect(rect.x - n, rect.y - n, rect.w + n * 2, rect.h + n * 2);
}


static muf_Rect intersect_rects(muf_Rect r1, muf_Rect r2) {
  int x1 = muf_max(r1.x, r2.x);
  int y1 = muf_max(r1.y, r2.y);
  int x2 = muf_min(r1.x + r1.w, r2.x + r2.w);
  int y2 = muf_min(r1.y + r1.h, r2.y + r2.h);
  if (x2 < x1) { x2 = x1; }
  if (y2 < y1) { y2 = y1; }
  return muf_rect(x1, y1, x2 - x1, y2 - y1);
}


static int rect_overlaps_vec2(muf_Rect r, muf_Vec2 p) {
  return p.x >= r.x && p.x < r.x + r.w && p.y >= r.y && p.y < r.y + r.h;
}


static void draw_frame(muf_Context *ctx, muf_Rect rect, int colorid) {
  muf_draw_rect(ctx, rect, ctx->style->colors[colorid]);
  if (colorid == MUF_COLOR_SCROLLBASE  ||
      colorid == MUF_COLOR_SCROLLTHUMB ||
      colorid == MUF_COLOR_TITLEBG) { return; }
  /* draw border */
  if (ctx->style->colors[MUF_COLOR_BORDER].a) {
    muf_draw_box(ctx, expand_rect(rect, 1), ctx->style->colors[MUF_COLOR_BORDER]);
  }
}


void muf_init(muf_Context *ctx) {
  memset(ctx, 0, sizeof(*ctx));
  ctx->draw_frame = draw_frame;
  ctx->_style = default_style;
  ctx->style = &ctx->_style;
}


void muf_begin(muf_Context *ctx) {
  expect(ctx->text_width && ctx->text_height);
  ctx->command_list.idx = (int) align_command_offset(ctx, 0);
  ctx->root_list.idx = 0;
  ctx->scroll_target = NULL;
  ctx->hover_root = ctx->next_hover_root;
  ctx->next_hover_root = NULL;
  ctx->mouse_delta.x = ctx->mouse_pos.x - ctx->last_mouse_pos.x;
  ctx->mouse_delta.y = ctx->mouse_pos.y - ctx->last_mouse_pos.y;
  ctx->frame++;
}


static int compare_zindex(const void *a, const void *b) {
  return (*(muf_Container**) a)->zindex - (*(muf_Container**) b)->zindex;
}


void muf_end(muf_Context *ctx) {
  int i, n;
  /* check stacks */
  expect(ctx->container_stack.idx == 0);
  expect(ctx->clip_stack.idx      == 0);
  expect(ctx->id_stack.idx        == 0);
  expect(ctx->layout_stack.idx    == 0);

  /* handle scroll input */
  if (ctx->scroll_target) {
    ctx->scroll_target->scroll.x += ctx->scroll_delta.x;
    ctx->scroll_target->scroll.y += ctx->scroll_delta.y;
  }

  /* unset focus if focus id was not touched this frame */
  if (!ctx->updated_focus) { ctx->focus = 0; }
  ctx->updated_focus = 0;

  /* bring hover root to front if mouse was pressed */
  if (ctx->mouse_pressed && ctx->next_hover_root &&
      ctx->next_hover_root->zindex < ctx->last_zindex &&
      ctx->next_hover_root->zindex >= 0
  ) {
    muf_bring_to_front(ctx, ctx->next_hover_root);
  }

  /* reset input state */
  ctx->key_pressed = 0;
  ctx->input_text[0] = '\0';
  ctx->mouse_pressed = 0;
  ctx->scroll_delta = muf_vec2(0, 0);
  ctx->last_mouse_pos = ctx->mouse_pos;

  /* sort root containers by zindex */
  n = ctx->root_list.idx;
  qsort(ctx->root_list.items, n, sizeof(muf_Container*), compare_zindex);

  /* set root container jump commands */
  for (i = 0; i < n; i++) {
    muf_Container *cnt = ctx->root_list.items[i];
    /* if this is the first container then make the first command jump to it.
    ** otherwise set the previous container's tail to jump to this one */
    if (i == 0) {
      muf_Command *cmd = (muf_Command*) command_list_begin(ctx);
      cmd->jump.dst = (char*) cnt->head + cnt->head->base.size;
    } else {
      muf_Container *prev = ctx->root_list.items[i - 1];
      prev->tail->jump.dst = (char*) cnt->head + cnt->head->base.size;
    }
    /* make the last container's tail jump to the end of command list */
    if (i == n - 1) {
      cnt->tail->jump.dst = ctx->command_list.items + ctx->command_list.idx;
    }
  }
}


void muf_set_focus(muf_Context *ctx, muf_Id id) {
  ctx->focus = id;
  ctx->updated_focus = 1;
}


/* 32bit fnv-1a hash */
#define HASH_INITIAL 2166136261

static void hash(muf_Id *hash, const void *data, int size) {
  const unsigned char *p = data;
  while (size--) {
    *hash = (*hash ^ *p++) * 16777619;
  }
}


muf_Id muf_get_id(muf_Context *ctx, const void *data, int size) {
  int idx = ctx->id_stack.idx;
  muf_Id res = (idx > 0) ? ctx->id_stack.items[idx - 1] : HASH_INITIAL;
  hash(&res, data, size);
  ctx->last_id = res;
  return res;
}


void muf_push_id(muf_Context *ctx, const void *data, int size) {
  push(ctx->id_stack, muf_get_id(ctx, data, size));
}


void muf_pop_id(muf_Context *ctx) {
  pop(ctx->id_stack);
}


void muf_push_clip_rect(muf_Context *ctx, muf_Rect rect) {
  muf_Rect last = muf_get_clip_rect(ctx);
  push(ctx->clip_stack, intersect_rects(rect, last));
}


void muf_pop_clip_rect(muf_Context *ctx) {
  pop(ctx->clip_stack);
}


muf_Rect muf_get_clip_rect(muf_Context *ctx) {
  expect(ctx->clip_stack.idx > 0);
  return ctx->clip_stack.items[ctx->clip_stack.idx - 1];
}


int muf_check_clip(muf_Context *ctx, muf_Rect r) {
  muf_Rect cr = muf_get_clip_rect(ctx);
  if (r.x > cr.x + cr.w || r.x + r.w < cr.x ||
      r.y > cr.y + cr.h || r.y + r.h < cr.y   ) { return MUF_CLIP_ALL; }
  if (r.x >= cr.x && r.x + r.w <= cr.x + cr.w &&
      r.y >= cr.y && r.y + r.h <= cr.y + cr.h ) { return 0; }
  return MUF_CLIP_PART;
}


static void push_layout(muf_Context *ctx, muf_Rect body, muf_Vec2 scroll) {
  muf_Layout layout;
  int width = 0;
  memset(&layout, 0, sizeof(layout));
  layout.body = muf_rect(body.x - scroll.x, body.y - scroll.y, body.w, body.h);
  layout.max = muf_vec2(-0x1000000, -0x1000000);
  push(ctx->layout_stack, layout);
  muf_layout_row(ctx, 1, &width, 0);
}


static muf_Layout* get_layout(muf_Context *ctx) {
  return &ctx->layout_stack.items[ctx->layout_stack.idx - 1];
}


static void pop_container(muf_Context *ctx) {
  muf_Container *cnt = muf_get_current_container(ctx);
  muf_Layout *layout = get_layout(ctx);
  cnt->content_size.x = layout->max.x - layout->body.x;
  cnt->content_size.y = layout->max.y - layout->body.y;
  /* pop container, layout and id */
  pop(ctx->container_stack);
  pop(ctx->layout_stack);
  muf_pop_id(ctx);
}


muf_Container* muf_get_current_container(muf_Context *ctx) {
  expect(ctx->container_stack.idx > 0);
  return ctx->container_stack.items[ ctx->container_stack.idx - 1 ];
}


static muf_Container* get_container(muf_Context *ctx, muf_Id id, int opt) {
  muf_Container *cnt;
  /* try to get existing container from pool */
  int idx = muf_pool_get(ctx, ctx->container_pool, MUF_CONTAINERPOOL_SIZE, id);
  if (idx >= 0) {
    if (ctx->containers[idx].open || ~opt & MUF_OPT_CLOSED) {
      muf_pool_update(ctx, ctx->container_pool, idx);
    }
    return &ctx->containers[idx];
  }
  if (opt & MUF_OPT_CLOSED) { return NULL; }
  /* container not found in pool: init new container */
  idx = muf_pool_init(ctx, ctx->container_pool, MUF_CONTAINERPOOL_SIZE, id);
  cnt = &ctx->containers[idx];
  memset(cnt, 0, sizeof(*cnt));
  cnt->open = 1;
  muf_bring_to_front(ctx, cnt);
  return cnt;
}


muf_Container* muf_get_container(muf_Context *ctx, const char *name) {
  muf_Id id = muf_get_id(ctx, name, strlen(name));
  return get_container(ctx, id, 0);
}


void muf_bring_to_front(muf_Context *ctx, muf_Container *cnt) {
  cnt->zindex = ++ctx->last_zindex;
}


/*============================================================================
** pool
**============================================================================*/

int muf_pool_init(muf_Context *ctx, muf_PoolItem *items, int len, muf_Id id) {
  int i, n = -1, f = ctx->frame;
  for (i = 0; i < len; i++) {
    if (items[i].last_update < f) {
      f = items[i].last_update;
      n = i;
    }
  }
  expect(n > -1);
  items[n].id = id;
  muf_pool_update(ctx, items, n);
  return n;
}


int muf_pool_get(muf_Context *ctx, muf_PoolItem *items, int len, muf_Id id) {
  int i;
  unused(ctx);
  for (i = 0; i < len; i++) {
    if (items[i].id == id) { return i; }
  }
  return -1;
}


void muf_pool_update(muf_Context *ctx, muf_PoolItem *items, int idx) {
  items[idx].last_update = ctx->frame;
}


/*============================================================================
** input handlers
**============================================================================*/

void muf_input_mousemove(muf_Context *ctx, int x, int y) {
  ctx->mouse_pos = muf_vec2(x, y);
}


void muf_input_mousedown(muf_Context *ctx, int x, int y, int btn) {
  muf_input_mousemove(ctx, x, y);
  ctx->mouse_down |= btn;
  ctx->mouse_pressed |= btn;
}


void muf_input_mouseup(muf_Context *ctx, int x, int y, int btn) {
  muf_input_mousemove(ctx, x, y);
  ctx->mouse_down &= ~btn;
}


void muf_input_scroll(muf_Context *ctx, int x, int y) {
  ctx->scroll_delta.x += x;
  ctx->scroll_delta.y += y;
}


void muf_input_keydown(muf_Context *ctx, int key) {
  ctx->key_pressed |= key;
  ctx->key_down |= key;
}


void muf_input_keyup(muf_Context *ctx, int key) {
  ctx->key_down &= ~key;
}


void muf_input_text(muf_Context *ctx, const char *text) {
  int len = strlen(ctx->input_text);
  int size = strlen(text) + 1;
  expect(len + size <= (int) sizeof(ctx->input_text));
  memcpy(ctx->input_text + len, text, size);
}


/*============================================================================
** commandlist
**============================================================================*/

muf_Command* muf_push_command(muf_Context *ctx, int type, int size) {
  size_t idx = (size_t) ctx->command_list.idx;
  size_t capacity = sizeof(ctx->command_list.items);
  size_t command_size;
  muf_Command *cmd;

  expect(size >= (int) sizeof(muf_BaseCommand));
  expect(idx <= capacity);

  command_size = align_size((size_t) size, command_alignment());
  expect(command_size <= capacity - idx);

  cmd = (muf_Command*) (ctx->command_list.items + idx);
  cmd->base.type = type;
  cmd->base.size = (int) command_size;
  ctx->command_list.idx += (int) command_size;
  return cmd;
}


int muf_next_command(muf_Context *ctx, muf_Command **cmd) {
  if (*cmd) {
    *cmd = (muf_Command*) (((char*) *cmd) + (*cmd)->base.size);
  } else {
    *cmd = (muf_Command*) command_list_begin(ctx);
  }
  while ((char*) *cmd != ctx->command_list.items + ctx->command_list.idx) {
    if ((*cmd)->type != MUF_COMMAND_JUMP) { return 1; }
    *cmd = (*cmd)->jump.dst;
  }
  return 0;
}


static muf_Command* push_jump(muf_Context *ctx, muf_Command *dst) {
  muf_Command *cmd;
  cmd = muf_push_command(ctx, MUF_COMMAND_JUMP, sizeof(muf_JumpCommand));
  cmd->jump.dst = dst;
  return cmd;
}


void muf_set_clip(muf_Context *ctx, muf_Rect rect) {
  muf_Command *cmd;
  cmd = muf_push_command(ctx, MUF_COMMAND_CLIP, sizeof(muf_ClipCommand));
  cmd->clip.rect = rect;
}


void muf_draw_rect(muf_Context *ctx, muf_Rect rect, muf_Color color) {
  muf_Command *cmd;
  rect = intersect_rects(rect, muf_get_clip_rect(ctx));
  if (rect.w > 0 && rect.h > 0) {
    cmd = muf_push_command(ctx, MUF_COMMAND_RECT, sizeof(muf_RectCommand));
    cmd->rect.rect = rect;
    cmd->rect.color = color;
  }
}


void muf_draw_box(muf_Context *ctx, muf_Rect rect, muf_Color color) {
  muf_draw_rect(ctx, muf_rect(rect.x + 1, rect.y, rect.w - 2, 1), color);
  muf_draw_rect(ctx, muf_rect(rect.x + 1, rect.y + rect.h - 1, rect.w - 2, 1), color);
  muf_draw_rect(ctx, muf_rect(rect.x, rect.y, 1, rect.h), color);
  muf_draw_rect(ctx, muf_rect(rect.x + rect.w - 1, rect.y, 1, rect.h), color);
}


void muf_draw_text(muf_Context *ctx, muf_Font font, const char *str, int len,
  muf_Vec2 pos, muf_Color color)
{
  muf_Command *cmd;
  muf_Rect rect = muf_rect(
    pos.x, pos.y, ctx->text_width(font, str, len), ctx->text_height(font));
  int clipped = muf_check_clip(ctx, rect);
  if (clipped == MUF_CLIP_ALL ) { return; }
  if (clipped == MUF_CLIP_PART) { muf_set_clip(ctx, muf_get_clip_rect(ctx)); }
  /* add command */
  if (len < 0) { len = strlen(str); }
  cmd = muf_push_command(
    ctx,
    MUF_COMMAND_TEXT,
    (int) (offsetof(muf_TextCommand, str) + (size_t) len + 1)
  );
  memcpy(cmd->text.str, str, len);
  cmd->text.str[len] = '\0';
  cmd->text.pos = pos;
  cmd->text.color = color;
  cmd->text.font = font;
  /* reset clipping if it was set */
  if (clipped) { muf_set_clip(ctx, unclipped_rect); }
}


void muf_draw_icon(muf_Context *ctx, int id, muf_Rect rect, muf_Color color) {
  muf_Command *cmd;
  /* do clip command if the rect isn't fully contained within the cliprect */
  int clipped = muf_check_clip(ctx, rect);
  if (clipped == MUF_CLIP_ALL ) { return; }
  if (clipped == MUF_CLIP_PART) { muf_set_clip(ctx, muf_get_clip_rect(ctx)); }
  /* do icon command */
  cmd = muf_push_command(ctx, MUF_COMMAND_ICON, sizeof(muf_IconCommand));
  cmd->icon.id = id;
  cmd->icon.rect = rect;
  cmd->icon.color = color;
  /* reset clipping if it was set */
  if (clipped) { muf_set_clip(ctx, unclipped_rect); }
}


/*============================================================================
** layout
**============================================================================*/

enum { RELATIVE = 1, ABSOLUTE = 2 };


void muf_layout_begin_column(muf_Context *ctx) {
  push_layout(ctx, muf_layout_next(ctx), muf_vec2(0, 0));
}


void muf_layout_end_column(muf_Context *ctx) {
  muf_Layout *a, *b;
  b = get_layout(ctx);
  pop(ctx->layout_stack);
  /* inherit position/next_row/max from child layout if they are greater */
  a = get_layout(ctx);
  a->position.x = muf_max(a->position.x, b->position.x + b->body.x - a->body.x);
  a->next_row = muf_max(a->next_row, b->next_row + b->body.y - a->body.y);
  a->max.x = muf_max(a->max.x, b->max.x);
  a->max.y = muf_max(a->max.y, b->max.y);
}


void muf_layout_row(muf_Context *ctx, int items, const int *widths, int height) {
  muf_Layout *layout = get_layout(ctx);
  if (widths) {
    expect(items <= MUF_MAX_WIDTHS);
    memcpy(layout->widths, widths, items * sizeof(widths[0]));
  }
  layout->items = items;
  layout->position = muf_vec2(layout->indent, layout->next_row);
  layout->size.y = height;
  layout->item_index = 0;
}


void muf_layout_width(muf_Context *ctx, int width) {
  get_layout(ctx)->size.x = width;
}


void muf_layout_height(muf_Context *ctx, int height) {
  get_layout(ctx)->size.y = height;
}


void muf_layout_set_next(muf_Context *ctx, muf_Rect r, int relative) {
  muf_Layout *layout = get_layout(ctx);
  layout->next = r;
  layout->next_type = relative ? RELATIVE : ABSOLUTE;
}


muf_Rect muf_layout_next(muf_Context *ctx) {
  muf_Layout *layout = get_layout(ctx);
  muf_Style *style = ctx->style;
  muf_Rect res;

  if (layout->next_type) {
    /* handle rect set by `muf_layout_set_next` */
    int type = layout->next_type;
    layout->next_type = 0;
    res = layout->next;
    if (type == ABSOLUTE) { return (ctx->last_rect = res); }

  } else {
    /* handle next row */
    if (layout->item_index == layout->items) {
      muf_layout_row(ctx, layout->items, NULL, layout->size.y);
    }

    /* position */
    res.x = layout->position.x;
    res.y = layout->position.y;

    /* size */
    res.w = layout->items > 0 ? layout->widths[layout->item_index] : layout->size.x;
    res.h = layout->size.y;
    if (res.w == 0) { res.w = style->size.x + style->padding * 2; }
    if (res.h == 0) { res.h = style->size.y + style->padding * 2; }
    if (res.w <  0) { res.w += layout->body.w - res.x + 1; }
    if (res.h <  0) { res.h += layout->body.h - res.y + 1; }

    layout->item_index++;
  }

  /* update position */
  layout->position.x += res.w + style->spacing;
  layout->next_row = muf_max(layout->next_row, res.y + res.h + style->spacing);

  /* apply body offset */
  res.x += layout->body.x;
  res.y += layout->body.y;

  /* update max position */
  layout->max.x = muf_max(layout->max.x, res.x + res.w);
  layout->max.y = muf_max(layout->max.y, res.y + res.h);

  return (ctx->last_rect = res);
}


/*============================================================================
** controls
**============================================================================*/

static int in_hover_root(muf_Context *ctx) {
  int i = ctx->container_stack.idx;
  while (i--) {
    if (ctx->container_stack.items[i] == ctx->hover_root) { return 1; }
    /* only root containers have their `head` field set; stop searching if we've
    ** reached the current root container */
    if (ctx->container_stack.items[i]->head) { break; }
  }
  return 0;
}


void muf_draw_control_frame(muf_Context *ctx, muf_Id id, muf_Rect rect,
  int colorid, int opt)
{
  if (opt & MUF_OPT_NOFRAME) { return; }
  colorid += (ctx->focus == id) ? 2 : (ctx->hover == id) ? 1 : 0;
  ctx->draw_frame(ctx, rect, colorid);
}


void muf_draw_control_text(muf_Context *ctx, const char *str, muf_Rect rect,
  int colorid, int opt)
{
  muf_Vec2 pos;
  muf_Font font = ctx->style->font;
  int tw = ctx->text_width(font, str, -1);
  muf_push_clip_rect(ctx, rect);
  pos.y = rect.y + (rect.h - ctx->text_height(font)) / 2;
  if (opt & MUF_OPT_ALIGNCENTER) {
    pos.x = rect.x + (rect.w - tw) / 2;
  } else if (opt & MUF_OPT_ALIGNRIGHT) {
    pos.x = rect.x + rect.w - tw - ctx->style->padding;
  } else {
    pos.x = rect.x + ctx->style->padding;
  }
  muf_draw_text(ctx, font, str, -1, pos, ctx->style->colors[colorid]);
  muf_pop_clip_rect(ctx);
}


int muf_mouse_over(muf_Context *ctx, muf_Rect rect) {
  return rect_overlaps_vec2(rect, ctx->mouse_pos) &&
    rect_overlaps_vec2(muf_get_clip_rect(ctx), ctx->mouse_pos) &&
    in_hover_root(ctx);
}


void muf_update_control(muf_Context *ctx, muf_Id id, muf_Rect rect, int opt) {
  int mouseover = muf_mouse_over(ctx, rect);

  if (ctx->focus == id) { ctx->updated_focus = 1; }
  if (opt & MUF_OPT_NOINTERACT) { return; }
  if (mouseover && !ctx->mouse_down) { ctx->hover = id; }

  if (ctx->focus == id) {
    if (ctx->mouse_pressed && !mouseover) { muf_set_focus(ctx, 0); }
    if (!ctx->mouse_down && ~opt & MUF_OPT_HOLDFOCUS) { muf_set_focus(ctx, 0); }
  }

  if (ctx->hover == id) {
    if (ctx->mouse_pressed) {
      muf_set_focus(ctx, id);
    } else if (!mouseover) {
      ctx->hover = 0;
    }
  }
}


void muf_text(muf_Context *ctx, const char *text) {
  const char *start, *end, *p = text;
  int width = -1;
  muf_Font font = ctx->style->font;
  muf_Color color = ctx->style->colors[MUF_COLOR_TEXT];
  muf_layout_begin_column(ctx);
  muf_layout_row(ctx, 1, &width, ctx->text_height(font));
  do {
    muf_Rect r = muf_layout_next(ctx);
    int w = 0;
    start = end = p;
    do {
      const char* word = p;
      while (*p && *p != ' ' && *p != '\n') { p++; }
      w += ctx->text_width(font, word, p - word);
      if (w > r.w && end != start) { break; }
      w += ctx->text_width(font, p, 1);
      end = p++;
    } while (*end && *end != '\n');
    muf_draw_text(ctx, font, start, end - start, muf_vec2(r.x, r.y), color);
    p = end + 1;
  } while (*end);
  muf_layout_end_column(ctx);
}


void muf_label(muf_Context *ctx, const char *text) {
  muf_draw_control_text(ctx, text, muf_layout_next(ctx), MUF_COLOR_TEXT, 0);
}


int muf_button_ex(muf_Context *ctx, const char *label, int icon, int opt) {
  int res = 0;
  muf_Id id = label ? muf_get_id(ctx, label, strlen(label))
                   : muf_get_id(ctx, &icon, sizeof(icon));
  muf_Rect r = muf_layout_next(ctx);
  muf_update_control(ctx, id, r, opt);
  /* handle click */
  if (ctx->mouse_pressed == MUF_MOUSE_LEFT && ctx->focus == id) {
    res |= MUF_RES_SUBMIT;
  }
  /* draw */
  muf_draw_control_frame(ctx, id, r, MUF_COLOR_BUTTON, opt);
  if (label) { muf_draw_control_text(ctx, label, r, MUF_COLOR_TEXT, opt); }
  if (icon) { muf_draw_icon(ctx, icon, r, ctx->style->colors[MUF_COLOR_TEXT]); }
  return res;
}


int muf_checkbox(muf_Context *ctx, const char *label, int *state) {
  int res = 0;
  muf_Id id = muf_get_id(ctx, &state, sizeof(state));
  muf_Rect r = muf_layout_next(ctx);
  muf_Rect box = muf_rect(r.x, r.y, r.h, r.h);
  muf_update_control(ctx, id, r, 0);
  /* handle click */
  if (ctx->mouse_pressed == MUF_MOUSE_LEFT && ctx->focus == id) {
    res |= MUF_RES_CHANGE;
    *state = !*state;
  }
  /* draw */
  muf_draw_control_frame(ctx, id, box, MUF_COLOR_BASE, 0);
  if (*state) {
    muf_draw_icon(ctx, MUF_ICON_CHECK, box, ctx->style->colors[MUF_COLOR_TEXT]);
  }
  r = muf_rect(r.x + box.w, r.y, r.w - box.w, r.h);
  muf_draw_control_text(ctx, label, r, MUF_COLOR_TEXT, 0);
  return res;
}


int muf_textbox_raw(muf_Context *ctx, char *buf, int bufsz, muf_Id id, muf_Rect r,
  int opt)
{
  int res = 0;
  muf_update_control(ctx, id, r, opt | MUF_OPT_HOLDFOCUS);

  if (ctx->focus == id) {
    /* handle text input */
    int len = strlen(buf);
    int n = muf_min(bufsz - len - 1, (int) strlen(ctx->input_text));
    if (n > 0) {
      memcpy(buf + len, ctx->input_text, n);
      len += n;
      buf[len] = '\0';
      res |= MUF_RES_CHANGE;
    }
    /* handle backspace */
    if (ctx->key_pressed & MUF_KEY_BACKSPACE && len > 0) {
      /* skip utf-8 continuation bytes */
      while ((buf[--len] & 0xc0) == 0x80 && len > 0);
      buf[len] = '\0';
      res |= MUF_RES_CHANGE;
    }
    /* handle return */
    if (ctx->key_pressed & MUF_KEY_RETURN) {
      muf_set_focus(ctx, 0);
      res |= MUF_RES_SUBMIT;
    }
  }

  /* draw */
  muf_draw_control_frame(ctx, id, r, MUF_COLOR_BASE, opt);
  if (ctx->focus == id) {
    muf_Color color = ctx->style->colors[MUF_COLOR_TEXT];
    muf_Font font = ctx->style->font;
    int textw = ctx->text_width(font, buf, -1);
    int texth = ctx->text_height(font);
    int ofx = r.w - ctx->style->padding - textw - 1;
    int textx = r.x + muf_min(ofx, ctx->style->padding);
    int texty = r.y + (r.h - texth) / 2;
    muf_push_clip_rect(ctx, r);
    muf_draw_text(ctx, font, buf, -1, muf_vec2(textx, texty), color);
    muf_draw_rect(ctx, muf_rect(textx + textw, texty, 1, texth), color);
    muf_pop_clip_rect(ctx);
  } else {
    muf_draw_control_text(ctx, buf, r, MUF_COLOR_TEXT, opt);
  }

  return res;
}


static int number_textbox(muf_Context *ctx, muf_Real *value, muf_Rect r, muf_Id id) {
  if (ctx->mouse_pressed == MUF_MOUSE_LEFT && ctx->key_down & MUF_KEY_SHIFT &&
      ctx->hover == id
  ) {
    ctx->number_edit = id;
    sprintf(ctx->number_edit_buf, MUF_REAL_FMT, *value);
  }
  if (ctx->number_edit == id) {
    int res = muf_textbox_raw(
      ctx, ctx->number_edit_buf, sizeof(ctx->number_edit_buf), id, r, 0);
    if (res & MUF_RES_SUBMIT || ctx->focus != id) {
      *value = strtod(ctx->number_edit_buf, NULL);
      ctx->number_edit = 0;
    } else {
      return 1;
    }
  }
  return 0;
}


int muf_textbox_ex(muf_Context *ctx, char *buf, int bufsz, int opt) {
  muf_Id id = muf_get_id(ctx, &buf, sizeof(buf));
  muf_Rect r = muf_layout_next(ctx);
  return muf_textbox_raw(ctx, buf, bufsz, id, r, opt);
}


int muf_slider_ex(muf_Context *ctx, muf_Real *value, muf_Real low, muf_Real high,
  muf_Real step, const char *fmt, int opt)
{
  char buf[MUF_MAX_FMT + 1];
  muf_Rect thumb;
  int x, w, res = 0;
  muf_Real last = *value, v = last;
  muf_Id id = muf_get_id(ctx, &value, sizeof(value));
  muf_Rect base = muf_layout_next(ctx);

  /* handle text input mode */
  if (number_textbox(ctx, &v, base, id)) { return res; }

  /* handle normal mode */
  muf_update_control(ctx, id, base, opt);

  /* handle input */
  if (ctx->focus == id &&
      (ctx->mouse_down | ctx->mouse_pressed) == MUF_MOUSE_LEFT)
  {
    v = low + (ctx->mouse_pos.x - base.x) * (high - low) / base.w;
    if (step) { v = ((long long)((v + step / 2) / step)) * step; }
  }
  /* clamp and store value, update res */
  *value = v = muf_clamp(v, low, high);
  if (last != v) { res |= MUF_RES_CHANGE; }

  /* draw base */
  muf_draw_control_frame(ctx, id, base, MUF_COLOR_BASE, opt);
  /* draw thumb */
  w = ctx->style->thumb_size;
  x = (v - low) * (base.w - w) / (high - low);
  thumb = muf_rect(base.x + x, base.y, w, base.h);
  muf_draw_control_frame(ctx, id, thumb, MUF_COLOR_BUTTON, opt);
  /* draw text  */
  sprintf(buf, fmt, v);
  muf_draw_control_text(ctx, buf, base, MUF_COLOR_TEXT, opt);

  return res;
}


int muf_number_ex(muf_Context *ctx, muf_Real *value, muf_Real step,
  const char *fmt, int opt)
{
  char buf[MUF_MAX_FMT + 1];
  int res = 0;
  muf_Id id = muf_get_id(ctx, &value, sizeof(value));
  muf_Rect base = muf_layout_next(ctx);
  muf_Real last = *value;

  /* handle text input mode */
  if (number_textbox(ctx, value, base, id)) { return res; }

  /* handle normal mode */
  muf_update_control(ctx, id, base, opt);

  /* handle input */
  if (ctx->focus == id && ctx->mouse_down == MUF_MOUSE_LEFT) {
    *value += ctx->mouse_delta.x * step;
  }
  /* set flag if value changed */
  if (*value != last) { res |= MUF_RES_CHANGE; }

  /* draw base */
  muf_draw_control_frame(ctx, id, base, MUF_COLOR_BASE, opt);
  /* draw text  */
  sprintf(buf, fmt, *value);
  muf_draw_control_text(ctx, buf, base, MUF_COLOR_TEXT, opt);

  return res;
}


static int header(muf_Context *ctx, const char *label, int istreenode, int opt) {
  muf_Rect r;
  int active, expanded;
  muf_Id id = muf_get_id(ctx, label, strlen(label));
  int idx = muf_pool_get(ctx, ctx->treenode_pool, MUF_TREENODEPOOL_SIZE, id);
  int width = -1;
  muf_layout_row(ctx, 1, &width, 0);

  active = (idx >= 0);
  expanded = (opt & MUF_OPT_EXPANDED) ? !active : active;
  r = muf_layout_next(ctx);
  muf_update_control(ctx, id, r, 0);

  /* handle click */
  active ^= (ctx->mouse_pressed == MUF_MOUSE_LEFT && ctx->focus == id);

  /* update pool ref */
  if (idx >= 0) {
    if (active) { muf_pool_update(ctx, ctx->treenode_pool, idx); }
           else { memset(&ctx->treenode_pool[idx], 0, sizeof(muf_PoolItem)); }
  } else if (active) {
    muf_pool_init(ctx, ctx->treenode_pool, MUF_TREENODEPOOL_SIZE, id);
  }

  /* draw */
  if (istreenode) {
    if (ctx->hover == id) { ctx->draw_frame(ctx, r, MUF_COLOR_BUTTONHOVER); }
  } else {
    muf_draw_control_frame(ctx, id, r, MUF_COLOR_BUTTON, 0);
  }
  muf_draw_icon(
    ctx, expanded ? MUF_ICON_EXPANDED : MUF_ICON_COLLAPSED,
    muf_rect(r.x, r.y, r.h, r.h), ctx->style->colors[MUF_COLOR_TEXT]);
  r.x += r.h - ctx->style->padding;
  r.w -= r.h - ctx->style->padding;
  muf_draw_control_text(ctx, label, r, MUF_COLOR_TEXT, 0);

  return expanded ? MUF_RES_ACTIVE : 0;
}


int muf_header_ex(muf_Context *ctx, const char *label, int opt) {
  return header(ctx, label, 0, opt);
}


int muf_begin_treenode_ex(muf_Context *ctx, const char *label, int opt) {
  int res = header(ctx, label, 1, opt);
  if (res & MUF_RES_ACTIVE) {
    get_layout(ctx)->indent += ctx->style->indent;
    push(ctx->id_stack, ctx->last_id);
  }
  return res;
}


void muf_end_treenode(muf_Context *ctx) {
  get_layout(ctx)->indent -= ctx->style->indent;
  muf_pop_id(ctx);
}


#define scrollbar(ctx, cnt, b, cs, x, y, w, h)                              \
  do {                                                                      \
    /* only add scrollbar if content size is larger than body */            \
    int maxscroll = cs.y - b->h;                                            \
                                                                            \
    if (maxscroll > 0 && b->h > 0) {                                        \
      muf_Rect base, thumb;                                                  \
      muf_Id id = muf_get_id(ctx, "!scrollbar" #y, 11);                       \
                                                                            \
      /* get sizing / positioning */                                        \
      base = *b;                                                            \
      base.x = b->x + b->w;                                                 \
      base.w = ctx->style->scrollbar_size;                                  \
                                                                            \
      /* handle input */                                                    \
      muf_update_control(ctx, id, base, 0);                                  \
      if (ctx->focus == id && ctx->mouse_down == MUF_MOUSE_LEFT) {           \
        cnt->scroll.y += ctx->mouse_delta.y * cs.y / base.h;                \
      }                                                                     \
      /* clamp scroll to limits */                                          \
      cnt->scroll.y = muf_clamp(cnt->scroll.y, 0, maxscroll);                \
                                                                            \
      /* draw base and thumb */                                             \
      ctx->draw_frame(ctx, base, MUF_COLOR_SCROLLBASE);                      \
      thumb = base;                                                         \
      thumb.h = muf_max(ctx->style->thumb_size, base.h * b->h / cs.y);       \
      thumb.y += cnt->scroll.y * (base.h - thumb.h) / maxscroll;            \
      ctx->draw_frame(ctx, thumb, MUF_COLOR_SCROLLTHUMB);                    \
                                                                            \
      /* set this as the scroll_target (will get scrolled on mousewheel) */ \
      /* if the mouse is over it */                                         \
      if (muf_mouse_over(ctx, *b)) { ctx->scroll_target = cnt; }             \
    } else {                                                                \
      cnt->scroll.y = 0;                                                    \
    }                                                                       \
  } while (0)


static void scrollbars(muf_Context *ctx, muf_Container *cnt, muf_Rect *body) {
  int sz = ctx->style->scrollbar_size;
  muf_Vec2 cs = cnt->content_size;
  cs.x += ctx->style->padding * 2;
  cs.y += ctx->style->padding * 2;
  muf_push_clip_rect(ctx, *body);
  /* resize body to make room for scrollbars */
  if (cs.y > cnt->body.h) { body->w -= sz; }
  if (cs.x > cnt->body.w) { body->h -= sz; }
  /* to create a horizontal or vertical scrollbar almost-identical code is
  ** used; only the references to `x|y` `w|h` need to be switched */
  scrollbar(ctx, cnt, body, cs, x, y, w, h);
  scrollbar(ctx, cnt, body, cs, y, x, h, w);
  muf_pop_clip_rect(ctx);
}


static void push_container_body(
  muf_Context *ctx, muf_Container *cnt, muf_Rect body, int opt
) {
  if (~opt & MUF_OPT_NOSCROLL) { scrollbars(ctx, cnt, &body); }
  push_layout(ctx, expand_rect(body, -ctx->style->padding), cnt->scroll);
  cnt->body = body;
}


static void begin_root_container(muf_Context *ctx, muf_Container *cnt) {
  push(ctx->container_stack, cnt);
  /* push container to roots list and push head command */
  push(ctx->root_list, cnt);
  cnt->head = push_jump(ctx, NULL);
  /* set as hover root if the mouse is overlapping this container and it has a
  ** higher zindex than the current hover root */
  if (rect_overlaps_vec2(cnt->rect, ctx->mouse_pos) &&
      (!ctx->next_hover_root || cnt->zindex > ctx->next_hover_root->zindex)
  ) {
    ctx->next_hover_root = cnt;
  }
  /* clipping is reset here in case a root-container is made within
  ** another root-containers's begin/end block; this prevents the inner
  ** root-container being clipped to the outer */
  push(ctx->clip_stack, unclipped_rect);
}


static void end_root_container(muf_Context *ctx) {
  /* push tail 'goto' jump command and set head 'skip' command. the final steps
  ** on initing these are done in muf_end() */
  muf_Container *cnt = muf_get_current_container(ctx);
  cnt->tail = push_jump(ctx, NULL);
  cnt->head->jump.dst = ctx->command_list.items + ctx->command_list.idx;
  /* pop base clip rect and container */
  muf_pop_clip_rect(ctx);
  pop_container(ctx);
}


int muf_begin_window_ex(muf_Context *ctx, const char *title, muf_Rect rect, int opt) {
  muf_Rect body;
  muf_Id id = muf_get_id(ctx, title, strlen(title));
  muf_Container *cnt = get_container(ctx, id, opt);
  if (!cnt || !cnt->open) { return 0; }
  push(ctx->id_stack, id);

  if (cnt->rect.w == 0) { cnt->rect = rect; }
  begin_root_container(ctx, cnt);
  rect = body = cnt->rect;

  /* draw frame */
  if (~opt & MUF_OPT_NOFRAME) {
    ctx->draw_frame(ctx, rect, MUF_COLOR_WINDOWBG);
  }

  /* do title bar */
  if (~opt & MUF_OPT_NOTITLE) {
    muf_Rect tr = rect;
    tr.h = ctx->style->title_height;
    ctx->draw_frame(ctx, tr, MUF_COLOR_TITLEBG);

    /* do title text */
    if (~opt & MUF_OPT_NOTITLE) {
      muf_Id id = muf_get_id(ctx, "!title", 6);
      muf_update_control(ctx, id, tr, opt);
      muf_draw_control_text(ctx, title, tr, MUF_COLOR_TITLETEXT, opt);
      if (id == ctx->focus && ctx->mouse_down == MUF_MOUSE_LEFT) {
        cnt->rect.x += ctx->mouse_delta.x;
        cnt->rect.y += ctx->mouse_delta.y;
      }
      body.y += tr.h;
      body.h -= tr.h;
    }

    /* do `close` button */
    if (~opt & MUF_OPT_NOCLOSE) {
      muf_Id id = muf_get_id(ctx, "!close", 6);
      muf_Rect r = muf_rect(tr.x + tr.w - tr.h, tr.y, tr.h, tr.h);
      tr.w -= r.w;
      muf_draw_icon(ctx, MUF_ICON_CLOSE, r, ctx->style->colors[MUF_COLOR_TITLETEXT]);
      muf_update_control(ctx, id, r, opt);
      if (ctx->mouse_pressed == MUF_MOUSE_LEFT && id == ctx->focus) {
        cnt->open = 0;
      }
    }
  }

  push_container_body(ctx, cnt, body, opt);

  /* do `resize` handle */
  if (~opt & MUF_OPT_NORESIZE) {
    int sz = ctx->style->title_height;
    muf_Id id = muf_get_id(ctx, "!resize", 7);
    muf_Rect r = muf_rect(rect.x + rect.w - sz, rect.y + rect.h - sz, sz, sz);
    muf_update_control(ctx, id, r, opt);
    if (id == ctx->focus && ctx->mouse_down == MUF_MOUSE_LEFT) {
      cnt->rect.w = muf_max(96, cnt->rect.w + ctx->mouse_delta.x);
      cnt->rect.h = muf_max(64, cnt->rect.h + ctx->mouse_delta.y);
    }
  }

  /* resize to content size */
  if (opt & MUF_OPT_AUTOSIZE) {
    muf_Rect r = get_layout(ctx)->body;
    cnt->rect.w = cnt->content_size.x + (cnt->rect.w - r.w);
    cnt->rect.h = cnt->content_size.y + (cnt->rect.h - r.h);
  }

  /* close if this is a popup window and elsewhere was clicked */
  if (opt & MUF_OPT_POPUP && ctx->mouse_pressed && ctx->hover_root != cnt) {
    cnt->open = 0;
  }

  muf_push_clip_rect(ctx, cnt->body);
  return MUF_RES_ACTIVE;
}


void muf_end_window(muf_Context *ctx) {
  muf_pop_clip_rect(ctx);
  end_root_container(ctx);
}


void muf_open_popup(muf_Context *ctx, const char *name) {
  muf_Container *cnt = muf_get_container(ctx, name);
  /* set as hover root so popup isn't closed in begin_window_ex()  */
  ctx->hover_root = ctx->next_hover_root = cnt;
  /* position at mouse cursor, open and bring-to-front */
  cnt->rect = muf_rect(ctx->mouse_pos.x, ctx->mouse_pos.y, 1, 1);
  cnt->open = 1;
  muf_bring_to_front(ctx, cnt);
}


int muf_begin_popup(muf_Context *ctx, const char *name) {
  int opt = MUF_OPT_POPUP | MUF_OPT_AUTOSIZE | MUF_OPT_NORESIZE |
            MUF_OPT_NOSCROLL | MUF_OPT_NOTITLE | MUF_OPT_CLOSED;
  return muf_begin_window_ex(ctx, name, muf_rect(0, 0, 0, 0), opt);
}


void muf_end_popup(muf_Context *ctx) {
  muf_end_window(ctx);
}


void muf_begin_panel_ex(muf_Context *ctx, const char *name, int opt) {
  muf_Container *cnt;
  muf_push_id(ctx, name, strlen(name));
  cnt = get_container(ctx, ctx->last_id, opt);
  cnt->rect = muf_layout_next(ctx);
  if (~opt & MUF_OPT_NOFRAME) {
    ctx->draw_frame(ctx, cnt->rect, MUF_COLOR_PANELBG);
  }
  push(ctx->container_stack, cnt);
  push_container_body(ctx, cnt, cnt->rect, opt);
  muf_push_clip_rect(ctx, cnt->body);
}


void muf_end_panel(muf_Context *ctx) {
  muf_pop_clip_rect(ctx);
  pop_container(ctx);
}