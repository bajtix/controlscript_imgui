#ifdef _CONTROLSCRIPT_IMPLEMENTATION
#define CS_EVENT_HANDLER(NAME, DISPLAY_NAME, DATA, SHOULD_EXECUTE, DRAW, INIT, SIZE, COLOR) \
	struct CSEventHandlerData_##NAME DATA; \
	extern const CSEventHandler CSEventHandler_##NAME; \
	void cs_deh_##NAME(ControlScript* script, struct CSEventHandlerData_##NAME* data) DRAW \
	bool cs_eeh_##NAME(CSData* app, ControlScript* script, struct CSEventHandlerData_##NAME* data) SHOULD_EXECUTE \
	void cs_ieh_##NAME(struct CSEventHandlerData_##NAME* data) INIT \
	CSNode* cs_ceh_##NAME(CSNode* parent) { \
			CSNode* ptr = malloc(sizeof(CSNode)); \
			memset(ptr, 0, sizeof(CSNode)); \
			ptr->event_handler = &CSEventHandler_##NAME; \
			ptr->data = malloc(sizeof(struct CSEventHandlerData_##NAME)); \
			ptr->type = CSNode_EventHandler; \
			if(parent != NULL) \
				parent->node_next = ptr; \
			ptr->node_parent = parent; \
			cs_ieh_##NAME(ptr->data); \
			return ptr; \
	} \
	const CSEventHandler CSEventHandler_##NAME = { \
		.header = { \
			.name = #NAME, \
			.display_name = (DISPLAY_NAME), \
			.display = (void(*)(ControlScript*,void*))cs_deh_##NAME, \
			.create = (CSNode*(*)(CSNode*))cs_ceh_##NAME, \
			.size = (SIZE), \
			.color = COLOR \
		}, \
		.should_execute = (bool(*)(CSData*,ControlScript*,void*))cs_eeh_##NAME, \
	};
#else
#define CS_EVENT_HANDLER(NAME, DISPLAY_NAME, DATA, SHOULD_EXECUTE, DRAW, INIT, SIZE, COLOR) \
	struct CSEventHandlerData_##NAME DATA; \
	extern const CSEventHandler CSEventHandler_##NAME;
#endif

#ifdef _CONTROLSCRIPT_IMPLEMENTATION
#define CS_INSTRUCTION(NAME, DISPLAY_NAME, DATA, EXECUTE, DRAW, INIT, SIZE, COLOR) \
	struct CSInstructionData_##NAME DATA; \
	extern const CSInstruction CSInstruction_##NAME; \
	void cs_di_##NAME(ControlScript* script, struct CSInstructionData_##NAME* data) DRAW \
	void cs_ei_##NAME(CSData* app, ControlScript* script, struct CSInstructionData_##NAME* data) EXECUTE \
	void cs_ii_##NAME(struct CSInstructionData_##NAME* data) INIT \
	CSNode* cs_ci_##NAME(CSNode* parent) { \
		CSNode* ptr = malloc(sizeof(CSNode)); \
		memset(ptr, 0, sizeof(CSNode)); \
		ptr->instruction = &CSInstruction_##NAME; \
		ptr->data = malloc(sizeof(struct CSInstructionData_##NAME)); \
		if(parent != NULL) \
			parent->node_next = ptr; \
		ptr->node_parent = parent; \
		cs_ii_##NAME(ptr->data); \
		return ptr; \
	} \
	const CSInstruction CSInstruction_##NAME = { \
		.header = { \
			.name = #NAME, \
			.display_name = (DISPLAY_NAME), \
			.size = (SIZE), \
			.display = (void(*)(ControlScript*,void*))cs_di_##NAME, \
			.create = (CSNode*(*)(CSNode*))cs_ci_##NAME, \
			.color = COLOR, \
			.data_len = sizeof(struct CSInstructionData_##NAME) \
		},  \
		.execute = (void(*)(CSData*,ControlScript*,void*))cs_ei_##NAME, \
	};
#else
#define CS_INSTRUCTION(NAME, DISPLAY_NAME, DATA, EXECUTE, DRAW, INIT, SIZE, COLOR) \
	extern const CSInstruction CSInstruction_##NAME; \
	struct CSInstructionData_##NAME DATA;
#endif

#ifdef _CONTROLSCRIPT_IMPLEMENTATION
#define CS_FLOW_CONTROLLER(NAME, DISPLAY_NAME, DATA, SHOULD_ENTER, SHOULD_BREAK, DRAW, INIT, SIZE, COLOR) \
	struct CSFlowControllerData_##NAME DATA; \
	extern const CSFlowController CSFlowController_##NAME; \
	void cs_dfc_##NAME(ControlScript* script, struct CSFlowControllerData_##NAME* data) DRAW \
	bool cs_efc_##NAME(CSData* app, ControlScript* script, struct CSFlowControllerData_##NAME* data) SHOULD_ENTER \
	bool cs_bfc_##NAME(CSData* app, ControlScript* script, struct CSFlowControllerData_##NAME* data) SHOULD_BREAK \
	void cs_ifc_##NAME(struct CSFlowControllerData_##NAME* data) INIT \
	CSNode* cs_cfc_##NAME(CSNode* parent) { \
		CSNode* ptr = malloc(sizeof(CSNode)); \
		memset(ptr, 0, sizeof(CSNode)); \
		ptr->flow_controller = &CSFlowController_##NAME; \
		ptr->data = malloc(sizeof(struct CSFlowControllerData_##NAME)); \
		ptr->type = CSNode_FlowController; \
		if(parent != NULL) \
			parent->node_next = ptr; \
		ptr->node_parent = parent; \
		cs_ifc_##NAME(ptr->data); \
		return ptr; \
	} \
	const CSFlowController CSFlowController_##NAME = { \
		.header = { \
			.name = #NAME, \
			.display_name = (DISPLAY_NAME), \
			.size = (SIZE), \
			.display = (void(*)(ControlScript*,void*))cs_dfc_##NAME, \
			.create = (CSNode*(*)(CSNode*))cs_cfc_##NAME, \
			.color = COLOR, \
			.data_len = sizeof(struct CSFlowControllerData_##NAME) \
		},  \
		.should_enter = (bool(*)(CSData*,ControlScript*,void*))cs_efc_##NAME, \
		.should_break = (bool(*)(CSData*,ControlScript*,void*))cs_bfc_##NAME, \
	};
#else
#define CS_FLOW_CONTROLLER(NAME, DISPLAY_NAME, DATA, SHOULD_ENTER, SHOULD_BREAK, DRAW, INIT, SIZE, COLOR) \
	extern const CSFlowController CSFlowController_##NAME; \
	struct CSFlowControllerData_##NAME DATA;
#endif

#ifdef _CONTROLSCRIPT_IMPLEMENTATION
#define CS_LOG_IMPL(CODE) void cs_log(struct Script* script, CSData* app, char* message) CODE
#else 
#define CS_LOG_IMPL(CODE)
#endif

#ifdef _CONTROLSCRIPT_IMPLEMENTATION
#define CS_SLEEP_IMPL(CODE) void cs_sleep(struct Script* script, CSData* app, long ms) CODE
#else 
#define CS_SLEEP_IMPL(CODE)
#endif

#ifndef _CONTROLSCRIPT_H
#define _CONTROLSCRIPT_H

#include "cs_params.h"

#include <stdbool.h>
#include <cimgui.h>
#include <pthread.h>

typedef enum NodeType {
	CSNode_Instruction,
	CSNode_EventHandler,
	CSNode_FlowController
} CSNodeType;

// CSName = char[CS_NAME_LEN]
typedef char* CSName; // the type of char array with length CS_NAME_LEN

struct Script;

typedef struct Header {
	char* name;
	char* display_name;
	ImVec2 size;
	void (*display)(struct Script* script, void* data);
	struct Node* (*create)(struct Node* parent);
	const ImU32 color;
	const size_t data_len;
} CSHeader;

typedef struct FlowController {
	const struct Header header;
	bool (*should_enter)(CSData* app, struct Script* script, void* flow_controller_data);
	bool (*should_break)(CSData* app, struct Script* script, void* flow_controller_data);
} CSFlowController;

typedef struct Instruction {
	struct Header header;
	void (*execute)(CSData* app, struct Script* script, void* instruction_data);
} CSInstruction;

typedef struct EventHandler {
	struct Header header;
	bool (*should_execute)(CSData* app, struct Script* script, void* event_handler_data);
} CSEventHandler;

typedef struct Node {
	enum NodeType type;
	union {
		const struct Header* unit;
		const struct Instruction* instruction;
		const struct FlowController* flow_controller;
		const struct EventHandler* event_handler;
	};
	void* data;

	ImVec2 _pos;
	struct Node* node_parent;
	struct Node* node_next;
	struct Node* node_inner;
} CSNode;

struct ChainsArray {
	struct Node** arr;
	size_t cap;
	size_t count;
};

struct NodeStack {
	struct Node* stack[32];
	size_t top;
};

typedef enum VariableProviderType {
	VariableProviderType_CONST,
	VariableProviderType_VAR
} VariableProviderType;

typedef struct Variable {
	char name[CS_NAME_LEN];
	char unit[4];
	bool external;
	float value;
} CSVariable;


typedef struct ValueProvider {
	unsigned char type;
	float value;
	char variable[CS_NAME_LEN];
} CSValueProvider;

typedef struct Condition {
	char operator;
	struct ValueProvider lhs;
	struct ValueProvider rhs;
} CSCondition;

typedef struct Expression {
	char operators[4];
	struct ValueProvider vals[4];
	char count;
} CSExpression;

typedef struct Executor {
	bool alive;
	pthread_t thread;
	CSData* app;
	struct Script* script;
	unsigned int color;

	struct Node* current_instruction;
	struct Node* current_flow_controller;
	struct Node* current_event_handler;
	struct NodeStack stack;
} CSExecutor;

struct ExecutorArray {
	struct Executor arr[16];
	size_t count;
};

struct VariablesArray {
	struct Variable* arr;
	size_t cap;
	size_t count;
};

// todo: actual dict implementation
typedef struct VariableDict {

} CSVariableDict;

typedef struct Script {
	// editor
	struct Node* _dragged;
	struct Node* _selected;
	ImVec2 _dragged_offset;
	ImVec2 _view, _view_stable;
	bool _adding_var;
	char _adding_vname[60];
	float _sidebar_width;
	bool _sidebar_on;

	// runtime
	bool executing;
	int millis_timer;
	struct ChainsArray chains;
	struct VariablesArray variables;
	struct ExecutorArray executors;

	void (*on_script_ended)(struct Script* script, CSData* app);
	void (*on_executor_new)(struct Script* script, CSData* app);
	void (*on_executor_destroyed)(struct Script* script, CSData* app);

	pthread_t execute_thread;
} ControlScript;

// Require implementation - use CS_[func]_IMPL({code});
void cs_log(struct Script* script, CSData* app, char* log_message);
void cs_sleep(struct Script* script, CSData* app, long ms);

void cs_init(struct Script* script);
void cs_event(struct Script* script, CSData* app, const CSEventHandler* class);
void cs_stop(struct Script* script, CSData* app);

void cs_export(struct Script* script, FILE* export);
bool cs_load(struct Script* script, FILE* import);

CSNode* cs_get_last_node(CSNode* node);
CSNode* cs_get_first_node(CSNode* node);

unsigned int cs_pretty_color();
CSNode* cs_get_current_event_handler(CSNode* node);
CSNode* cs_get_current_flow_controller(CSNode* node);

void cs_nprintf(struct Script* script, char* filled, int filled_len, char* format);

void cs_node_attach_after(CSNode* node, CSNode* to);
void cs_node_attach_inside(CSNode* node, CSNode* to);
void cs_node_detach_from(CSNode* node, CSNode* from);
void cs_node_detach(CSNode* node);

void* cs_execute_chain(struct Executor* exe);

void cs_chains_init(struct ChainsArray* app);
void cs_chains_append(struct ChainsArray* app, CSNode* chain);
void cs_chains_remove(struct ChainsArray* app, CSNode* chain);
void cs_chains_clear(struct ChainsArray* app);

void cs_variables_init(struct VariablesArray* app);
void cs_variables_append(struct VariablesArray* app, CSVariable variable);
void cs_variables_remove(struct VariablesArray* app, CSName variable);
void cs_variables_clear(struct VariablesArray* app);
bool cs_variables_exists(struct VariablesArray* app, CSName variable);

bool cs_executors_is_executed(struct ExecutorArray* app, CSNode* node);
bool cs_executors_any_running(struct ExecutorArray* app);
void cs_executors_init(struct ExecutorArray* app);
CSExecutor* cs_executors_new(struct ExecutorArray* app, ControlScript* script, CSData* application, CSNode* node);
CSExecutor* cs_executors_find_executor(struct ExecutorArray* app, CSNode* chain);
void cs_executors_end(struct ExecutorArray* app, CSExecutor* chain);
void cs_executors_clear(struct ExecutorArray* app);

CSVariable* cs_get_variable_ref(struct Script* script, CSName variable);
void cs_set_variable(struct Script* script, CSName variable, float value);
float cs_get_variable(struct Script* script, CSName variable);
float cs_get_value(struct Script* script, struct ValueProvider* provider);
bool cs_get_condition(struct Script* script, struct Condition* condition);
float cs_get_expression(struct Script* script, struct Expression* expression);

void cs_stack_push(struct Executor* exe, CSNode* node);
CSNode* cs_stack_pop(struct Executor* exe);
CSNode* cs_stack_peek(struct Executor* exe);
#endif

