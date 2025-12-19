#include <cimgui.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

#include "w_cseditor.h"
#include "cs_instructions.h"

///
ImRect _w_get_node_rect(ControlScript* script, const ImVec2 view_tl, const ImVec2 view_br, const CSNode* node);
void _w_draw_single_node(ControlScript* script, ImDrawList* gl, const ImVec2 view_tl, const ImVec2 view_br, CSNode* node, ImVec2* out_size);
void _w_draw_node_chain(ControlScript* script, ImDrawList* gl, const ImVec2 view_tl, const ImVec2 view_br, CSNode* node, ImVec2* out_size);
///

#define BACKGROUND_COLOR 0xFF483a3b
#define MOUSE_COLOR 0x88FFFFFF
#define LOCKED_COLOR 0x22FFFFFF

// beware: ugly UI code ahead!

void _w_draw_single_node(ControlScript* script, ImDrawList* gl, const ImVec2 view_tl, const ImVec2 view_br, CSNode* node, ImVec2* out_size) {
	if(node == NULL) return;
	ImVec2 created_size = {0};

	ImRect rect = _w_get_node_rect(script, view_tl, view_br, node);
	ImVec2 node_tl = rect.Min,
		   node_br = rect.Max;

	static const float node_inner_tab = 45;
	static const float node_bottom_margin = 12;
	static const float node_notch_width = 50;
	static const float node_notch_height = 7;

#define MAYBE if(gl)
	CSExecutor* exec = cs_executors_find_executor(&script->executors, node);
	switch(node->type) {
		case CSNode_EventHandler: {
			MAYBE {
				ImDrawList_AddRectFilled(gl, node_tl, node_br, node->unit->color, 0, 0);
				if(node->node_next) ImDrawList_AddConvexPolyFilled(gl, (ImVec2*)&(ImVec2[]){
						{ node_tl.x, node_br.y },
						{ node_tl.x + node_notch_width / 2, node_br.y + node_notch_height },
						{ node_tl.x + node_notch_width, node_br.y },
				}, 3, node->unit->color);

				if(exec != NULL && exec->current_event_handler == node) ImDrawList_AddCircle(gl, V2(node_br.x + 20, (node_tl.y + node_br.y) / 2), 10, node->unit->color, 16, 6);
			}
			created_size.y += node->unit->size.y + node_bottom_margin;
			if(created_size.x < node->unit->size.x) created_size.x = node->unit->size.x;
		} break;
		case CSNode_Instruction: {
			MAYBE {
				ImDrawList_AddRectFilled(gl, node_tl, node_br, node->unit->color, 0, 0);

				if(node->node_parent) ImDrawList_AddConcavePolyFilled(gl, (ImVec2*)&(ImVec2[]){
						{ node_tl.x, node_tl.y - node_notch_height },
						{ node_tl.x + node_notch_width / 2, node_tl.y },
						{ node_tl.x + node_notch_width, node_tl.y - node_notch_height },
						{ node_br.x, node_tl.y - node_notch_height },
						{ node_br.x, node_tl.y },
						{ node_tl.x, node_tl.y },

				}, 6, node->unit->color);

				if(node->node_next) ImDrawList_AddConvexPolyFilled(gl, (ImVec2*)&(ImVec2[]){
						{ node_tl.x, node_br.y },
						{ node_tl.x + node_notch_width / 2, node_br.y + node_notch_height },
						{ node_tl.x + node_notch_width, node_br.y },
				}, 3, node->unit->color);

				if(exec != NULL && exec->current_instruction == node) ImDrawList_AddCircle(gl, V2(node_br.x + 20, (node_tl.y + node_br.y) / 2), 10, node->unit->color, 16, 6);
			}
			created_size.y += node->unit->size.y + node_bottom_margin;
			if(created_size.x < node->unit->size.x) created_size.x = node->unit->size.x;

		} break;
		case CSNode_FlowController: {
			MAYBE {
				ImDrawList_AddRectFilled(gl, node_tl, node_br, node->unit->color, 0, 0);

				if(node->node_parent) ImDrawList_AddConcavePolyFilled(gl, (ImVec2*)&(ImVec2[]){
						{ node_tl.x, node_tl.y - node_notch_height },
						{ node_tl.x + node_notch_width / 2, node_tl.y },
						{ node_tl.x + node_notch_width, node_tl.y - node_notch_height },
						{ node_br.x, node_tl.y - node_notch_height },
						{ node_br.x, node_tl.y },
						{ node_tl.x, node_tl.y },

				}, 6, node->unit->color);

				if(node->node_inner) ImDrawList_AddConvexPolyFilled(gl, (ImVec2*)&(ImVec2[]){
						{ node_tl.x + node_inner_tab, node_br.y },
						{ node_tl.x + node_inner_tab + node_notch_width / 2, node_br.y + node_notch_height },
						{ node_tl.x + node_inner_tab + node_notch_width, node_br.y },
				}, 3, node->unit->color);

				if(exec != NULL && exec->current_flow_controller == node) ImDrawList_AddCircle(gl, V2(node_br.x + 20, (node_tl.y + node_br.y) / 2), 10, node->unit->color, 16, 6);
			}
			created_size.y += node->unit->size.y + node_bottom_margin;
			if(created_size.x < node->unit->size.x) created_size.x = node->unit->size.x;

			ImVec2 subchain_size = (ImVec2){0};
			if(node->node_inner != NULL) {
				node->node_inner->_pos.x = node->_pos.x + node_inner_tab;
				node->node_inner->_pos.y = node->_pos.y + node->unit->size.y + node_bottom_margin;
				_w_draw_node_chain(script, gl, view_tl, view_br, node->node_inner, &subchain_size);

				created_size.y += subchain_size.y;
				if(created_size.x < subchain_size.x + node_inner_tab) created_size.x = subchain_size.x + node_inner_tab;
			}

			MAYBE {
				ImDrawList_AddRectFilled(gl, V2(node_tl.x, node_br.y + node_bottom_margin + subchain_size.y), V2(node_br.x, node_br.y + node_bottom_margin + subchain_size.y + 2 * node_bottom_margin), node->unit->color, 0, 0);
				ImDrawList_AddRectFilled(gl, V2(node_tl.x, node_br.y), V2(node_tl.x + node_inner_tab / 2, node_br.y + node_bottom_margin + subchain_size.y), node->unit->color, 0, 0);


				if(node->node_next) ImDrawList_AddConvexPolyFilled(gl, (ImVec2*)&(ImVec2[]){
						{ node_tl.x, node_br.y + 3 * node_bottom_margin + subchain_size.y },
						{ node_tl.x + node_notch_width / 2, node_br.y + 3 * node_bottom_margin + subchain_size.y + node_notch_height },
						{ node_tl.x + node_notch_width, node_br.y + 3 * node_bottom_margin + subchain_size.y },
				}, 3, node->unit->color);
			}

			created_size.y += node->unit->size.y * 0.5 + node_bottom_margin;
		} break;
	}
	*out_size = created_size;
	if(gl == NULL) return;
#undef MAYBE

	ImDrawList_PushClipRect(gl, node_tl, node_br, true);

	igItemSize_Vec2((ImVec2){0}, 0); // fixes an annoying imgui behaviour (bug?)
	igSetCursorScreenPos(V2(node_tl.x + 8, node_tl.y + 8));
	igBeginGroup();
	igAlignTextToFramePadding();
	igPushID_Ptr(node->data);
	node->unit->display(script, node->data);
	igPopID();
	igEndGroup();

	ImDrawList_PopClipRect(gl);

}

void _w_draw_node_chain(ControlScript* script, ImDrawList* gl, const ImVec2 view_tl, const ImVec2 view_br, CSNode* node, ImVec2* out_size) {
	if(node == NULL) return;

	ImVec2 created_size = (ImVec2){0};
	ImVec2 chain_origin = node->_pos;

	for(; node; node = node->node_next) {
		ImVec2 created;
		_w_draw_single_node(script, gl, view_tl, view_br, node, &created);

		if(created.x > created_size.x) created_size.x = created.x;
		created_size.y += created.y;
		if(node->node_next != NULL) {
			node->node_next->_pos.x = chain_origin.x;
			node->node_next->_pos.y = chain_origin.y + created_size.y;
		}
	}

	if(out_size != NULL) *out_size = created_size;
}

ImRect _w_get_node_rect(ControlScript* script, const ImVec2 view_tl, const ImVec2 view_br, const CSNode* node) {
	ImVec2 node_tl = V2(view_tl.x - script->_view.x + node->_pos.x, view_tl.y - script->_view.y + node->_pos.y),
		   node_br = V2(view_tl.x - script->_view.x + node->_pos.x + node->unit->size.x, view_tl.y - script->_view.y + node->_pos.y + node->unit->size.y);
	return (ImRect) {
		.Min = node_tl,
		.Max = node_br
	};
}

void _w_mouse_node_chain(ControlScript* script, ImDrawList* gl, const ImVec2 view_tl, const ImVec2 view_br, CSNode* node) {
	ImVec2 mouse; igGetMousePos(&mouse);
	for(; node; node = node->node_next) {
		ImRect rect = _w_get_node_rect(script, view_tl, view_br, node);
		ImVec2 node_tl = rect.Min,
			   node_br = rect.Max;

		if(script->_dragged == NULL) {
			if(igGetMouseCursor() == ImGuiMouseCursor_Arrow && mouse.x >= node_tl.x && mouse.x <= node_br.x && mouse.y >= node_tl.y && mouse.y <= node_br.y) {
				igSetMouseCursor(ImGuiMouseCursor_Hand);
				if(igIsMouseClicked_Bool(ImGuiMouseButton_Right, false)) {
					script->_dragged = node;
					script->_dragged_offset = V2(node_tl.x - mouse.x, node_tl.y - mouse.y);
					cs_node_detach(node);
					cs_chains_remove(&script->chains, node);
				} else if(igIsMouseClicked_Bool(ImGuiMouseButton_Middle, false)) {
					script->_selected = node;
					igOpenPopup_Str("node_rightclick", 0);
					goto skip;

					if(node->node_next != NULL) {
						cs_chains_append(&script->chains, node->node_next);
						cs_node_detach(node->node_next);
					}

					cs_node_detach(node);
					cs_chains_remove(&script->chains, node);
					// memory leak!!
				}
			}
		} else if(script->_dragged == node) {
			node->_pos.x = mouse.x + script->_view.x + script->_dragged_offset.x - view_tl.x;
			node->_pos.y = mouse.y + script->_view.y + script->_dragged_offset.y - view_tl.y;
			if(igIsMouseReleased_Nil(ImGuiMouseButton_Right)) {
				cs_chains_append(&script->chains, script->_dragged);
				script->_dragged = NULL;
			}
		} else {
			if(script->_dragged->type == CSNode_EventHandler) goto skip; // cannot be attached to other nodes!

			if(node->type == CSNode_FlowController) {
				ImVec2 s;
				_w_draw_single_node(script, NULL, view_tl, view_br, node, &s);
				ImVec2 chain_br;
				ImVec2 chain_brp;
				chain_br.x = node_tl.x + s.x;
				chain_br.y = node_tl.y + s.y - node->unit->size.y / 2;

				chain_brp.x = chain_br.x;
				chain_brp.y = chain_br.y + node->unit->size.y / 2;

				if(mouse.x >= node_tl.x && mouse.x <= node_br.x && mouse.y >= node_tl.y + node->unit->size.y / 2 && mouse.y <= node_br.y) {
					ImDrawList_AddRect(gl, node_tl, node_br, MOUSE_COLOR, 0, 0, 5);
					if(igIsMouseReleased_Nil(ImGuiMouseButton_Right)) {
						cs_node_attach_inside(script->_dragged, node);
						script->_dragged = NULL;
					}
				}

				if(mouse.x >= node_tl.x && mouse.x <= chain_brp.x && mouse.y >= chain_br.y && mouse.y <= chain_brp.y) {
					ImDrawList_AddRect(gl, V2(node_tl.x, chain_br.y), chain_br, MOUSE_COLOR, 0, 0, 5);
					if(igIsMouseReleased_Nil(ImGuiMouseButton_Right)) {
						cs_node_attach_after(script->_dragged, node);
						script->_dragged = NULL;
					}
				}
			} else {
				if(mouse.x >= node_tl.x && mouse.x <= node_br.x && mouse.y >= node_tl.y + node->unit->size.y / 2 && mouse.y <= node_br.y) {
					ImDrawList_AddRect(gl, V2(node_tl.x, node_br.y), node_br, MOUSE_COLOR, 0, 0, 5);
					if(igIsMouseReleased_Nil(ImGuiMouseButton_Right)) {
						cs_node_attach_after(script->_dragged, node);
						script->_dragged = NULL;
					}
				}
			}
		}

skip:
		_w_mouse_node_chain(script, gl, view_tl, view_br, node->node_inner);
	}

}

void _w_push_compact() {
    ImGuiStyle* style = igGetStyle();
    igPushStyleVarY(ImGuiStyleVar_FramePadding, (float)(int)(style->FramePadding.y * 0.00f));
    igPushStyleVarY(ImGuiStyleVar_ItemSpacing, (float)(int)(style->ItemSpacing.y * 0.0f));
}

void _w_pop_compact() {
    igPopStyleVar(2);
}


void w_cs_draw_value_provider(ControlScript* script, CSValueProvider* provider, char* format, float w) {
	igPushID_Ptr(provider);

	if(igButton(provider->type ? "$" : "0", V2(30, 0))) provider->type = !provider->type;
	igSameLine(0, 0);
	igPushItemWidth(w - 35);
	switch(provider->type) {
		case VariableProviderType_CONST: {
			igInputFloat("##", &provider->value, 0.1, 1, format, 0);
		} break;
		case VariableProviderType_VAR: {
			w_cs_draw_variable_selector(script, provider->variable, true);
		} break;
	}
	igPopItemWidth();
	igPopID();
}

void w_cs_draw_variable_selector(ControlScript* script, CSName variable, bool externals) {
	CSVariable* vv = cs_get_variable_ref(script, variable);

	// todo: respect "externals"
	if(igBeginCombo("##s", vv->name, 0)) {
		for(unsigned int i = 0; i < script->variables.count; i++) {
			if(!externals && script->variables.arr[i].external) continue;

			if(script->variables.arr[i].name[0] == '\0') continue;
			char fullname[CS_NAME_LEN + 8] = {0};
			snprintf(fullname, sizeof(fullname), "%s [%s]", script->variables.arr[i].name, script->variables.arr[i].unit);
			if(igSelectable_Bool(fullname, !strcmp(variable, script->variables.arr[i].name), 0, (ImVec2){0}))
				strncpy(variable, script->variables.arr[i].name, CS_NAME_LEN);
		}

		igEndCombo();
	}
}

void w_cs_draw_condition(ControlScript* script, CSCondition* condition) {
	static char* operators[] = {
		"<", "=", ">"
	};

	w_cs_draw_value_provider(script, &condition->lhs, "%g", 200);
	igSameLine(0,5);
	igPushID_Ptr(condition);
	igPushItemWidth(64);
	if(igBeginCombo("##op", operators[condition->operator], 0)) {
		for(char i = 0; i < sizeof(operators)/sizeof(operators[0]); i++) {
			if(igSelectable_Bool(operators[i], condition->operator == i, 0, (ImVec2){0})) condition->operator = i;
		}
		igEndCombo();
	}
	igPopItemWidth();
	igSameLine(0,5);
	w_cs_draw_value_provider(script, &condition->rhs, "%g", 200);

	igSameLine(0, 5);
	igPopID();
}

void w_cs_draw_expression(ControlScript* script, CSExpression* expression) {
	static char* operators[] = {
		" ", "+", "-", "*", "/", "<", "=", ">"
	};
	igPushID_Ptr(expression);

	if(expression->count == 0) expression->count = 1;

	for(char i = 0; i < expression->count; i++) {
		igPushID_Int(i);
		igSameLine(0,5);
		w_cs_draw_value_provider(script, &expression->vals[i], "%g", 200);

		if(i >= 3) {
			igPopID();
			break;
		}
		igSameLine(0,5);
		igPushItemWidth(64);
		if(igBeginCombo("##op", operators[expression->operators[i]], 0)) {
			for(char j = 0; j < sizeof(operators)/sizeof(operators[0]); j++) {
				if(igSelectable_Bool(operators[j], expression->operators[i] == j, 0, (ImVec2){0})) expression->operators[i] = j;
			}
			igEndCombo();
		}
		igPopItemWidth();
		igPopID();

		if(expression->operators[i] != 0) expression->count = i + 2;
		else expression->count = i + 1;
	}

	igPopID();
}


void w_cs_editor(char* id, ControlScript* script, ImVec2 size) {
	if(script->_sidebar_on) {
		igBeginChild_Str("tabs", V2(script->_sidebar_width, size.y), 0, 0);
		if(igBeginTabBar("cstabs", 0)) {
			if(igBeginTabItem(CS_TEXT_BLOCKS, NULL, 0)) {
				for(size_t i = 0; i < sizeof(CS_ALL_INSTRUCTIONS) / sizeof(void*); i++) {
					igPushID_Int(i);
					igPushStyleColor_U32(ImGuiCol_Button, CS_ALL_INSTRUCTIONS[i]->color);
					igButton(CS_ALL_INSTRUCTIONS[i]->display_name, (ImVec2){0});
					if(igIsItemHovered(0) && igIsMouseClicked_Bool(ImGuiMouseButton_Right, false)) {
						script->_dragged = CS_ALL_INSTRUCTIONS[i]->create(NULL);
						script->_dragged_offset = V2(-20, -20);
					}
					igPopStyleColor(1);
					igPopID();
				}
				igEndTabItem();
			}

			if(igBeginTabItem(CS_TEXT_VARIABLES, NULL, 0)) {
				igBeginTable("vartable", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_SizingStretchProp, (ImVec2){0}, 0); {
					for(unsigned int i = 0; i < script->variables.count; i++) {
						igPushID_Int(i);
						igTableNextRow(0, 0);
						igTableNextColumn();
						_w_push_compact();
						if(script->variables.arr[i].external) {
							igText("∅");
						} else {
							if(igButton("✘", (ImVec2){0})) {
								cs_variables_remove(&script->variables, script->variables.arr[i].name);
							}
							// igSameLine(0,0);
							// if(igButton("R", (ImVec2){0})) {} // todo: rename variables
						}
						igTableNextColumn();
						igText("%s", script->variables.arr[i].name);
						igTableNextColumn();
						if(script->variables.arr[i].external) {
							igText("%g %s", script->variables.arr[i].value, script->variables.arr[i].unit);
						} else {
							igPushItemWidth(igGetColumnWidth(-1));
							igInputFloat("##", &script->variables.arr[i].value, 0.1, 1, "%g", 0);
							igPopItemWidth();
						}
						_w_pop_compact();
						igPopID();
					}

					igEndTable();
				}
				if(!script->_adding_var) {
					if(igButton("+", V2(script->_sidebar_width, 0))) {
						script->_adding_var = true;
					}
				} else {
					igPushItemWidth(script->_sidebar_width);
					igInputText("##var", script->_adding_vname, CS_NAME_LEN, ImGuiInputTextFlags_CharsNoBlank, 0, 0);
					igPopItemWidth();
					if(igButton(CS_TEXT_CONFIRM, V2(script->_sidebar_width / 2,0))) {
						if(strlen(script->_adding_vname) > 0 && !cs_variables_exists(&script->variables, script->_adding_vname)) {
							CSVariable var = {0};
							strncpy(var.name, script->_adding_vname, CS_NAME_LEN);
							cs_variables_append(&script->variables, var);
						} else {
							// todo: show error
						}
						memset(script->_adding_vname, 0, CS_NAME_LEN);
						script->_adding_var = false;
					}
					igSameLine(0,5);
					if(igButton(CS_TEXT_CANCEL, V2(script->_sidebar_width / 2,0))) {
						memset(script->_adding_vname, 0, CS_NAME_LEN);
						script->_adding_var = false;
					}
				}
				igEndTabItem();
			}

			igEndTabBar();
		}
		igEndChild();
		igSameLine(0,10);
	}

	igBeginChild_Str(id, size, 0, ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoScrollbar);
	ImDrawList* gl = igGetWindowDrawList();
	ImVec2 view_tl, view_br, backup_cursor;
	{
		ImVec2 wpos; igGetWindowPos(&wpos);
		ImVec2 wdim; igGetWindowSize(&wdim);
		ImVec2 cpos; igGetCursorPos(&cpos);
		ImVec2 spos = V2(igGetScrollX(), igGetScrollY());

		if(size.x <= 0) size.x = wdim.x - cpos.x - 8;
		if(size.y <= 0) size.y = wdim.y - cpos.y - 8;

		view_tl = V2(wpos.x + cpos.x - spos.x, wpos.y + cpos.y - spos.y);
		view_br = V2(view_tl.x + size.x, view_tl.y + size.y);
		backup_cursor = cpos;
	}

	ImDrawList_PushClipRect (gl, view_tl, view_br, true);
	ImDrawList_AddRectFilled(gl, view_tl, view_br, BACKGROUND_COLOR, 1, 0);

	// viewport dragging
	{
		ImVec2 mpos; igGetMousePos(&mpos);
		if(mpos.x > view_tl.x && mpos.x < view_br.x && mpos.y > view_tl.y && mpos.y < view_br.y) {
			if(igIsMouseClicked_Bool(ImGuiMouseButton_Middle, false)) {
				script->_view_stable.x = script->_view.x;
				script->_view_stable.y = script->_view.y;
			}

			ImVec2 drag_delta; igGetMouseDragDelta(&drag_delta, ImGuiMouseButton_Middle, 0.2f);
			script->_view.x = script->_view_stable.x - drag_delta.x;
			script->_view.y = script->_view_stable.y - drag_delta.y;

			if(igIsMouseReleased_Nil(ImGuiMouseButton_Middle)) {
				script->_view_stable.x = script->_view.x;
				script->_view_stable.y = script->_view.y;
			}

			for(int i = script->chains.count - 1; i >= 0; i--) {
				ImRect rect = _w_get_node_rect(script, view_tl, view_br, script->chains.arr[i]);

				ImDrawList_AddLine(gl, mpos, rect.Min, 0x11FFFFFF, 2 );
			}
		} else {
			script->_view_stable.x = script->_view.x;
			script->_view_stable.y = script->_view.y;
		}

	}

	// draw nodes
	igBeginDisabled(script->executing);
	for(int i = script->chains.count - 1; i >= 0; i--) {
		_w_draw_node_chain(script, gl, view_tl, view_br, script->chains.arr[i], NULL);
	}

	if(!script->executing) {
		_w_draw_node_chain(script, gl, view_tl, view_br, script->_dragged, NULL);
		for(int i = 0; i < script->chains.count; i++) {
			_w_mouse_node_chain(script, gl, view_tl, view_br, script->chains.arr[i]);
		}
		_w_mouse_node_chain(script,gl,view_tl,view_br, script->_dragged);


		if (igBeginPopup("node_rightclick", 0)) {
			igMenuItem_Bool(script->_selected->unit->display_name, NULL, false, false);
			if(igMenuItem_Bool(CS_TEXT_DELETE, NULL, false, true)) {
				CSNode* node = script->_selected;
				if(node->node_next != NULL) {
					cs_chains_append(&script->chains, node->node_next);
					cs_node_detach(node->node_next);
				}

				cs_node_detach(node);
				cs_chains_remove(&script->chains, node);
			}
			igEndPopup();
		}
	} else {
		ImDrawList_AddRectFilled(gl, view_tl, view_br, LOCKED_COLOR, 1, 0);
	}
	igEndDisabled();

	//

	ImDrawList_PopClipRect(gl);
	igSetCursorPos(backup_cursor);

	igSetCursorScreenPos(V2(view_tl.x - 2, view_tl.y + 8));
	if(igButton(CS_TEXT_MENU, (ImVec2){0})) script->_sidebar_on = !script->_sidebar_on;

	igEndChild();


	return;
}
