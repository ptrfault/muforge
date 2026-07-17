/*
** Copyright (c) 2024 rxi
**
** This library is free software; you can redistribute it and/or modify it
** under the terms of the MIT license. See `LICENSE` for details.
*/

#ifndef MUFORGE_H
#define MUFORGE_H

#define MUF_VERSION "0.1.0"
#define MUF_MICROUI_VERSION "2.02"

#define MUF_COMMANDLIST_SIZE     (256 * 1024)
#define MUF_ROOTLIST_SIZE        32
#define MUF_CONTAINERSTACK_SIZE  32
#define MUF_CLIPSTACK_SIZE       32
#define MUF_IDSTACK_SIZE         32
#define MUF_LAYOUTSTACK_SIZE     16
#define MUF_CONTAINERPOOL_SIZE   48
#define MUF_TREENODEPOOL_SIZE    48
#define MUF_MAX_WIDTHS           16
#define MUF_REAL                 float
#define MUF_REAL_FMT             "%.3g"
#define MUF_SLIDER_FMT           "%.2f"
#define MUF_MAX_FMT              127

#define muf_stack(T, n)          struct { int idx; T items[n]; }
#define muf_min(a, b)            ((a) < (b) ? (a) : (b))
#define muf_max(a, b)            ((a) > (b) ? (a) : (b))
#define muf_clamp(x, a, b)       muf_min(b, muf_max(a, x))

enum {
  MUF_CLIP_PART = 1,
  MUF_CLIP_ALL
};

enum {
  MUF_COMMAND_JUMP = 1,
  MUF_COMMAND_CLIP,
  MUF_COMMAND_RECT,
  MUF_COMMAND_TEXT,
  MUF_COMMAND_ICON,
  MUF_COMMAND_MAX
};

enum {
  MUF_COLOR_TEXT,
  MUF_COLOR_BORDER,
  MUF_COLOR_WINDOWBG,
  MUF_COLOR_TITLEBG,
  MUF_COLOR_TITLETEXT,
  MUF_COLOR_PANELBG,
  MUF_COLOR_BUTTON,
  MUF_COLOR_BUTTONHOVER,
  MUF_COLOR_BUTTONFOCUS,
  MUF_COLOR_BASE,
  MUF_COLOR_BASEHOVER,
  MUF_COLOR_BASEFOCUS,
  MUF_COLOR_SCROLLBASE,
  MUF_COLOR_SCROLLTHUMB,
  MUF_COLOR_MAX
};

enum {
  MUF_ICON_CLOSE = 1,
  MUF_ICON_CHECK,
  MUF_ICON_COLLAPSED,
  MUF_ICON_EXPANDED,
  MUF_ICON_MAX
};

enum {
  MUF_RES_ACTIVE       = (1 << 0),
  MUF_RES_SUBMIT       = (1 << 1),
  MUF_RES_CHANGE       = (1 << 2)
};

enum {
  MUF_OPT_ALIGNCENTER  = (1 << 0),
  MUF_OPT_ALIGNRIGHT   = (1 << 1),
  MUF_OPT_NOINTERACT   = (1 << 2),
  MUF_OPT_NOFRAME      = (1 << 3),
  MUF_OPT_NORESIZE     = (1 << 4),
  MUF_OPT_NOSCROLL     = (1 << 5),
  MUF_OPT_NOCLOSE      = (1 << 6),
  MUF_OPT_NOTITLE      = (1 << 7),
  MUF_OPT_HOLDFOCUS    = (1 << 8),
  MUF_OPT_AUTOSIZE     = (1 << 9),
  MUF_OPT_POPUP        = (1 << 10),
  MUF_OPT_CLOSED       = (1 << 11),
  MUF_OPT_EXPANDED     = (1 << 12)
};

enum {
  MUF_MOUSE_LEFT       = (1 << 0),
  MUF_MOUSE_RIGHT      = (1 << 1),
  MUF_MOUSE_MIDDLE     = (1 << 2)
};

enum {
  MUF_KEY_SHIFT        = (1 << 0),
  MUF_KEY_CTRL         = (1 << 1),
  MUF_KEY_ALT          = (1 << 2),
  MUF_KEY_BACKSPACE    = (1 << 3),
  MUF_KEY_RETURN       = (1 << 4)
};


#ifdef __cplusplus
extern "C" {
#endif

typedef struct muf_Context muf_Context;
typedef unsigned muf_Id;
typedef MUF_REAL muf_Real;
typedef void* muf_Font;

typedef struct { int x, y; } muf_Vec2;
typedef struct { int x, y, w, h; } muf_Rect;
typedef struct { unsigned char r, g, b, a; } muf_Color;
typedef struct { muf_Id id; int last_update; } muf_PoolItem;

typedef struct { int type, size; } muf_BaseCommand;
typedef struct { muf_BaseCommand base; void *dst; } muf_JumpCommand;
typedef struct { muf_BaseCommand base; muf_Rect rect; } muf_ClipCommand;
typedef struct { muf_BaseCommand base; muf_Rect rect; muf_Color color; } muf_RectCommand;
typedef struct { muf_BaseCommand base; muf_Font font; muf_Vec2 pos; muf_Color color; char str[1]; } muf_TextCommand;
typedef struct { muf_BaseCommand base; muf_Rect rect; int id; muf_Color color; } muf_IconCommand;

typedef union {
  int type;
  muf_BaseCommand base;
  muf_JumpCommand jump;
  muf_ClipCommand clip;
  muf_RectCommand rect;
  muf_TextCommand text;
  muf_IconCommand icon;
} muf_Command;

typedef struct {
  muf_Rect body;
  muf_Rect next;
  muf_Vec2 position;
  muf_Vec2 size;
  muf_Vec2 max;
  int widths[MUF_MAX_WIDTHS];
  int items;
  int item_index;
  int next_row;
  int next_type;
  int indent;
} muf_Layout;

typedef struct {
  muf_Command *head, *tail;
  muf_Rect rect;
  muf_Rect body;
  muf_Vec2 content_size;
  muf_Vec2 scroll;
  int zindex;
  int open;
} muf_Container;

typedef struct {
  muf_Font font;
  muf_Vec2 size;
  int padding;
  int spacing;
  int indent;
  int title_height;
  int scrollbar_size;
  int thumb_size;
  muf_Color colors[MUF_COLOR_MAX];
} muf_Style;

struct muf_Context {
  /* callbacks */
  int (*text_width)(muf_Font font, const char *str, int len);
  int (*text_height)(muf_Font font);
  void (*draw_frame)(muf_Context *ctx, muf_Rect rect, int colorid);
  /* core state */
  muf_Style _style;
  muf_Style *style;
  muf_Id hover;
  muf_Id focus;
  muf_Id last_id;
  muf_Rect last_rect;
  int last_zindex;
  int updated_focus;
  int frame;
  muf_Container *hover_root;
  muf_Container *next_hover_root;
  muf_Container *scroll_target;
  char number_edit_buf[MUF_MAX_FMT];
  muf_Id number_edit;
  /* stacks */
  muf_stack(char, MUF_COMMANDLIST_SIZE) command_list;
  muf_stack(muf_Container*, MUF_ROOTLIST_SIZE) root_list;
  muf_stack(muf_Container*, MUF_CONTAINERSTACK_SIZE) container_stack;
  muf_stack(muf_Rect, MUF_CLIPSTACK_SIZE) clip_stack;
  muf_stack(muf_Id, MUF_IDSTACK_SIZE) id_stack;
  muf_stack(muf_Layout, MUF_LAYOUTSTACK_SIZE) layout_stack;
  /* retained state pools */
  muf_PoolItem container_pool[MUF_CONTAINERPOOL_SIZE];
  muf_Container containers[MUF_CONTAINERPOOL_SIZE];
  muf_PoolItem treenode_pool[MUF_TREENODEPOOL_SIZE];
  /* input state */
  muf_Vec2 mouse_pos;
  muf_Vec2 last_mouse_pos;
  muf_Vec2 mouse_delta;
  muf_Vec2 scroll_delta;
  int mouse_down;
  int mouse_pressed;
  int key_down;
  int key_pressed;
  char input_text[32];
};


muf_Vec2 muf_vec2(int x, int y);
muf_Rect muf_rect(int x, int y, int w, int h);
muf_Color muf_color(int r, int g, int b, int a);

void muf_init(muf_Context *ctx);
void muf_begin(muf_Context *ctx);
void muf_end(muf_Context *ctx);
void muf_set_focus(muf_Context *ctx, muf_Id id);
muf_Id muf_get_id(muf_Context *ctx, const void *data, int size);
void muf_push_id(muf_Context *ctx, const void *data, int size);
void muf_pop_id(muf_Context *ctx);
void muf_push_clip_rect(muf_Context *ctx, muf_Rect rect);
void muf_pop_clip_rect(muf_Context *ctx);
muf_Rect muf_get_clip_rect(muf_Context *ctx);
int muf_check_clip(muf_Context *ctx, muf_Rect r);
muf_Container* muf_get_current_container(muf_Context *ctx);
muf_Container* muf_get_container(muf_Context *ctx, const char *name);
void muf_bring_to_front(muf_Context *ctx, muf_Container *cnt);

int muf_pool_init(muf_Context *ctx, muf_PoolItem *items, int len, muf_Id id);
int muf_pool_get(muf_Context *ctx, muf_PoolItem *items, int len, muf_Id id);
void muf_pool_update(muf_Context *ctx, muf_PoolItem *items, int idx);

void muf_input_mousemove(muf_Context *ctx, int x, int y);
void muf_input_mousedown(muf_Context *ctx, int x, int y, int btn);
void muf_input_mouseup(muf_Context *ctx, int x, int y, int btn);
void muf_input_scroll(muf_Context *ctx, int x, int y);
void muf_input_keydown(muf_Context *ctx, int key);
void muf_input_keyup(muf_Context *ctx, int key);
void muf_input_text(muf_Context *ctx, const char *text);

muf_Command* muf_push_command(muf_Context *ctx, int type, int size);
int muf_next_command(muf_Context *ctx, muf_Command **cmd);
void muf_set_clip(muf_Context *ctx, muf_Rect rect);
void muf_draw_rect(muf_Context *ctx, muf_Rect rect, muf_Color color);
void muf_draw_box(muf_Context *ctx, muf_Rect rect, muf_Color color);
void muf_draw_text(muf_Context *ctx, muf_Font font, const char *str, int len, muf_Vec2 pos, muf_Color color);
void muf_draw_icon(muf_Context *ctx, int id, muf_Rect rect, muf_Color color);

void muf_layout_row(muf_Context *ctx, int items, const int *widths, int height);
void muf_layout_width(muf_Context *ctx, int width);
void muf_layout_height(muf_Context *ctx, int height);
void muf_layout_begin_column(muf_Context *ctx);
void muf_layout_end_column(muf_Context *ctx);
void muf_layout_set_next(muf_Context *ctx, muf_Rect r, int relative);
muf_Rect muf_layout_next(muf_Context *ctx);

void muf_draw_control_frame(muf_Context *ctx, muf_Id id, muf_Rect rect, int colorid, int opt);
void muf_draw_control_text(muf_Context *ctx, const char *str, muf_Rect rect, int colorid, int opt);
int muf_mouse_over(muf_Context *ctx, muf_Rect rect);
void muf_update_control(muf_Context *ctx, muf_Id id, muf_Rect rect, int opt);

#define muf_button(ctx, label)             muf_button_ex(ctx, label, 0, MUF_OPT_ALIGNCENTER)
#define muf_textbox(ctx, buf, bufsz)       muf_textbox_ex(ctx, buf, bufsz, 0)
#define muf_slider(ctx, value, lo, hi)     muf_slider_ex(ctx, value, lo, hi, 0, MUF_SLIDER_FMT, MUF_OPT_ALIGNCENTER)
#define muf_number(ctx, value, step)       muf_number_ex(ctx, value, step, MUF_SLIDER_FMT, MUF_OPT_ALIGNCENTER)
#define muf_header(ctx, label)             muf_header_ex(ctx, label, 0)
#define muf_begin_treenode(ctx, label)     muf_begin_treenode_ex(ctx, label, 0)
#define muf_begin_window(ctx, title, rect) muf_begin_window_ex(ctx, title, rect, 0)
#define muf_begin_panel(ctx, name)         muf_begin_panel_ex(ctx, name, 0)

void muf_text(muf_Context *ctx, const char *text);
void muf_label(muf_Context *ctx, const char *text);
int muf_button_ex(muf_Context *ctx, const char *label, int icon, int opt);
int muf_checkbox(muf_Context *ctx, const char *label, int *state);
int muf_textbox_raw(muf_Context *ctx, char *buf, int bufsz, muf_Id id, muf_Rect r, int opt);
int muf_textbox_ex(muf_Context *ctx, char *buf, int bufsz, int opt);
int muf_slider_ex(muf_Context *ctx, muf_Real *value, muf_Real low, muf_Real high, muf_Real step, const char *fmt, int opt);
int muf_number_ex(muf_Context *ctx, muf_Real *value, muf_Real step, const char *fmt, int opt);
int muf_header_ex(muf_Context *ctx, const char *label, int opt);
int muf_begin_treenode_ex(muf_Context *ctx, const char *label, int opt);
void muf_end_treenode(muf_Context *ctx);
int muf_begin_window_ex(muf_Context *ctx, const char *title, muf_Rect rect, int opt);
void muf_end_window(muf_Context *ctx);
void muf_open_popup(muf_Context *ctx, const char *name);
int muf_begin_popup(muf_Context *ctx, const char *name);
void muf_end_popup(muf_Context *ctx);
void muf_begin_panel_ex(muf_Context *ctx, const char *name, int opt);
void muf_end_panel(muf_Context *ctx);

#ifdef __cplusplus
}
#endif

#endif
