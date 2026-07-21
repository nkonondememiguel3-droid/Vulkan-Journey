#pragma once

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glad/gl.h>

#include <iostream>
#include <string>

#include "linmath.h"

#include <cstdlib>
#include <cstddef>
#include <cstdio>

typedef struct Vertex
{
	vec2 pos;
	vec3 col;
} Vertex;

class MainWindow
{
public:
	MainWindow(const int window_width, const int window_height, const std::string& window_title);
	~MainWindow();

	// non-copyable: this class owns GLFW/GL resources and calls glfwTerminate()
	// in its destructor, so copying would lead to double-free / use-after-free.
	MainWindow(const MainWindow&) = delete;
	MainWindow& operator=(const MainWindow&) = delete;

	void run();

private:
	int _window_width;
	int _window_height;
	std::string _window_title;
	double _delta_time;

	GLFWwindow* _window;

	GLuint _program;
	GLint _mvp_location;
	GLint _time_location;
	GLuint _vertex_array;
	GLuint _vertex_buffer;

	// full-screen quad used to draw the animated background gradient.
	GLuint _bg_program;
	GLint _bg_time_location;
	GLuint _bg_vertex_array;
	GLuint _bg_vertex_buffer;

	// callbacks.
	static void report_error(int error_code, const char* error_description);
	static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);
	static void resize_callback(GLFWwindow* window, int width, int height);

	void handle_events();
	void handle_updates();
	void draw();

};