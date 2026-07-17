#include <SDL2/SDL.h>
#include <stdio.h>
#include "renderer.h"
#include "muforge.h"


static  char logbuf[64000];
static   int logbuf_updated = 0;
static float bg[3] = { 90, 95, 100 };


static void write_log(const char *text) {
  if (logbuf[0]) { strcat(logbuf, "\n"); }
  strcat(logbuf, text);
  logbuf_updated = 1;
}


static void test_window(muf_Context *ctx) {
  /* do window */
  if (muf_begin_window(ctx, "Demo Window", muf_rect(40, 40, 300, 450))) {
    muf_Container *win = muf_get_current_container(ctx);
    win->rect.w = muf_max(win->rect.w, 240);
    win->rect.h = muf_max(win->rect.h, 300);

    /* window info */
    if (muf_header(ctx, "Window Info")) {
      muf_Container *win = muf_get_current_container(ctx);
      char buf[64];
      muf_layout_row(ctx, 2, (int[]) { 54, -1 }, 0);
      muf_label(ctx,"Position:");
      sprintf(buf, "%d, %d", win->rect.x, win->rect.y); muf_label(ctx, buf);
      muf_label(ctx, "Size:");
      sprintf(buf, "%d, %d", win->rect.w, win->rect.h); muf_label(ctx, buf);
    }

    /* labels + buttons */
    if (muf_header_ex(ctx, "Test Buttons", MUF_OPT_EXPANDED)) {
      muf_layout_row(ctx, 3, (int[]) { 86, -110, -1 }, 0);
      muf_label(ctx, "Test buttons 1:");
      if (muf_button(ctx, "Button 1")) { write_log("Pressed button 1"); }
      if (muf_button(ctx, "Button 2")) { write_log("Pressed button 2"); }
      muf_label(ctx, "Test buttons 2:");
      if (muf_button(ctx, "Button 3")) { write_log("Pressed button 3"); }
      if (muf_button(ctx, "Popup")) { muf_open_popup(ctx, "Test Popup"); }
      if (muf_begin_popup(ctx, "Test Popup")) {
        muf_button(ctx, "Hello");
        muf_button(ctx, "World");
        muf_end_popup(ctx);
      }
    }

    /* tree */
    if (muf_header_ex(ctx, "Tree and Text", MUF_OPT_EXPANDED)) {
      muf_layout_row(ctx, 2, (int[]) { 140, -1 }, 0);
      muf_layout_begin_column(ctx);
      if (muf_begin_treenode(ctx, "Test 1")) {
        if (muf_begin_treenode(ctx, "Test 1a")) {
          muf_label(ctx, "Hello");
          muf_label(ctx, "world");
          muf_end_treenode(ctx);
        }
        if (muf_begin_treenode(ctx, "Test 1b")) {
          if (muf_button(ctx, "Button 1")) { write_log("Pressed button 1"); }
          if (muf_button(ctx, "Button 2")) { write_log("Pressed button 2"); }
          muf_end_treenode(ctx);
        }
        muf_end_treenode(ctx);
      }
      if (muf_begin_treenode(ctx, "Test 2")) {
        muf_layout_row(ctx, 2, (int[]) { 54, 54 }, 0);
        if (muf_button(ctx, "Button 3")) { write_log("Pressed button 3"); }
        if (muf_button(ctx, "Button 4")) { write_log("Pressed button 4"); }
        if (muf_button(ctx, "Button 5")) { write_log("Pressed button 5"); }
        if (muf_button(ctx, "Button 6")) { write_log("Pressed button 6"); }
        muf_end_treenode(ctx);
      }
      if (muf_begin_treenode(ctx, "Test 3")) {
        static int checks[3] = { 1, 0, 1 };
        muf_checkbox(ctx, "Checkbox 1", &checks[0]);
        muf_checkbox(ctx, "Checkbox 2", &checks[1]);
        muf_checkbox(ctx, "Checkbox 3", &checks[2]);
        muf_end_treenode(ctx);
      }
      muf_layout_end_column(ctx);

      muf_layout_begin_column(ctx);
      muf_layout_row(ctx, 1, (int[]) { -1 }, 0);
      muf_text(ctx, "Lorem ipsum dolor sit amet, consectetur adipiscing "
        "elit. Maecenas lacinia, sem eu lacinia molestie, mi risus faucibus "
        "ipsum, eu varius magna felis a nulla.");
      muf_layout_end_column(ctx);
    }

    /* background color sliders */
    if (muf_header_ex(ctx, "Background Color", MUF_OPT_EXPANDED)) {
      muf_layout_row(ctx, 2, (int[]) { -78, -1 }, 74);
      /* sliders */
      muf_layout_begin_column(ctx);
      muf_layout_row(ctx, 2, (int[]) { 46, -1 }, 0);
      muf_label(ctx, "Red:");   muf_slider(ctx, &bg[0], 0, 255);
      muf_label(ctx, "Green:"); muf_slider(ctx, &bg[1], 0, 255);
      muf_label(ctx, "Blue:");  muf_slider(ctx, &bg[2], 0, 255);
      muf_layout_end_column(ctx);
      /* color preview */
      muf_Rect r = muf_layout_next(ctx);
      muf_draw_rect(ctx, r, muf_color(bg[0], bg[1], bg[2], 255));
      char buf[32];
      sprintf(buf, "#%02X%02X%02X", (int) bg[0], (int) bg[1], (int) bg[2]);
      muf_draw_control_text(ctx, buf, r, MUF_COLOR_TEXT, MUF_OPT_ALIGNCENTER);
    }

    muf_end_window(ctx);
  }
}


static void log_window(muf_Context *ctx) {
  if (muf_begin_window(ctx, "Log Window", muf_rect(350, 40, 300, 200))) {
    /* output text panel */
    muf_layout_row(ctx, 1, (int[]) { -1 }, -25);
    muf_begin_panel(ctx, "Log Output");
    muf_Container *panel = muf_get_current_container(ctx);
    muf_layout_row(ctx, 1, (int[]) { -1 }, -1);
    muf_text(ctx, logbuf);
    muf_end_panel(ctx);
    if (logbuf_updated) {
      panel->scroll.y = panel->content_size.y;
      logbuf_updated = 0;
    }

    /* input textbox + submit button */
    static char buf[128];
    int submitted = 0;
    muf_layout_row(ctx, 2, (int[]) { -70, -1 }, 0);
    if (muf_textbox(ctx, buf, sizeof(buf)) & MUF_RES_SUBMIT) {
      muf_set_focus(ctx, ctx->last_id);
      submitted = 1;
    }
    if (muf_button(ctx, "Submit")) { submitted = 1; }
    if (submitted) {
      write_log(buf);
      buf[0] = '\0';
    }

    muf_end_window(ctx);
  }
}


static int uint8_slider(muf_Context *ctx, unsigned char *value, int low, int high) {
  static float tmp;
  muf_push_id(ctx, &value, sizeof(value));
  tmp = *value;
  int res = muf_slider_ex(ctx, &tmp, low, high, 0, "%.0f", MUF_OPT_ALIGNCENTER);
  *value = tmp;
  muf_pop_id(ctx);
  return res;
}


static void style_window(muf_Context *ctx) {
  static struct { const char *label; int idx; } colors[] = {
    { "text:",         MUF_COLOR_TEXT        },
    { "border:",       MUF_COLOR_BORDER      },
    { "windowbg:",     MUF_COLOR_WINDOWBG    },
    { "titlebg:",      MUF_COLOR_TITLEBG     },
    { "titletext:",    MUF_COLOR_TITLETEXT   },
    { "panelbg:",      MUF_COLOR_PANELBG     },
    { "button:",       MUF_COLOR_BUTTON      },
    { "buttonhover:",  MUF_COLOR_BUTTONHOVER },
    { "buttonfocus:",  MUF_COLOR_BUTTONFOCUS },
    { "base:",         MUF_COLOR_BASE        },
    { "basehover:",    MUF_COLOR_BASEHOVER   },
    { "basefocus:",    MUF_COLOR_BASEFOCUS   },
    { "scrollbase:",   MUF_COLOR_SCROLLBASE  },
    { "scrollthumb:",  MUF_COLOR_SCROLLTHUMB },
    { NULL }
  };

  if (muf_begin_window(ctx, "Style Editor", muf_rect(350, 250, 300, 240))) {
    int sw = muf_get_current_container(ctx)->body.w * 0.14;
    muf_layout_row(ctx, 6, (int[]) { 80, sw, sw, sw, sw, -1 }, 0);
    for (int i = 0; colors[i].label; i++) {
      muf_label(ctx, colors[i].label);
      uint8_slider(ctx, &ctx->style->colors[i].r, 0, 255);
      uint8_slider(ctx, &ctx->style->colors[i].g, 0, 255);
      uint8_slider(ctx, &ctx->style->colors[i].b, 0, 255);
      uint8_slider(ctx, &ctx->style->colors[i].a, 0, 255);
      muf_draw_rect(ctx, muf_layout_next(ctx), ctx->style->colors[i]);
    }
    muf_end_window(ctx);
  }
}


static void process_frame(muf_Context *ctx) {
  muf_begin(ctx);
  style_window(ctx);
  log_window(ctx);
  test_window(ctx);
  muf_end(ctx);
}



static const char button_map[256] = {
  [ SDL_BUTTON_LEFT   & 0xff ] =  MUF_MOUSE_LEFT,
  [ SDL_BUTTON_RIGHT  & 0xff ] =  MUF_MOUSE_RIGHT,
  [ SDL_BUTTON_MIDDLE & 0xff ] =  MUF_MOUSE_MIDDLE,
};

static const char key_map[256] = {
  [ SDLK_LSHIFT       & 0xff ] = MUF_KEY_SHIFT,
  [ SDLK_RSHIFT       & 0xff ] = MUF_KEY_SHIFT,
  [ SDLK_LCTRL        & 0xff ] = MUF_KEY_CTRL,
  [ SDLK_RCTRL        & 0xff ] = MUF_KEY_CTRL,
  [ SDLK_LALT         & 0xff ] = MUF_KEY_ALT,
  [ SDLK_RALT         & 0xff ] = MUF_KEY_ALT,
  [ SDLK_RETURN       & 0xff ] = MUF_KEY_RETURN,
  [ SDLK_BACKSPACE    & 0xff ] = MUF_KEY_BACKSPACE,
};


static int text_width(muf_Font font, const char *text, int len) {
  if (len == -1) { len = strlen(text); }
  return r_get_text_width(text, len);
}

static int text_height(muf_Font font) {
  return r_get_text_height();
}


int main(int argc, char **argv) {
  /* init SDL and renderer */
  SDL_Init(SDL_INIT_EVERYTHING);
  r_init();

  /* init muforge */
  muf_Context *ctx = malloc(sizeof(muf_Context));
  muf_init(ctx);
  ctx->text_width = text_width;
  ctx->text_height = text_height;

  /* main loop */
  for (;;) {
    /* handle SDL events */
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      switch (e.type) {
        case SDL_QUIT: exit(EXIT_SUCCESS); break;
        case SDL_MOUSEMOTION: muf_input_mousemove(ctx, e.motion.x, e.motion.y); break;
        case SDL_MOUSEWHEEL: muf_input_scroll(ctx, 0, e.wheel.y * -30); break;
        case SDL_TEXTINPUT: muf_input_text(ctx, e.text.text); break;

        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP: {
          int b = button_map[e.button.button & 0xff];
          if (b && e.type == SDL_MOUSEBUTTONDOWN) { muf_input_mousedown(ctx, e.button.x, e.button.y, b); }
          if (b && e.type ==   SDL_MOUSEBUTTONUP) { muf_input_mouseup(ctx, e.button.x, e.button.y, b);   }
          break;
        }

        case SDL_KEYDOWN:
        case SDL_KEYUP: {
          int c = key_map[e.key.keysym.sym & 0xff];
          if (c && e.type == SDL_KEYDOWN) { muf_input_keydown(ctx, c); }
          if (c && e.type ==   SDL_KEYUP) { muf_input_keyup(ctx, c);   }
          break;
        }
      }
    }

    /* process frame */
    process_frame(ctx);

    /* render */
    r_clear(muf_color(bg[0], bg[1], bg[2], 255));
    muf_Command *cmd = NULL;
    while (muf_next_command(ctx, &cmd)) {
      switch (cmd->type) {
        case MUF_COMMAND_TEXT: r_draw_text(cmd->text.str, cmd->text.pos, cmd->text.color); break;
        case MUF_COMMAND_RECT: r_draw_rect(cmd->rect.rect, cmd->rect.color); break;
        case MUF_COMMAND_ICON: r_draw_icon(cmd->icon.id, cmd->icon.rect, cmd->icon.color); break;
        case MUF_COMMAND_CLIP: r_set_clip_rect(cmd->clip.rect); break;
      }
    }
    r_present();
  }

  return 0;
}


