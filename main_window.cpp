#include "main_window.h"

namespace
{
	const Vertex vertices[3] =
	{
		{ { -0.6f, -0.4f }, { 1.f, 0.f, 0.f } },
		{ {  0.6f, -0.4f }, { 0.f, 1.f, 0.f } },
		{ {   0.f,  0.6f }, { 0.f, 0.f, 1.f } }
	};

	const char* vertex_shader_text =
		"#version 330\n"
		"uniform mat4 MVP;\n"
		"in vec3 vCol;\n"
		"in vec2 vPos;\n"
		"out vec3 color;\n"
		"out vec2 local_pos;\n"
		"void main()\n"
		"{\n"
		"    gl_Position = MVP * vec4(vPos, 0.0, 1.0);\n"
		"    color = vCol;\n"
		"    local_pos = vPos;\n"
		"}\n";

	// The triangle's fragment color is the color-inverse of the same layered
	// animation used for the background, sampled at the vertex's local position.
	// Where the background is bright, the triangle goes dark, and vice versa.
	const char* fragment_shader_text =
		"#version 330\n"
		"uniform float u_time;\n"
		"in vec3 color;\n"
		"in vec2 local_pos;\n"
		"out vec4 fragment;\n"
		"vec3 wave(vec2 p, float t)\n"
		"{\n"
		"    float r = 0.5 + 0.5 * cos(t + p.x * 6.0);\n"
		"    float g = 0.5 + 0.5 * sin(t + p.y * 6.0 + 2.0);\n"
		"    float b = 0.5 + 0.5 * cos(t * 0.7 + (p.x + p.y) * 3.0 + 4.0);\n"
		"    return vec3(r, g, b);\n"
		"}\n"
		"vec3 palette_lerp(float t)\n"
		"{\n"
		"    vec3 colors[4];\n"
		"    colors[0] = vec3(0.90, 0.20, 0.30);\n"
		"    colors[1] = vec3(0.20, 0.55, 0.90);\n"
		"    colors[2] = vec3(0.95, 0.80, 0.20);\n"
		"    colors[3] = vec3(0.25, 0.85, 0.45);\n"
		"    float scaled = mod(t, 4.0);\n"
		"    int i0 = int(floor(scaled));\n"
		"    int i1 = int(mod(float(i0) + 1.0, 4.0));\n"
		"    float blend = fract(scaled);\n"
		"    return mix(colors[i0], colors[i1], blend);\n"
		"}\n"
		"void main()\n"
		"{\n"
		"    vec3 pattern = wave(local_pos, u_time);\n"
		"    vec3 mood = palette_lerp(u_time * 0.25);\n"
		"    vec3 base = mix(pattern, mood, 0.5);\n"
		"    vec3 inverted = vec3(1.0) - base;\n"
		"    fragment = vec4(inverted * color, 1.0);\n"
		"}\n";

	// full-screen quad in clip space (two triangles), no MVP needed.
	const float bg_quad_vertices[12] =
	{
		-1.0f, -1.0f,
		 1.0f, -1.0f,
		-1.0f,  1.0f,
		 1.0f, -1.0f,
		 1.0f,  1.0f,
		-1.0f,  1.0f
	};

	const char* bg_vertex_shader_text =
		"#version 330\n"
		"in vec2 vPos;\n"
		"out vec2 v_uv;\n"
		"void main()\n"
		"{\n"
		"    gl_Position = vec4(vPos, 0.0, 1.0);\n"
		"    v_uv = vPos * 0.5 + 0.5;\n"
		"}\n";

	// animated color gradient: a cos()/sin() spatial wave blended with a
	// linearly-interpolated (mix()) crossfade between palette keyframe colors.
	const char* bg_fragment_shader_text =
		"#version 330\n"
		"uniform float u_time;\n"
		"in vec2 v_uv;\n"
		"out vec4 fragment;\n"
		"vec3 wave(vec2 p, float t)\n"
		"{\n"
		"    float r = 0.5 + 0.5 * cos(t + p.x * 6.0);\n"
		"    float g = 0.5 + 0.5 * sin(t + p.y * 6.0 + 2.0);\n"
		"    float b = 0.5 + 0.5 * cos(t * 0.7 + (p.x + p.y) * 3.0 + 4.0);\n"
		"    return vec3(r, g, b);\n"
		"}\n"
		"vec3 palette_lerp(float t)\n"
		"{\n"
		"    vec3 colors[4];\n"
		"    colors[0] = vec3(0.90, 0.20, 0.30);\n"
		"    colors[1] = vec3(0.20, 0.55, 0.90);\n"
		"    colors[2] = vec3(0.95, 0.80, 0.20);\n"
		"    colors[3] = vec3(0.25, 0.85, 0.45);\n"
		"    float scaled = mod(t, 4.0);\n"
		"    int i0 = int(floor(scaled));\n"
		"    int i1 = int(mod(float(i0) + 1.0, 4.0));\n"
		"    float blend = fract(scaled);\n"
		"    return mix(colors[i0], colors[i1], blend);\n"
		"}\n"
		"void main()\n"
		"{\n"
		"    vec3 pattern = wave(v_uv, u_time);\n"
		"    vec3 mood = palette_lerp(u_time * 0.25);\n"
		"    fragment = vec4(mix(pattern, mood, 0.5), 1.0);\n"
		"}\n";

	// Compiles a shader and logs the compile error, if any, to stderr.
	// Returns the shader id regardless (caller may still choose to abort/link).
	GLuint compile_shader(GLenum type, const char* source)
	{
		const GLuint shader = glCreateShader(type);
		glShaderSource(shader, 1, &source, nullptr);
		glCompileShader(shader);

		GLint success = GL_FALSE;
		glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
		if (!success)
		{
			char info_log[512];
			glGetShaderInfoLog(shader, sizeof(info_log), nullptr, info_log);
			fprintf(stderr, "ERROR: shader compilation failed: %s\n", info_log);
		}

		return shader;
	}
}

MainWindow::MainWindow(const int window_width, const int window_height, const std::string& window_title)
	:_window_width(window_width), _window_height(window_height), _window_title(window_title),
	_delta_time(0.0), _window(nullptr), _program(0), _mvp_location(-1), _time_location(-1),
	_vertex_array(0), _vertex_buffer(0), _bg_program(0), _bg_time_location(-1),
	_bg_vertex_array(0), _bg_vertex_buffer(0)
{
	if (!glfwInit())
	{
		fprintf(stderr, "ERROR: failed to initialize GLFW\n");
		exit(EXIT_FAILURE);
	}

	// set the opengl version and opengl profile to use.
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	// create the window.
	_window = glfwCreateWindow(_window_width, _window_height, _window_title.c_str(), nullptr, nullptr);
	if (_window == nullptr)
	{
		fprintf(stderr, "ERROR: failed to create GLFW window\n");
		glfwTerminate();
		exit(EXIT_FAILURE);
	}
	glfwMakeContextCurrent(_window);

	gladLoadGL(glfwGetProcAddress);
	glfwSwapInterval(1);

	// set the window callbacks.
	glfwSetErrorCallback(report_error);
	glfwSetWindowUserPointer(_window, this);
	glfwSetKeyCallback(_window, key_callback);
	glfwSetFramebufferSizeCallback(_window, resize_callback);

	_delta_time = glfwGetTime();

	glGenBuffers(1, &_vertex_buffer);
	glBindBuffer(GL_ARRAY_BUFFER, _vertex_buffer);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

	const GLuint vertex_shader = compile_shader(GL_VERTEX_SHADER, vertex_shader_text);
	const GLuint fragment_shader = compile_shader(GL_FRAGMENT_SHADER, fragment_shader_text);

	_program = glCreateProgram();
	glAttachShader(_program, vertex_shader);
	glAttachShader(_program, fragment_shader);
	glLinkProgram(_program);

	GLint link_success = GL_FALSE;
	glGetProgramiv(_program, GL_LINK_STATUS, &link_success);
	if (!link_success)
	{
		char info_log[512];
		glGetProgramInfoLog(_program, sizeof(info_log), nullptr, info_log);
		fprintf(stderr, "ERROR: shader program linking failed: %s\n", info_log);
	}

	// the shaders are copied into the program at link time, so the
	// individual shader objects are no longer needed after this.
	glDeleteShader(vertex_shader);
	glDeleteShader(fragment_shader);

	_mvp_location = glGetUniformLocation(_program, "MVP");
	_time_location = glGetUniformLocation(_program, "u_time");
	const GLint vpos_location = glGetAttribLocation(_program, "vPos");
	const GLint vcol_location = glGetAttribLocation(_program, "vCol");

	glGenVertexArrays(1, &_vertex_array);
	glBindVertexArray(_vertex_array);
	glEnableVertexAttribArray(vpos_location);
	glVertexAttribPointer(vpos_location, 2, GL_FLOAT, GL_FALSE,
		sizeof(Vertex), (void*)offsetof(Vertex, pos));
	glEnableVertexAttribArray(vcol_location);
	glVertexAttribPointer(vcol_location, 3, GL_FLOAT, GL_FALSE,
		sizeof(Vertex), (void*)offsetof(Vertex, col));

	// set up the full-screen background gradient program and its quad.
	glGenBuffers(1, &_bg_vertex_buffer);
	glBindBuffer(GL_ARRAY_BUFFER, _bg_vertex_buffer);
	glBufferData(GL_ARRAY_BUFFER, sizeof(bg_quad_vertices), bg_quad_vertices, GL_STATIC_DRAW);

	const GLuint bg_vertex_shader = compile_shader(GL_VERTEX_SHADER, bg_vertex_shader_text);
	const GLuint bg_fragment_shader = compile_shader(GL_FRAGMENT_SHADER, bg_fragment_shader_text);

	_bg_program = glCreateProgram();
	glAttachShader(_bg_program, bg_vertex_shader);
	glAttachShader(_bg_program, bg_fragment_shader);
	glLinkProgram(_bg_program);

	GLint bg_link_success = GL_FALSE;
	glGetProgramiv(_bg_program, GL_LINK_STATUS, &bg_link_success);
	if (!bg_link_success)
	{
		char info_log[512];
		glGetProgramInfoLog(_bg_program, sizeof(info_log), nullptr, info_log);
		fprintf(stderr, "ERROR: background shader program linking failed: %s\n", info_log);
	}

	glDeleteShader(bg_vertex_shader);
	glDeleteShader(bg_fragment_shader);

	_bg_time_location = glGetUniformLocation(_bg_program, "u_time");
	const GLint bg_vpos_location = glGetAttribLocation(_bg_program, "vPos");

	glGenVertexArrays(1, &_bg_vertex_array);
	glBindVertexArray(_bg_vertex_array);
	glEnableVertexAttribArray(bg_vpos_location);
	glVertexAttribPointer(bg_vpos_location, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);

}

MainWindow::~MainWindow()
{
	glDeleteVertexArrays(1, &_vertex_array);
	glDeleteBuffers(1, &_vertex_buffer);
	glDeleteProgram(_program);

	glDeleteVertexArrays(1, &_bg_vertex_array);
	glDeleteBuffers(1, &_bg_vertex_buffer);
	glDeleteProgram(_bg_program);

	glfwDestroyWindow(_window);
	glfwTerminate();
}

void MainWindow::report_error(int error_code, const char* error_description)
{
	(void)error_code;
	fprintf(stderr, "ERROR: %s\n", error_description);
}

void MainWindow::key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	(void)scancode;
	(void)mods;
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GLFW_TRUE);
}

void MainWindow::resize_callback(GLFWwindow* window, int width, int height)
{
	auto* self = static_cast<MainWindow*>(glfwGetWindowUserPointer(window));
	if (self != nullptr)
	{
		self->_window_width = width;
		self->_window_height = height;
	}
	std::cout << "new window dimension: (" << width << ", " << height << ")\n";
}

void MainWindow::run()
{
	while (!glfwWindowShouldClose(_window))
	{
		// handle events.
		handle_events();

		// handle updates.
		handle_updates();

		// draw.
		draw();
	}
}

void MainWindow::handle_events()
{
	glfwPollEvents();
}

void MainWindow::handle_updates()
{
	// ...
}

void MainWindow::draw()
{
	glfwGetFramebufferSize(_window, &_window_width, &_window_height);
	const float ratio = _window_width / (float)_window_height;

	glViewport(0, 0, _window_width, _window_height);
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);

	const float time = (float)glfwGetTime();

	// background: full-screen quad with an animated sin/cos color gradient.
	glUseProgram(_bg_program);
	glUniform1f(_bg_time_location, time);
	glBindVertexArray(_bg_vertex_array);
	glDrawArrays(GL_TRIANGLES, 0, 6);

	// triangle: rotates as before, colored as the inverse of the background wave.
	mat4x4 m, p, mvp;
	mat4x4_identity(m);
	mat4x4_rotate_Z(m, m, time);
	mat4x4_ortho(p, -ratio, ratio, -1.f, 1.f, 1.f, -1.f);
	mat4x4_mul(mvp, p, m);

	glUseProgram(_program);
	glUniformMatrix4fv(_mvp_location, 1, GL_FALSE, (const GLfloat*)&mvp);
	glUniform1f(_time_location, time);
	glBindVertexArray(_vertex_array);
	glDrawArrays(GL_TRIANGLES, 0, 3);

	glfwSwapBuffers(_window);

}