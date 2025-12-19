#ifndef _W_CSEDITOR_H
#define _W_CSEDITOR_H

#include "controlscript.h"
#include <cimgui.h>

#define V2(width,height) ((ImVec2){(width), (height)})

void w_cs_editor(char* id, ControlScript* script, ImVec2 size);
void w_cs_draw_value_provider(ControlScript* script, CSValueProvider* provider, char* format, float w);
void w_cs_draw_condition(ControlScript* script, CSCondition* condition);
void w_cs_draw_expression(ControlScript* script, CSExpression* expression);
void w_cs_draw_variable_selector(ControlScript* script, CSName variable, bool externals);

#endif
