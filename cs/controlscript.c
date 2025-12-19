#include "controlscript.h"
#include <assert.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>

#define _CONTROLSCRIPT_IMPLEMENTATION
#include "cs_instructions.h"

#define THREAD_FUNC(func) (void* (*)(void*)) func

void cs_init(struct Script* script) {
	cs_variables_init(&script->variables);
	cs_executors_init(&script->executors);
	script->_sidebar_on = true;
	script->_sidebar_width = CS_DEFAULT_SIDEBAR_SIZE;
}

void cs_event(struct Script* script, CSData* app, const CSEventHandler* class) {
	for(size_t i = 0; i < script->chains.count; i++) {
		CSNode* node = script->chains.arr[i];
		if(node->type != CSNode_EventHandler) continue;
		if(node->unit != (struct Header*)class) continue;
		if(cs_executors_is_executed(&script->executors, node)) continue;

		if(node->event_handler->should_execute(app, script, node->data)) {
			cs_executors_new(&script->executors, script, app, node);
			script->executing = true;
		}
	}
	if(!cs_executors_any_running(&script->executors) && script->on_script_ended)
		script->on_script_ended(script, app);
}

void* cs_execute_chain(CSExecutor* exe) {
	ControlScript* script = exe->script;
	CSData* app = exe->app;
	CSNode* chain = exe->current_event_handler;

	CSNode* node = chain;

	while(exe->thread) {
		if(node == NULL) {
			if(exe->current_flow_controller != NULL) {
				if(exe->current_flow_controller->flow_controller->should_break(app, exe->script, exe->current_flow_controller->data)) {
					node = exe->current_flow_controller->node_next;
					cs_stack_pop(exe);
					CSNode* last_fc = cs_stack_peek(exe);
					if(last_fc->type == CSNode_FlowController)
						exe->current_flow_controller = last_fc;
					else
						exe->current_flow_controller = NULL;
					continue;

				} else {
					node = exe->current_flow_controller->node_inner;
					if(node == NULL) {
						cs_sleep(script, app, 10);
						continue;
					}
				}
			} else {
				cs_stack_pop(exe);
				exe->current_instruction = NULL;
				exe->current_flow_controller = NULL;
				exe->current_event_handler = NULL;
				break;
			}
		}

		switch(node->type) {
			case CSNode_EventHandler: {
				exe->current_event_handler = node;
				cs_stack_push(exe, node);
				node = node->node_next;
			} break;
			case CSNode_Instruction: {
				exe->current_instruction = node;
				node->instruction->execute(app, exe->script, node->data);
				node = node->node_next;
			} break;
			case CSNode_FlowController: {
				if(node->flow_controller->should_enter(app, exe->script, node->data)) {
					exe->current_flow_controller = node;
					cs_stack_push(exe, node);
					node = node->node_inner;
				} else {
					node = node->node_next;
				}
			} break;
		}

	}
	cs_executors_end(&exe->script->executors, exe);
	return NULL;
}


void cs_stop(struct Script* script, CSData* app) {
	cs_executors_clear(&script->executors);
	script->executing = false;
}


bool cs_executors_is_executed(struct ExecutorArray* app, CSNode* node) {
	CSExecutor* e = cs_executors_find_executor(app, node);
	return e != NULL && e->thread != 0;
}

CSExecutor* cs_executors_find_executor(struct ExecutorArray* app, CSNode* node) {
	CSNode* eh = cs_get_current_event_handler(node);
	for(int i = 0; i < CS_EXECUTORS_COUNT; i++) {
		if(app->arr[i].current_event_handler == eh) return &app->arr[i];
	}
	return NULL;
}

bool cs_executors_any_running(struct ExecutorArray* app) {
	for(int i = 0; i < CS_EXECUTORS_COUNT; i++) {
		if(app->arr[i].alive && app->arr[i].thread != 0) return true;
	}
	return false;
}

void cs_executors_init(struct ExecutorArray* app) {
	memset(app->arr, 0, sizeof(CSExecutor) * CS_EXECUTORS_COUNT);
	app->count = 0;
}

// TODO: critical bug in executors!!
CSExecutor* cs_executors_new(struct ExecutorArray* app, ControlScript* script, CSData* application, CSNode* node) {
	//create thread & stuff
	CSExecutor executor = {
		.current_event_handler = node,
		.current_flow_controller = NULL,
		.current_instruction = NULL,
		.app = application,
		.script = script,
		.color = cs_pretty_color(),
		.alive = true,
		.stack = {
			.top = 0
		}
	};

	int i = 0;
	for(; i < CS_EXECUTORS_COUNT; i++) {
		if(!app->arr[i].alive || app->arr[i].thread == 0) break;
	}
	// find first dead and replace it
	app->arr[i] = executor;
	pthread_create(&app->arr[i].thread, NULL, THREAD_FUNC(cs_execute_chain), &app->arr[i]);

	if(executor.script->on_executor_new)
		executor.script->on_executor_new(executor.script, executor.app);

	return &app->arr[i];
}

void cs_executors_end(struct ExecutorArray* app, CSExecutor* exe) {
	exe->alive = false;
	app->count--;

	if(!cs_executors_any_running(app)) {
		exe->script->executing = false;
		exe->current_event_handler = NULL;
		exe->current_flow_controller = NULL;
		exe->current_instruction = NULL;

		if(exe->script->on_script_ended)
			exe->script->on_script_ended(exe->script, exe->app);
	}

	if(exe->script->on_executor_destroyed)
		exe->script->on_executor_destroyed(exe->script, exe->app);

	if(exe->thread)
		pthread_cancel(exe->thread);
	exe->thread = 0;
}

void cs_executors_clear(struct ExecutorArray* app) {
	for(int i = 0; i < CS_EXECUTORS_COUNT; i++) {
		if(!app->arr[i].alive || app->arr[i].thread == 0) continue;
		cs_executors_end(app, &app->arr[i]);
	}
}

unsigned int cs_pretty_color() {
	static unsigned int colors[] = {
		CS_PRETTY_COLORS
	};
    return colors[rand() % (sizeof(colors)/sizeof(colors[0]))];
}

CSNode* cs_get_current_event_handler(CSNode* node) {
	while(node->node_parent != NULL) {
		node = node->node_parent;
	}
	if(node->type == CSNode_EventHandler) return node;
	else return NULL;
}

CSNode* cs_get_current_flow_controller(CSNode* node) {
	while(node->node_parent != NULL) {
		if(node->node_parent->type == CSNode_FlowController && node->node_parent->node_inner == node)
			return node->node_parent;
		node = node->node_parent;
	}
	return NULL;
}

CSNode* cs_get_first_node(CSNode* node) {
	while(node->node_parent != NULL) {
		node = node->node_parent;
	}
	return node;
}

CSNode* cs_get_last_node(CSNode* node) {
	while(node->node_next != NULL) {
		node = node->node_next;
	}
	return node;
}

void cs_node_attach_after(CSNode* node, CSNode* to) {
	if(to->node_next != NULL) {
		to->node_next->node_parent = node;
		cs_get_last_node(node)->node_next = to->node_next;
	}
	node->node_parent = to;
	to->node_next = node;
}

void cs_node_attach_inside(CSNode* node, CSNode* to) {
	if(to->node_inner != NULL) {
		to->node_inner->node_parent = node;
		cs_get_last_node(node)->node_next = to->node_inner;
	}
	node->node_parent = to;
	to->node_inner = node;
}

void cs_node_detach(CSNode* node) {
	if(node->node_parent == NULL) return;

	if(node == node->node_parent->node_next) {
		node->node_parent->node_next = NULL;
	} else if(node == node->node_parent->node_inner) {
		node->node_parent->node_inner = NULL;
	} else {
		fprintf(stderr, "Node detached from a non-parent node!");
		abort();
	}

	node->node_parent = NULL;
}

void cs_chains_init(struct ChainsArray* app) {
	app->arr = malloc(sizeof(CSNode*) * 4);
	app->cap = 4;
	app->count = 0;
}

void cs_chains_append(struct ChainsArray* app, CSNode* chain) {
	if (app->arr == NULL || app->count == 0 || app->cap == 0) {
		cs_chains_init(app);
	}

	app->arr[app->count] = chain;
	app->count++;

	if (app->count >= app->cap) {
		void* new_memory = malloc(sizeof(CSNode*) * app->cap * 2);
		memcpy(new_memory, app->arr, app->cap * sizeof(CSNode*));
		free(app->arr);
		app->arr = new_memory;
		app->cap *= 2;
	}
}

void cs_chains_remove(struct ChainsArray* app, CSNode* chain) {
	bool found = false;
	for(size_t i = 0; i < app->count; i++) {
		if(app->arr[i] == chain) found = true;
		if(found && i < app->count - 1) app->arr[i] = app->arr[i+1];
	}

	// memcpy all the things one index back, starting from index i + 1 ==> i
	//memcpy(app->arr + i, app->arr + i + 1, app->count - i - 1); // probably wrong, im doing it manually because it is easier to think
	if(found) app->count -= 1;
}

void cs_chains_clear(struct ChainsArray* app) {
	app->cap = 0;
	app->count = 0;
	free(app->arr);
	app->arr = NULL;
}

void cs_variables_init(struct VariablesArray* arr) {
	arr->arr = malloc(sizeof(CSVariable) * 4);
	arr->cap = 4;
	arr->count = 0;
}

void cs_variables_append(struct VariablesArray* arr, CSVariable variable) {
	if (arr->arr == NULL || arr->count == 0 || arr->cap == 0) {
		cs_variables_init(arr);
	}

	arr->arr[arr->count] = variable;
	arr->count++;

	if (arr->count >= arr->cap) {
		void* new_memory = malloc(sizeof(CSVariable) * arr->cap * 2);
		memcpy(new_memory, arr->arr, arr->cap * sizeof(CSVariable));
		free(arr->arr);
		arr->arr = new_memory;
		arr->cap *= 2;
	}
}

void cs_variables_remove(struct VariablesArray* arr, CSName variable) {
	bool shift = false;
	for(int i = 0; i < arr->count; i++) {
		if(!strcmp(arr->arr[i].name, variable)) shift = true;
		if(shift && i < arr->count - 1) arr->arr[i] = arr->arr[i+1];
	}
	if(shift) {
		arr->count--;
		arr->arr[arr->count] = (CSVariable){0};
	}
}

void cs_variables_clear(struct VariablesArray* arr) {
	arr->cap = 0;
	arr->count = 0;
	free(arr->arr);
	arr->arr = NULL;
}

bool cs_variables_exists(struct VariablesArray* arr, CSName variable) {
	bool exists = false;
	for(int i = 0; i < arr->count; i++) {
		if(!strcmp(arr->arr[i].name, variable)) exists = true;
	}
	return exists;
}


void cs_stack_push(struct Executor* exe, CSNode* node) {
	exe->stack.stack[exe->stack.top++] = node;
}

CSNode* cs_stack_pop(struct Executor* exe) {
	if(exe->stack.top > 0) return exe->stack.stack[--exe->stack.top];
	else return NULL;
}

CSNode* cs_stack_peek(struct Executor* exe) {
	if(exe->stack.top > 0) return exe->stack.stack[exe->stack.top - 1];
	else return NULL;
}

void cs_export_chain(ControlScript* script, FILE* f, CSNode* node, int indent) {
	for(; node; node = node->node_next) {
		for(int i = 0; i < indent; i++) fprintf(f, "\t");
		char strdata[node->unit->data_len];
		memcpy(strdata, node->data, node->unit->data_len);
		fprintf(f, "%s,", node->unit->name);
		fwrite(strdata, 1, node->unit->data_len, f);
		fprintf(f, "\n");

		if(node->node_inner) {
			cs_export_chain(script, f, node->node_inner, indent + 1);
		}
	}
	fputc(0, f); //terminate chain with nullbyte
}

// false = error; true = no error. no node != error.
bool cs_load_next(ControlScript* script, FILE* f, CSNode** result, int indent) {
	// printf("load next:: off=%04zx ind=%d\n", ftell(f), indent);
	fpos_t p; fgetpos(f, &p);
	if(fgetc(f) == 0) {
		fsetpos(f, &p);
		*result = NULL;
		return true;
	} else {
		fsetpos(f, &p);
	}

	char indents[indent];
	{
		size_t j = 0;
		int c;
		while (j < sizeof(indents) && (c = fgetc(f)) != EOF && c == '\t') {
			indents[j++] = (char)c;
		}
		indents[j] = 0;
		if(indent != j) {
			fsetpos(f, &p);
			*result = NULL;
			return true;
		}
	}


	char name[64];
	{
		size_t j = 0;
		int c;
		while (j < sizeof(name) - 1 && (c = fgetc(f)) != EOF && c != ',' && c != '\n' && c !=0) {
			name[j++] = (char)c;
		}
		name[j] = 0;
	}

	for(size_t i = 0; i < sizeof(CS_ALL_INSTRUCTIONS)/sizeof(void*); i++) {
		if(strcmp(CS_ALL_INSTRUCTIONS[i]->name, name)) continue;
		char strdata[CS_ALL_INSTRUCTIONS[i]->data_len];
		{
			size_t j = 0;
			int c;
			while (j < sizeof(strdata) && (c = fgetc(f)) != EOF) {
				strdata[j++] = (char)c;
			}
			if(j != sizeof(strdata)) return false;
			c = fgetc(f);
			if(c != '\n') return false;
		}

		CSNode* node = CS_ALL_INSTRUCTIONS[i]->create(NULL);
		memcpy(node->data, strdata, CS_ALL_INSTRUCTIONS[i]->data_len);
		*result = node;
		return true;
	}

	*result = NULL;
	return true;
}

bool cs_load_chain(ControlScript* script, FILE* f, CSNode** result, int indent) {
	// printf("loading chain ind=%d\n",indent);
	CSNode* root;
	if(!cs_load_next(script, f, &root, indent)) return false;
	if(root == NULL) {
		*result = NULL;
		return true;
	}

	*result = root;

	CSNode* node = root;
	do {
		CSNode* temp;
		if(!cs_load_chain(script, f, &temp, indent + 1)) {
			*result = NULL;
			return false;
		}
		node->node_inner = temp;
		if(!cs_load_next(script, f, &temp, indent)) {
			*result = NULL;
			return false;
		}
		node->node_next = temp;

		if(node->node_inner) node->node_inner->node_parent = node;
		if(node->node_next) node->node_next->node_parent = node;
		node = node->node_next;

	} while(node != NULL);

	// printf("chain success ind=%d\n",indent);
	assert(fgetc(f) == 0);
	return true;
}

bool cs_load(ControlScript* script, FILE* imported) {
	// memory leak!!
	cs_chains_clear(&script->chains);
	cs_variables_clear(&script->variables);

	if(imported == NULL) return false;
	int read_version = 0;
	size_t chain_count = 0;
	size_t var_count = 0;
	fscanf(imported, "#vtz%03d\n", &read_version);

	if(read_version != CS_LANG_VERSION) goto err;

	fscanf(imported, "%zu\n", &var_count);

	char line[CS_NAME_LEN];
	for(size_t i = 0; i < var_count; i++) {
		CSVariable var = {0};
		fgets(line, CS_NAME_LEN, imported);

		char *space = strchr(line, ' ');
		if (space) {
			*space = '\0';
			strcpy(var.name, line);
			strcpy(var.unit, space + 1);
			var.unit[strcspn(var.unit, "\n")] = '\0';
		} else {
			strcpy(var.name, line);
			var.name[strcspn(var.name, "\n")] = '\0';
			var.unit[0] = '\0';
		}

		cs_variables_append(&script->variables, var);
	}


	fscanf(imported, "%zu\n", &chain_count);
	// printf("load %zu chains\n", chain_count);
	for(size_t i = 0; i < chain_count; i++) {
		ImVec2 node_pos;
		fscanf(imported, "%f;%f\n", &node_pos.x, &node_pos.y);
		CSNode* ptr;
		if(!cs_load_chain(script, imported, &ptr, 0)) goto err;

		if(ptr) {
			ptr->_pos = node_pos;
			cs_chains_append(&script->chains, ptr);
		} else {
			goto err;
		}
	}

err:
	return false;
}

void cs_export(ControlScript* script, FILE* exported) {
	fprintf(exported, "#vtz%03d\n", CS_LANG_VERSION);

	size_t var_count = 0;
	for(size_t i = 0; i < script->variables.count; i++) {
		if(!script->variables.arr[i].external) var_count++;
	}

	fprintf(exported, "%zu\n", var_count);
	for(size_t i = 0; i < script->variables.count; i++) {
		CSVariable var = script->variables.arr[i];
		if(var.external) continue;
		fprintf(exported,"%s %s\n",var.name, var.unit);
	}
	fprintf(exported, "%zu\n", script->chains.count);
	for(size_t i = 0; i < script->chains.count; i++) {
		CSNode* node = script->chains.arr[i];
		fprintf(exported, "%f;%f\n", node->_pos.x, node->_pos.y);
		cs_export_chain(script, exported, node, 0);
		fprintf(exported,"\n");
	}
}


float cs_get_value(struct Script* script, struct ValueProvider* provider) {
	switch(provider->type) {
		case VariableProviderType_CONST: {
			return provider->value;
		} break;
		case VariableProviderType_VAR: {
			return cs_get_variable(script, provider->variable);
		} break;
	}

	return NAN;
}

float cs_get_variable(struct Script* script, CSName variable) {
	CSVariable* vv = cs_get_variable_ref(script, variable);

	if(vv)
		return vv->value;
	else
		return NAN;
}

// todo: dictionary impl
CSVariable* cs_get_variable_ref(struct Script* script, CSName variable) {
	for(int i = 0; i < script->variables.count; i++) {
		if(!strcmp(script->variables.arr[i].name, variable)) return &script->variables.arr[i];
	}
	return NULL;
}

bool cs_get_condition(struct Script* script, struct Condition* condition) {
	float lhs = cs_get_value(script, &condition->lhs);
	float rhs = cs_get_value(script, &condition->rhs);

	switch(condition->operator) {
		case 0:
			return lhs < rhs;
		case 1:
			return fabs(lhs - rhs) < 0.002; // epsilon
		case 2:
			return lhs > rhs;
	}

	return false;
}

float cs_get_expression(struct Script* script, struct Expression* expr) {
	int val_ct = expr->count;

    // Load all values first
    float values[4];
    for (int i = 0; i < val_ct; i++) {
        values[i] = cs_get_value(script, &expr->vals[i]);
    }

    char ops[4];
    for (int i = 0; i < val_ct - 1; i++) {
        ops[i] = expr->operators[i];
    }

    int op_ct = val_ct - 1;
    for (int i = 0; i < op_ct; i++) {
        if (ops[i] == 3 || ops[i] == 4) {
            float a = values[i];
            float b = values[i + 1];

            float result;
            if (ops[i] == 3)
                result = a * b;
            else {
                if (b == 0) return NAN;  // safe guard
                result = a / b;
            }

            values[i] = result;
            for (int j = i + 1; j < val_ct - 1; j++)
                values[j] = values[j + 1];

            for (int j = i; j < op_ct - 1; j++)
                ops[j] = ops[j + 1];

            val_ct--;
            op_ct--;
            i--; // Recheck same index
        }
    }

    for (int i = 0; i < op_ct; i++) {
        if (ops[i] == 1 || ops[i] == 2) {
            float a = values[i];
            float b = values[i + 1];
            float result = (ops[i] == 1) ? (a + b) : (a - b);

            values[i] = result;

            for (int j = i + 1; j < val_ct - 1; j++)
                values[j] = values[j + 1];
            for (int j = i; j < op_ct - 1; j++)
                ops[j] = ops[j + 1];

            val_ct--;
            op_ct--;
            i--;
        }
    }

    for (int i = 0; i < op_ct; i++) {
        if (ops[i] == 5 || ops[i] == 6 || ops[i] == 7) {

            float a = values[i];
            float b = values[i + 1];

            int result = 0;
            if (ops[i] == 5)      result = (a < b);
            else if (ops[i] == 7) result = (a > b);
            else if (ops[i] == 6) result = (fabs(a-b) < 0.002);

            values[i] = (float)result;

            for (int j = i + 1; j < val_ct - 1; j++)
                values[j] = values[j + 1];
            for (int j = i; j < op_ct - 1; j++)
                ops[j] = ops[j + 1];

            val_ct--;
            op_ct--;
            i--;
        }
    }

    return values[0];
}

void cs_set_variable(struct Script* script, CSName variable, float value) {
	CSVariable* vv = cs_get_variable_ref(script, variable);

	if(vv)
		vv->value = value;
}


void cs_nprintf(struct Script* script, char* filled, int filled_len, char* format) {
	char varname[CS_NAME_LEN] = {0};
	bool read_varname = false;
	int ptr = 0;
	int vn_ptr = 0;

	for(int i = 0;; i++) {
		if(ptr >= filled_len) break;

		if(read_varname) {
			if(format[i] == '$' || format[i] == 0) {
				// find the value of variable vn
				char varvalue[16] = {0};
				float value = cs_get_variable(script, varname);
				snprintf(varvalue, 16, "%g", value);
				for(int j = 0; j < 16; j++) {
					if(varvalue[j] == '\0') break;
					filled[ptr++] = varvalue[j];
				}
				vn_ptr = 0;
				memset(varname, 0, sizeof(varname));
				read_varname = false;
			} else {
				varname[vn_ptr++] = format[i];
			}
		} else {
			if(format[i] == '$') {
				read_varname = true;
				continue;
			}

			if(format[i] == 0) break;
			filled[ptr++] = format[i];
		}

		if(format[i] == 0) break;
	}
	if(ptr < filled_len) filled[ptr] = 0;
}

#undef THREAD_FUNC
