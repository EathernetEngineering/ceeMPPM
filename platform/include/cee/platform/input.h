/*
 * ceeMPPM
 * Copyright (C) 2025 Chloe Eather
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

#ifndef CEE_PLATFORM_INPUT_H_
#define CEE_PLATFORM_INPUT_H_

#include <cee/platform/gfx.h>
#include <cee/log/log.h>
#include <cee/core/ringbuffer.h>

#include <variant>

struct input_event;

namespace cee {
namespace platform {
	namespace event {
		enum class EventSource {
			Window = 0,
			Terminal,
			Evdev
		};

		enum KeyMods {
			MOD_NONE    = 0,
			MOD_SHIFT   = (1 <<  0),
			MOD_CAPS    = (1 <<  1),
			MOD_CTRL    = (1 <<  2),
			MOD_MOD1    = (1 <<  3),
			MOD_MOD2    = (1 <<  4),
			MOD_MOD3    = (1 <<  5),
			MOD_MOD4    = (1 <<  6),
			MOD_MOD5    = (1 <<  7),

			MOD_ALT     = MOD_MOD1,

			VMOD_ALT    = (1 <<  8),
			VMOD_HYPER  = (1 <<  9),
			VMOD_LEVEL3 = (1 << 10),
			VMOD_LEVEL5 = (1 << 11),
			VMOD_META   = (1 << 12),
			VMOD_NUM    = (1 << 13),
			VMOD_SCROLL = (1 << 14),
			VMOD_SUPER  = (1 << 15)
		};

		struct MouseMoved {
			EventSource source;
			int32_t x, y;
		};

		struct MouseMovedAbs {
			EventSource source;
			int32_t x, y;
			int32_t xMin, xMax, yMmin, yMax;
		};

		struct MouseButtonDown {
			EventSource source;
			uint32_t button;
		};

		struct MouseButtonUp {
			EventSource source;
			uint32_t button;
		};

		struct MouseScrolled {
			EventSource source;
			int32_t x, y;
		};

		struct KeyDown {
			EventSource source;
			uint32_t keycode;
			KeyMods mods;
		};

		struct KeyTyped {
			EventSource source;
			uint32_t keycode;
			KeyMods mods;
			std::string utf8;
		};

		struct KeyUp {
			EventSource source;
			uint32_t keycode;
			KeyMods mods;
		};

		struct KeyRepeat {
			EventSource source;
			uint32_t keycode;
			KeyMods mods;
		};

		struct ApplicationExit {
			EventSource source;
		};

		struct ApplicationEnter {
			EventSource source;
		};

		struct ApplicationLeave {
			EventSource source;
		};

		struct ApplicationFocus {
			EventSource source;
		};

		struct ApplicationUnfocus {
			EventSource source;
		};
	}

	using Event = std::variant<event::MouseMoved,
		  event::MouseMovedAbs,
		  event::MouseButtonDown,
		  event::MouseButtonUp,
		  event::MouseScrolled,
		  event::KeyDown,
		  event::KeyTyped,
		  event::KeyUp,
		  event::KeyRepeat,
		  event::ApplicationExit,
		  event::ApplicationEnter,
		  event::ApplicationLeave,
		  event::ApplicationFocus,
		  event::ApplicationUnfocus>;

	template<typename T>
	concept IsEvent = std::is_same_v<T, event::MouseMoved> ||
		std::is_same_v<T, event::MouseMovedAbs> ||
		std::is_same_v<T, event::MouseButtonDown> ||
		std::is_same_v<T, event::MouseButtonUp> ||
		std::is_same_v<T, event::MouseScrolled> ||
		std::is_same_v<T, event::KeyDown> ||
		std::is_same_v<T, event::KeyTyped> ||
		std::is_same_v<T, event::KeyUp> ||
		std::is_same_v<T, event::KeyRepeat> ||
		std::is_same_v<T, event::ApplicationExit> ||
		std::is_same_v<T, event::ApplicationEnter> ||
		std::is_same_v<T, event::ApplicationLeave> ||
		std::is_same_v<T, event::ApplicationFocus> ||
		std::is_same_v<T, event::ApplicationUnfocus>;

	template<typename ...Ts>
	struct EventVisitor : Ts... { using Ts::operator()...; };

	template<typename ...Ts>
	EventVisitor(Ts...) -> EventVisitor<Ts...>;

	struct Device;

	class InputManager {
	private:
		struct Impl;
		static constexpr std::size_t EVENT_QUEUE_SIZE = 512;

	public:
		enum {
			KEY_STATE_RELEASE = 0,
			KEY_STATE_PRESS = 1,
			KEY_STATE_REPEAT = 2
		};

	public:
		InputManager(GraphicsContext *gfxContext, log::DispatcherRef logDispatcher);
		~InputManager();

		void Update();

		int HasEvents() const {
			return static_cast<int>(s_Events.Size());
		}

		Event Read() {
			return s_Events.Dequeue();
		}

		Event Peek() const {
			return s_Events.Peek();
		}

		void InitCursor(int64_t width, int64_t height,
			int channels, int channelSize,
			float xOffset, float yOffset,
			const void *pixels);
		void DrawCursor();

		void ShowCursor(bool val) { m_Cursor.show = val; }
		bool IsCursorShowing() const { return m_Cursor.show; }

		float GetCursorX() const { return m_Cursor.x; }
		float GetCursorY() const { return m_Cursor.y; }

		void SetCursorX(float val) {
			m_Cursor.x = std::clamp(val, 0.f, m_Cursor.availableX);
		}

		void SetCursorY(float val) {
			m_Cursor.y = std::clamp(val, 0.f, m_Cursor.availableY);
		}

		void MoveCursorX(float d) {
			m_Cursor.x = std::clamp(m_Cursor.x + d, 0.f, m_Cursor.availableX);
		}

		void MoveCursorY(float d) {
			m_Cursor.y = std::clamp(m_Cursor.y + d, 0.f, m_Cursor.availableY);
		}

		static InputManager &Get() { return *s_Instance; }

	private:
		int GetDevices();
		int NewDevice(const char *name);

		void InitDrmCursor(const void *pixels);
		void InitGlCursor(const void *pixels);
		void DrawDrmCursor();
		void DrawGlCursor();

		void HandleEvdevMouseEvent(const struct Device &dev, const struct input_event &e);
		void HandleEvdevKeyboardEvent(const struct Device &dev, const struct input_event &e);

	private:
		log::Logger m_Logger;
		GraphicsContext *m_GraphicsContext;
		RingBuffer<Event, EVENT_QUEUE_SIZE> s_Events;

		float m_Width, m_Height;

		struct Cursor {
			float x, y;
			float xOff, yOff;
			bool show, visible;

			float availableX, availableY;

			int width, height;
			uint32_t texId;
			uint32_t texShader;
			uint32_t uProj, uPos, uOff;
			uint32_t vbo;
		} m_Cursor;
		//files::BitmapFile m_CursorBitmap;

		std::unique_ptr<Impl> m_Impl;
		static InputManager *s_Instance;
	};
}
}

#endif
