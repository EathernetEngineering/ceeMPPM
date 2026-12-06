/*
 * ceeMPPM
 * Copyright (C) 2026 Chloe Eather
 *
 * This program is free software: you can redistribute it and/or modify it under the
 * terms of the GNU General Public License as published by the Free Software
 * Foundation, either version 3 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY
 * WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more
 * details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef CEE_PLATFORM_CONSTANTS_H_
#define CEE_PLATFORM_CONSTANTS_H_

#include <string_view>

#include <linux/input-event-codes.h>

namespace cee {
namespace platform {
	constexpr std::string_view cursorVertShaderGlsl100 =
			"#version 100                        \n"
			"attribute vec2 aPos;                \n"
			"attribute vec2 aUV;                 \n"
			"                                    \n"
			"uniform mat4 uProj;                 \n"
			"uniform vec2 uCursorPos;            \n"
			"uniform vec2 uCursorOffset;         \n"
			"                                    \n"
			"varying vec2 vUV;                   \n"
			"                                    \n"
			"void main() {                       \n"
			"    vec2 pos = aPos + uCursorPos -  \n"
			"        uCursorOffset;              \n"
			"                                    \n"
			"    gl_Position = uProj *           \n"
			"        vec4(pos, 0.0, 1.0);        \n"
			"                                    \n"
			"    vUV = aUV;                      \n"
			"}                                   \n";

	constexpr std::string_view cursorFragShaderGlsl100 =
			"#version 100                        \n"
			"precision mediump float;            \n"
			"                                    \n"
			"uniform sampler2D uSampler;         \n"
			"                                    \n"
			"varying vec2 vUV;                   \n"
			"                                    \n"
			"void main() {                       \n"
			"	vec4 texel =                     \n"
			"       texture2D(uSampler, vUV);    \n"
			"                                    \n"
			"	gl_FragColor = texel;            \n"
			"}                                   \n";

	constexpr std::string_view cursorVertShaderGlsl320 =
			"#version 320 es                     \n"
			"layout (location = 0) in vec2 aPos; \n"
			"layout (location = 1) in vec2 aUV;  \n"
			"                                    \n"
			"uniform mat4 uProj;                 \n"
			"uniform vec2 uCursorPos;            \n"
			"uniform vec2 uCursorOffset;         \n"
			"                                    \n"
			"out vec2 vUV;                       \n"
			"                                    \n"
			"void main() {                       \n"
			"    vec2 pos = aPos + uCursorPos -  \n"
			"        uCursorOffset;              \n"
			"                                    \n"
			"    gl_Position = uProj *           \n"
			"        vec4(pos, 0.0, 1.0);        \n"
			"                                    \n"
			"    vUV = aUV;                      \n"
			"}                                   \n";

	constexpr std::string_view cursorFragShaderGlsl320 =
			"#version 320 es                     \n"
			"precision mediump float;            \n"
			"                                    \n"
			"in vec2 vUV;                        \n"
			"                                    \n"
			"uniform sampler2D uSampler;         \n"
			"                                    \n"
			"out vec4 fragColor;                 \n"
			"                                    \n"
			"void main() {                       \n"
			"	vec4 texel =                     \n"
			"       texture(uSampler, vUV);      \n"
			"                                    \n"
			"	fragColor = texel;               \n"
			"}                                   \n";

	constexpr int keyboardRequiredKeys[] = {
		KEY_ESC,
		KEY_1,
		KEY_2,
		KEY_3,
		KEY_4,
		KEY_5,
		KEY_6,
		KEY_7,
		KEY_8,
		KEY_9,
		KEY_0,
		KEY_MINUS,
		KEY_EQUAL,
		KEY_BACKSPACE,
		KEY_TAB,
		KEY_Q,
		KEY_W,
		KEY_E,
		KEY_R,
		KEY_T,
		KEY_Y,
		KEY_U,
		KEY_I,
		KEY_O,
		KEY_P,
		KEY_LEFTBRACE,
		KEY_RIGHTBRACE,
		KEY_ENTER,
		KEY_LEFTCTRL,
		KEY_A,
		KEY_S,
		KEY_D,
		KEY_F,
		KEY_G,
		KEY_H,
		KEY_J,
		KEY_K,
		KEY_L,
		KEY_SEMICOLON,
		KEY_APOSTROPHE,
		KEY_GRAVE,
		KEY_LEFTSHIFT,
		KEY_BACKSLASH,
		KEY_Z,
		KEY_X,
		KEY_C,
		KEY_V,
		KEY_B,
		KEY_N,
		KEY_M,
		KEY_COMMA,
		KEY_DOT,
		KEY_SLASH,
		KEY_LEFTALT,
		KEY_SPACE,
		KEY_CAPSLOCK,
		KEY_UP,
		KEY_LEFT,
		KEY_RIGHT,
		KEY_DOWN
	};
}
}

#endif

