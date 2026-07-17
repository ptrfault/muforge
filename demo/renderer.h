#ifndef RENDERER_H
#define RENDERER_H

#include "muforge.h"

void r_init(void);
void r_draw_rect(muf_Rect rect, muf_Color color);
void r_draw_text(const char *text, muf_Vec2 pos, muf_Color color);
void r_draw_icon(int id, muf_Rect rect, muf_Color color);
 int r_get_text_width(const char *text, int len);
 int r_get_text_height(void);
void r_set_clip_rect(muf_Rect rect);
void r_clear(muf_Color color);
void r_present(void);

#endif

