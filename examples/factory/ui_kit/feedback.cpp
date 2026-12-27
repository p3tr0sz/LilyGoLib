#include "feedback.h"

static void (*s_give)(Feedback kind) = nullptr;

void ui_set_feedback(void (*give)(Feedback kind)) { s_give = give; }

void ui_feedback(Feedback kind)
{
    if (s_give) s_give(kind);
}
