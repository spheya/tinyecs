#pragma once

#include <cstddef>
#include <vector>

#include <tinyecs/tinyecs.hpp>

#ifndef TINYECS_BENCHMARK
	#define GLFW_INCLUDE_NONE
	#include <GLFW/glfw3.h>

	#include "gl.h"
#endif

struct Transform {
	float x, y;
	float size;
};

struct Renderer {
	float r, g, b, a;
};

#ifdef TINYECS_BENCHMARK

class GraphicsContext {
public:
	GraphicsContext(GraphicsContext&) = delete;
	GraphicsContext& operator=(GraphicsContext&) = delete;
	GraphicsContext(GraphicsContext&&) = delete;
	GraphicsContext& operator=(GraphicsContext&&) = delete;
	~GraphicsContext() = default;

	GraphicsContext(const char* /*name*/) {}

	bool shouldClose() { return --m_ticks == 0; }
	void draw(const tinyecs::world& /*world*/) {}

private:
	size_t m_ticks = 600;
};

#else

class GraphicsContext {
private:
	struct Instance {
		Transform transform;
		Renderer renderer;
	};

public:
	GraphicsContext(GraphicsContext&) = delete;
	GraphicsContext& operator=(GraphicsContext&) = delete;
	GraphicsContext(GraphicsContext&&) = delete;
	GraphicsContext& operator=(GraphicsContext&&) = delete;

	GraphicsContext(const char* name) {
		glfwInit();
		glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
		glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
		glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
		m_window = glfwCreateWindow(960, 640, name, nullptr, nullptr); // NOLINT (cppcoreguidelines-prefer-member-initializer)
		glfwMakeContextCurrent(m_window);
		glfwSwapInterval(1);
		gladLoadGL(glfwGetProcAddress);

		glClearColor(0.0f, 0.0f, 0.0f, 0.0f);

		constexpr float vertices[] = { -0.5f, 0.5f, 0.5f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f };
		glGenVertexArrays(1, &m_vao);
		glBindVertexArray(m_vao);
		glGenBuffers(1, &m_vertexBuffer);
		glBindBuffer(GL_ARRAY_BUFFER, m_vertexBuffer);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
		glEnableVertexAttribArray(0);
		glGenBuffers(1, &m_instanceBuffer);
		glBindBuffer(GL_ARRAY_BUFFER, m_instanceBuffer);
		// NOLINTBEGIN (performance-no-int-to-ptr)
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Instance), reinterpret_cast<void*>(offsetof(Instance, transform.x)));
		glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Instance), reinterpret_cast<void*>(offsetof(Instance, transform.size)));
		glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(Instance), reinterpret_cast<void*>(offsetof(Instance, renderer)));
		// NOLINTEND
		glEnableVertexAttribArray(1);
		glEnableVertexAttribArray(2);
		glEnableVertexAttribArray(3);
		glVertexAttribDivisor(1, 1);
		glVertexAttribDivisor(2, 1);
		glVertexAttribDivisor(3, 1);

		constexpr const char* vertex_src = R"(#version 330 core
		    layout(location = 0) in vec2 vertex;
		    layout(location = 1) in vec2 position;
		    layout(location = 2) in float size;
		    layout(location = 3) in vec4 color;
			out vec4 col;
			out vec2 uv;
		    void main() {
				col = color;
				uv = vertex;
				vec2 p = 2.0 * (vertex * size + position) / vec2(960.0, 640.0);
				gl_Position = vec4(p, 0.0, 1.0);
			}
		)";
		GLuint vertex_shader = glCreateShader(GL_VERTEX_SHADER);
		glShaderSource(vertex_shader, 1, &vertex_src, nullptr);
		glCompileShader(vertex_shader);

		constexpr const char* fragment_src = R"(#version 330 core
		    out vec4 outColor;
			in vec4 col;
			in vec2 uv;
			void main() {
			    if(dot(uv,uv) > 0.25) discard;
			    outColor = col;
			}
		)";
		GLuint fragment_shader = glCreateShader(GL_FRAGMENT_SHADER);
		glShaderSource(fragment_shader, 1, &fragment_src, nullptr);
		glCompileShader(fragment_shader);

		m_program = glCreateProgram(); // NOLINT (cppcoreguidelines-prefer-member-initializer)
		glAttachShader(m_program, vertex_shader);
		glAttachShader(m_program, fragment_shader);
		glLinkProgram(m_program);
		glDeleteShader(vertex_shader);
		glDeleteShader(fragment_shader);
		glUseProgram(m_program);
	}

	~GraphicsContext() {
		glDeleteVertexArrays(1, &m_vao);
		glDeleteBuffers(1, &m_vertexBuffer);
		glDeleteBuffers(1, &m_instanceBuffer);
		glDeleteProgram(m_program);
		glfwDestroyWindow(m_window);
		glfwTerminate();
	}

	bool shouldClose() { return glfwWindowShouldClose(m_window); }

	void draw(const tinyecs::world& world) {
		m_instances.clear();
		world.each([&](const Renderer& renderer, const Transform& transform) { m_instances.emplace_back(transform, renderer); });

		glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(m_instances.size() * sizeof(Instance)), m_instances.data(), GL_DYNAMIC_DRAW);
		glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, GLsizei(m_instances.size()));
		glfwSwapBuffers(m_window);
		glfwPollEvents();
		glClear(GL_COLOR_BUFFER_BIT);
	}

private:
	GLFWwindow* m_window;
	GLuint m_vao = 0;
	GLuint m_vertexBuffer = 0;
	GLuint m_instanceBuffer = 0;
	GLuint m_program = 0;
	std::vector<Instance> m_instances;
};

#endif
