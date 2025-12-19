#pragma once

#include "controlscript.h"
#include "w_cseditor.h"
#include "cs_params.h"

#include <cimgui.h>
#include <unistd.h>

// example instruction set
#define BLOCKH 36

CS_LOG_IMPL({
	printf("%s\n", message);
});

CS_SLEEP_IMPL({
#ifdef _WIN32
	Sleep(ms); // Windows Sleep function takes milliseconds
#else
	usleep(ms * 1000); // usleep takes microseconds
#endif
});

CS_EVENT_HANDLER(
	cs_start, "Start", {},
	{ return true; },
	{ igText("Start"); },
	{},
	V2(200, BLOCKH),
	CS_COLOR_EVENT_HANDLER
);

CS_INSTRUCTION(
	cs_wait, "Wait", { CSValueProvider val; },
	{ cs_sleep(script, app, (int)(1000.0f * cs_get_value(script, &data->val))); },
	{
		igText("Wait");
		igSameLine(0, 5);
		w_cs_draw_value_provider(script, &data->val, "%g", 250);
		igSameLine(0, 5);
		igText("s");
	},
	{ data->val = (CSValueProvider) {.value = 1}; },
	V2(380, BLOCKH),
	CS_COLOR_INSTRUCTION
);

CS_INSTRUCTION(
	cs_set, "Set", { char variable[CS_NAME_LEN]; CSExpression expression; },
	{
		cs_set_variable(script, (CSName)data->variable,
			cs_get_expression(script, &data->expression)
		);
	},
	{
		igText("Set");
		igSameLine(0, 5);
		igPushItemWidth(80);
		w_cs_draw_variable_selector(script, (CSName)&data->variable, false);
		igPopItemWidth();
		igSameLine(0, 5);
		igText("=");
		igSameLine(0, 5);
		w_cs_draw_expression(script, &data->expression);
	},
	{
		memset(data->variable, 0, CS_NAME_LEN);
		data->expression = (CSExpression){0};
	},
	V2(1250, BLOCKH),
	CS_COLOR_INSTRUCTION
);

CS_INSTRUCTION(
	cs_waituntil, "Wait until", { CSCondition condition; },
	{
		while(!cs_get_condition(script, &data->condition)) {
			cs_sleep(script, app, 10);
		}
	},
	{
		igText("Wait until");
		igSameLine(0, 5);
		w_cs_draw_condition(script, &data->condition);
	},
	{
		data->condition = ((CSCondition) {
			.lhs = { .type = VariableProviderType_VAR, .variable = 0 },
			.operator = 0,
			.rhs = {0}
		});
	},
	V2(600, BLOCKH),
	CS_COLOR_INSTRUCTION
);

CS_INSTRUCTION(
	cs_log, "Log", { char message[128]; },
	{
		char filled[256] = {0};
		data->message[127] = 0;
		cs_nprintf(script, filled, 256, data->message);
		cs_log(script, app, filled);
	},
	{
		igText("Log");
		igSameLine(0, 5);
		igPushItemWidth(360);
		igInputText("##text", (CSName)data->message, 128, 0, NULL,NULL);
		igPopItemWidth();
	},
	{
		memset(data->message, 0, 128);
	},
	V2(460, BLOCKH),
	CS_COLOR_INSTRUCTION
);

CS_INSTRUCTION(
	cs_halt, "Halt", {  },
	{
		cs_stop(script, app);
	},
	{
		igText("Halt");
	},
	{ },
	V2(150, BLOCKH),
	CS_COLOR_SPECIAL_INSTRUCTION
);

CS_FLOW_CONTROLLER(
		cs_loop, "Loop", {},
		{ return true; }, { return false; },
		{
			igText("Loop forever");
		},
		{ },
		V2(350,BLOCKH),
		CS_COLOR_LOOP
);

CS_FLOW_CONTROLLER(
		cs_while, "While", { CSCondition condition; },
		{
			return cs_get_condition(script, &data->condition);
		},
		{
			return !cs_get_condition(script, &data->condition);
		},
		{
			igText("Repeat while");
			igSameLine(0, 5);
			w_cs_draw_condition(script, &data->condition);
		},
		{
			data->condition = ((CSCondition) {
				.lhs = { .type = VariableProviderType_VAR, .variable = 0 },
				.operator = 0,
				.rhs = {0}
			});
		},
		V2(680, BLOCKH),
		CS_COLOR_LOOP
);

CS_FLOW_CONTROLLER(
		cs_if, "If", { CSCondition condition; },
		{
			return cs_get_condition(script, &data->condition);
		},
		{
			return true;
		},
		{
			igText("If");
			igSameLine(0, 5);
			w_cs_draw_condition(script, &data->condition);
		},
		{
			data->condition = ((CSCondition) {
				.lhs = { .type = VariableProviderType_VAR, .variable = 0 },
				.operator = 0,
				.rhs = {0}
			});
		},
		V2(580, BLOCKH),
		CS_COLOR_CONDITIONAL
);

extern const CSHeader* CS_ALL_INSTRUCTIONS[9];

#ifdef _CONTROLSCRIPT_IMPLEMENTATION
const CSHeader* CS_ALL_INSTRUCTIONS[] = {
	(CSHeader*)&CSEventHandler_cs_start,
	(CSHeader*)&CSInstruction_cs_log,
	(CSHeader*)&CSInstruction_cs_wait,
	(CSHeader*)&CSInstruction_cs_waituntil,
	(CSHeader*)&CSInstruction_cs_set,
	(CSHeader*)&CSInstruction_cs_halt,
	(CSHeader*)&CSFlowController_cs_while,
	(CSHeader*)&CSFlowController_cs_loop,
	(CSHeader*)&CSFlowController_cs_if,
};
#endif

