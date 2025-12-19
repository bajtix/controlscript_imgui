#include <GLFW/glfw3.h>
#include <cimgui.h>
#include <cimgui_impl.h>
#include <stdio.h>

#include "application.h"
#include "../cs/cs_instructions.h"
#include "../cs/w_cseditor.h"

void h_error_callback(int err, const char* desc) {
	printf("An error occurred: %d\n", err);
	printf("%s\n", desc);
}

void h_gui_init_prelude(GLFWwindow** window, ImGuiContext** ctx, ImGuiIO** io) {
	*ctx = igCreateContext(NULL);
	glfwMakeContextCurrent(*window);
	ImGui_ImplGlfw_InitForOpenGL(*window, true);
	ImGui_ImplOpenGL3_Init("#version 330 core");
	*io = igGetIO_Nil();
}

void h_gui_update_prelude() {
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	igNewFrame();
}

inline void h_sleep(int millis) {
#ifdef _WIN32
	Sleep(millis); // Windows Sleep function takes milliseconds
#else
	usleep(millis * 1000); // usleep takes microseconds
#endif
}

int main() {
	if (!glfwInit()) {
		printf("Could not initialize!\n");
		return 1;
	}

	GLFWwindow* window;
	ImGuiContext* ctx;
	ImGuiIO* io;

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

	window = glfwCreateWindow(600, 400, "Control Script", NULL, NULL);
	h_gui_init_prelude(&window, &ctx, &io);

	Application app = {0};
	cs_init(&app.script);

	glViewport(0, 0, 800, 600);
	while (!glfwWindowShouldClose(window)) {
		glfwPollEvents();

		h_gui_update_prelude();

		igBegin("Editor", NULL, ImGuiWindowFlags_NoBringToFrontOnFocus);
		w_cs_editor("Control Script", &app.script, (ImVec2){0});
		igEnd();

		igBegin("Program", NULL, 0);
		if(igButton("Start", V2(igGetWindowWidth() - 16, 0))) {
			cs_event(&app.script, (struct Application*)&app, &CSEventHandler_cs_start);
		}
		if(igButton("Stop", V2(igGetWindowWidth() - 16, 0))) {
			cs_stop(&app.script, (struct Application*)&app);
		}
		if(igButton("Save", V2(igGetWindowWidth() - 16, 0))) {
			FILE* f = fopen("save.s", "w");
			cs_export(&app.script, f);
			fclose(f);
		}
		if(igButton("Load", V2(igGetWindowWidth() - 16, 0))) {
			FILE* f = fopen("save.s", "r");
			if(f) {
				cs_load(&app.script, f);
				fclose(f);
			}
		}
		igEnd();

		int width, height;
		glfwGetWindowSize(window, &width, &height);
		glViewport(0, 0, width, height);
		glClear(GL_COLOR_BUFFER_BIT);
		glClearColor(1, 1, 1, 1);
		igRender();
		ImGui_ImplOpenGL3_RenderDrawData(igGetDrawData());

		glfwSwapBuffers(window);
	}
	glfwTerminate();
}
