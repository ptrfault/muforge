#include "muforge.h"

int main() {
  muf_Context ctx;
  muf_init(&ctx);
  return ctx.style ? 0 : 1;
}
