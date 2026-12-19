#version 460 core

layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_colour;

out vec3 v_colour;

void main() {
  gl_Position = vec4(a_pos, 1.0);
  v_colour = a_colour;
}