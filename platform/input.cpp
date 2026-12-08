/*
 * ceeMPPM
 * Copyright (C) 2025 2026 Chloe Eather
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

#include <cee/platform/input.h>
#include <config.h>
#include <gfx_egl_x.h>
#include <constants.h>
#include <cee/core/except.h>

#include <cstdint>
#include <cstring>
#include <numeric>

#include <dirent.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <limits.h>
#include <sys/poll.h>
#include <termios.h>
#include <unistd.h>

#include <glad/gl.h>

#if CEE_PLATFORM_BUILD_DRM
#include <libevdev/libevdev.h>

#include <xkbcommon/xkbcommon.h>
#include <xkbcommon/xkbcommon-compose.h>
#endif

namespace cee {
namespace platform {
	enum class DeviceType {
		Keyboard = 0,
		Pointer
	};

	struct Device {
		std::string path;
		int fd;
		struct libevdev *dev;

		struct xkb_state *state;
		struct xkb_compose_state *composeState;

		float absXMin, absXMax, absYMin, absYMax;
		bool hasAbs;

		DeviceType type;
	};

	struct InputManager::Impl {
		termios defTerm;
		termios term;

		struct xkb_context *xkbContext;
		struct xkb_keymap *xkbKeymap;
		struct xkb_compose_table *xkbComposeTable;

		std::vector<Device> devices;
	};

	InputManager *InputManager::s_Instance = nullptr;

#if CEE_PLATFORM_BUILD_DRM
	constexpr uint32_t EVDEV_OFFSET = 8;

	static bool IsKeyboard(Device &dev) {
		if (libevdev_has_event_type(dev.dev, EV_KEY)) {
			for (int key : keyboardRequiredKeys)
				if (!libevdev_has_event_code(dev.dev, EV_KEY, key))
					return false;
		} else {
			return false;
		}

		return true;
	}

	static bool IsPointer(Device &dev) {
		static constexpr int requiredKeys[] = {
			BTN_LEFT,
			BTN_RIGHT,
			BTN_MIDDLE
		};


		bool hasScrollWheel = false, hasXY = false;
		if (libevdev_has_event_type(dev.dev, EV_KEY)) {
			for (int key : requiredKeys)
				if (!libevdev_has_event_code(dev.dev, EV_KEY, key))
					return false;
		}

		if (libevdev_has_event_type(dev.dev, EV_REL)) {
			if (libevdev_has_event_code(dev.dev, EV_REL, REL_X) &&
					libevdev_has_event_code(dev.dev, EV_REL, REL_Y))
				hasXY = true;

			if (libevdev_has_event_code(dev.dev, EV_REL, REL_WHEEL) ||
					libevdev_has_event_code(dev.dev, EV_REL, REL_WHEEL_HI_RES))
				hasScrollWheel = true;
		}
		dev.hasAbs = false;
		if (libevdev_has_event_type(dev.dev, EV_ABS)) {
			if (libevdev_has_event_code(dev.dev, EV_ABS, ABS_X) &&
					libevdev_has_event_code(dev.dev, EV_ABS, ABS_Y)) {
				hasXY = true;
				dev.absXMin = libevdev_get_abs_minimum(dev.dev, ABS_X);
				dev.absXMax = libevdev_get_abs_maximum(dev.dev, ABS_X);
				dev.absYMin = libevdev_get_abs_minimum(dev.dev, ABS_Y);
				dev.absYMax = libevdev_get_abs_maximum(dev.dev, ABS_Y);
				dev.hasAbs = true;
			}
		}

		return hasXY && hasScrollWheel;
	}

	static event::KeyMods GetActiveMods(const Device &dev) {
		event::KeyMods mods = event::MOD_NONE;

		if (xkb_state_mod_name_is_active(dev.state,
					XKB_MOD_NAME_SHIFT, XKB_STATE_MODS_EFFECTIVE) > 0)
			mods = static_cast<event::KeyMods>(mods | event::MOD_SHIFT);
		if (xkb_state_mod_name_is_active(dev.state,
					XKB_MOD_NAME_CAPS, XKB_STATE_MODS_EFFECTIVE) > 0)
			mods = static_cast<event::KeyMods>(mods | event::MOD_CAPS);
		if (xkb_state_mod_name_is_active(dev.state,
					XKB_MOD_NAME_CTRL, XKB_STATE_MODS_EFFECTIVE) > 0)
			mods = static_cast<event::KeyMods>(mods | event::MOD_CTRL);
		if (xkb_state_mod_name_is_active(dev.state,
					XKB_MOD_NAME_MOD1, XKB_STATE_MODS_EFFECTIVE) > 0)
			mods = static_cast<event::KeyMods>(mods | event::MOD_MOD1);
		if (xkb_state_mod_name_is_active(dev.state,
					XKB_MOD_NAME_MOD2, XKB_STATE_MODS_EFFECTIVE) > 0)
			mods = static_cast<event::KeyMods>(mods | event::MOD_MOD2);
		if (xkb_state_mod_name_is_active(dev.state,
					XKB_MOD_NAME_MOD3, XKB_STATE_MODS_EFFECTIVE) > 0)
			mods = static_cast<event::KeyMods>(mods | event::MOD_MOD3);
		if (xkb_state_mod_name_is_active(dev.state,
					XKB_MOD_NAME_MOD4, XKB_STATE_MODS_EFFECTIVE) > 0)
			mods = static_cast<event::KeyMods>(mods | event::MOD_MOD4);
		if (xkb_state_mod_name_is_active(dev.state,
					XKB_MOD_NAME_MOD5, XKB_STATE_MODS_EFFECTIVE) > 0)
			mods = static_cast<event::KeyMods>(mods | event::MOD_MOD5);
		if (xkb_state_mod_name_is_active(dev.state,
					XKB_VMOD_NAME_ALT, XKB_STATE_MODS_EFFECTIVE) > 0)
			mods = static_cast<event::KeyMods>(mods | event::VMOD_ALT);
		if (xkb_state_mod_name_is_active(dev.state,
					XKB_VMOD_NAME_HYPER, XKB_STATE_MODS_EFFECTIVE) > 0)
			mods = static_cast<event::KeyMods>(mods | event::VMOD_HYPER);
		if (xkb_state_mod_name_is_active(dev.state,
					XKB_VMOD_NAME_LEVEL3, XKB_STATE_MODS_EFFECTIVE) > 0)
			mods = static_cast<event::KeyMods>(mods | event::VMOD_LEVEL3);
		if (xkb_state_mod_name_is_active(dev.state,
					XKB_VMOD_NAME_LEVEL5, XKB_STATE_MODS_EFFECTIVE) > 0)
			mods = static_cast<event::KeyMods>(mods | event::VMOD_LEVEL5);
		if (xkb_state_mod_name_is_active(dev.state,
					XKB_VMOD_NAME_META, XKB_STATE_MODS_EFFECTIVE) > 0)
			mods = static_cast<event::KeyMods>(mods | event::VMOD_META);
		if (xkb_state_mod_name_is_active(dev.state,
					XKB_VMOD_NAME_NUM, XKB_STATE_MODS_EFFECTIVE) > 0)
			mods = static_cast<event::KeyMods>(mods | event::VMOD_NUM);
		if (xkb_state_mod_name_is_active(dev.state,
					XKB_VMOD_NAME_SCROLL, XKB_STATE_MODS_EFFECTIVE) > 0)
			mods = static_cast<event::KeyMods>(mods | event::VMOD_SCROLL);
		if (xkb_state_mod_name_is_active(dev.state,
					XKB_VMOD_NAME_SUPER, XKB_STATE_MODS_EFFECTIVE) > 0)
			mods = static_cast<event::KeyMods>(mods | event::VMOD_SUPER);

		return mods;
	}

	static int GetKeycodeUtf8(const Device &dev, xkb_keycode_t kc, std::string &out) {
		std::string buffer;
		int size = xkb_state_key_get_utf8(dev.state, kc, NULL, 0) + 1;
		if (size <= 1)
			return 0;

		buffer.resize(size);
		xkb_state_key_get_utf8(dev.state, kc, buffer.data(), size);

		out = std::move(buffer);

		return size;
	}
#endif

	InputManager::InputManager(GraphicsContext *gfxContext, log::DispatcherRef logDispatcher)
	 : m_Logger("Input", logDispatcher), m_GraphicsContext(gfxContext) {
		int ret;

		m_Logger.SetLevel(log::Level::Trace);

		if (s_Instance)
			throw core::UsageError("Only one instance of cee::platform::InputManager is allowed");

		s_Instance = this;

		m_Impl = std::make_unique<Impl>();

		tcgetattr(fileno(stdin), &m_Impl->defTerm);
		memcpy(&m_Impl->term, &m_Impl->defTerm, sizeof(termios));

		m_Impl->term.c_lflag &= ~(ECHO | ICANON);
		tcsetattr(fileno(stdin), TCSANOW, &m_Impl->term);

#if CEE_PLATFORM_BUILD_DRM
		nfds_t i;
		uint64_t numIncludes = 0;
		const char* includes[64];
		m_Impl->xkbComposeTable = nullptr;
		
		m_Impl->xkbContext = xkb_context_new(XKB_CONTEXT_NO_DEFAULT_INCLUDES);
		if (m_Impl->xkbContext == nullptr)
			throw core::SystemError("Failed to setup xkb context");

		if (numIncludes == 0)
			includes[numIncludes++] = "__defaults__";

		for (i = 0; i < numIncludes; i++) {
			const char* include = includes[i];
			if (strcmp(include, "__defaults__") == 0) {
				xkb_context_include_path_append_default(m_Impl->xkbContext);
			} else {
				xkb_context_include_path_append(m_Impl->xkbContext, include);
			}
		}

		m_Impl->xkbKeymap = xkb_keymap_new_from_names(m_Impl->xkbContext, nullptr, XKB_KEYMAP_COMPILE_NO_FLAGS);
		if (m_Impl->xkbKeymap == nullptr)
			throw core::SystemError("Failed to compile keymap");
#endif

		if (m_GraphicsContext &&
				m_GraphicsContext->GetContextType() == GfxContextType::PLATFORM_GFX_CONTEXT_X11) {
#if CEE_PLATFORM_BUILD_X11
			auto &window = dynamic_cast<X11GraphicsContext &>(*m_GraphicsContext);
			window.SetMouseMovedCallback([this, &window](int x, int y){
						s_Events.Enqueue(event::MouseMovedAbs{ event::EventSource::Window,
								x, y, 0, window.GetWidth(), 0, window.GetHeight() });
					});
			window.SetMouseButtonDownCallback([this](uint32_t button){
						s_Events.Enqueue(event::MouseButtonDown{ event::EventSource::Window,
								button });
					});
			window.SetMouseButtonUpCallback([this](uint32_t button){
						s_Events.Enqueue(event::MouseButtonUp{ event::EventSource::Window,
								button });
					});
			window.SetKeyDownCallback([this](uint32_t keycode, int mods){
						s_Events.Enqueue(event::KeyDown{ event::EventSource::Window,
								keycode, static_cast<event::KeyMods>(mods) });
					});
			window.SetKeyTypedCallback([this](uint32_t keycode, int mods, const std::string &utf8){
						s_Events.Enqueue(event::KeyTyped{ event::EventSource::Window,
								keycode, static_cast<event::KeyMods>(mods), utf8 });
					});
			window.SetKeyUpCallback([this](uint32_t keycode, int mods){
						s_Events.Enqueue(event::KeyUp{ event::EventSource::Window,
								keycode, static_cast<event::KeyMods>(mods) });
					});
			window.SetExitCallback([this](){
						s_Events.Enqueue(event::ApplicationExit{ event::EventSource::Window });
					});
			window.SetEnterCallback([this](){
						s_Events.Enqueue(event::ApplicationEnter{ event::EventSource::Window });
					});
			window.SetLeaveCallback([this](){
						s_Events.Enqueue(event::ApplicationLeave{ event::EventSource::Window });
					});
			window.SetFocusCallback([this](){
						s_Events.Enqueue(event::ApplicationFocus{ event::EventSource::Window });
					});
			window.SetUnfocusCallback([this](){
						s_Events.Enqueue(event::ApplicationUnfocus{ event::EventSource::Window });
					});
#else
			m_Logger.Warning("Unable to set window event callbacks");
#endif
		} else {
			ret = GetDevices();
			if (ret < 0)
				throw core::SystemError("Failed to get input devices");
		}
	}

	InputManager::~InputManager() {
		if (m_GraphicsContext &&
				m_GraphicsContext->GetContextType() == GfxContextType::PLATFORM_GFX_CONTEXT_X11) {
#if CEE_PLATFORM_BUILD_X11
			auto &window = dynamic_cast<X11GraphicsContext &>(*m_GraphicsContext);
			window.SetMouseMovedCallback({});
			window.SetMouseButtonDownCallback({});
			window.SetMouseButtonUpCallback({});
			window.SetKeyDownCallback({});
			window.SetKeyTypedCallback({});
			window.SetKeyUpCallback({});
			m_Cursor.visible = false;
#endif
		} else {
#if CEE_PLATFORM_BUILD_DRM
			for (auto &dev : m_Impl->devices) {
				libevdev_free(dev.dev);
				if (dev.composeState)
					xkb_compose_state_unref(dev.composeState);
				if (dev.state)
					xkb_state_unref(dev.state);
				close(dev.fd);
			}
			m_Impl->devices.clear();
#endif
		}

#if CEE_PLATFORM_BUILD_DRM
		xkb_compose_table_unref(m_Impl->xkbComposeTable);
		xkb_keymap_unref(m_Impl->xkbKeymap);
		xkb_context_unref(m_Impl->xkbContext);
#endif

		tcsetattr(fileno(stdin), 0, &m_Impl->defTerm);
	}

	void InputManager::Update() {
		m_Width = m_GraphicsContext->GetWidth();
		m_Height = m_GraphicsContext->GetHeight();
		if (m_GraphicsContext &&
				m_GraphicsContext->GetContextType() == GfxContextType::PLATFORM_GFX_CONTEXT_X11) {
#if CEE_PLATFORM_BUILD_X11
			auto &window = dynamic_cast<X11GraphicsContext &>(*m_GraphicsContext);
			m_Cursor.visible = window.PointerVisible();
			m_Cursor.x = window.GetPointerX();
			m_Cursor.y = window.GetPointerY();
#endif
		} else {
#if CEE_PLATFORM_BUILD_DRM
			for (auto dev : m_Impl->devices) {
				while (libevdev_has_event_pending(dev.dev)) {
					input_event event;

					libevdev_next_event(dev.dev, LIBEVDEV_READ_FLAG_NORMAL, &event);
					switch (dev.type) {
						case DeviceType::Pointer:
							HandleEvdevMouseEvent(dev, event);
							break;

						case DeviceType::Keyboard:
							HandleEvdevKeyboardEvent(dev, event);
							break;
					}
				}
			}
#endif
		}
	}


	void InputManager::InitCursor(int64_t width, int64_t height,
			int channels, int channelSize,
			float xOffset, float yOffset,
			const void *pixels) {
		if (m_GraphicsContext == nullptr)
			return;

		if (channels != 4 || channelSize != 1) {
			throw core::InternalError(
					fmt::format("Cursor bitmap not compatible: Unsupported format: {}bpp",
						channels * channelSize * 8));
		}
		if (width <= 0 || height <= 0) {
			throw core::UsageError(
					fmt::format("Cursor bitmap not compatible: Invalid dimensions {}x{}",
						width, height));
		}

		m_Cursor.width = width;
		m_Cursor.height = height;

		m_Width = m_GraphicsContext->GetWidth();
		m_Height = m_GraphicsContext->GetHeight();
		m_Cursor.availableX = m_Width;
		m_Cursor.availableY = m_Height;

		m_Cursor.x = std::midpoint(0.f, m_Width);
		m_Cursor.y = std::midpoint(0.f, m_Height);
		m_Cursor.xOff = xOffset;
		m_Cursor.yOff = yOffset;

		InitGlCursor(pixels);
		
		m_Cursor.show = true;
		m_Cursor.visible = true;
	}

	void InputManager::DrawCursor() {
		if (m_GraphicsContext == nullptr)
			return;

		if (m_Cursor.show && m_Cursor.visible)
			DrawGlCursor();
	}

	int InputManager::GetDevices() {
#if CEE_PLATFORM_BUILD_DRM
		int ret = 0, nents = 0;
		dirent **ents;

		nents = scandir("/dev/input", &ents, [](const dirent* ent) -> int {
			return !fnmatch("event*", ent->d_name, 0);
		}, alphasort);
		if (nents < 0) {
			m_Logger.Error("Couldn't scan /dev/input: {0}", strerror(errno));
			return -1;
		}

		for (int i = 0; i < nents; i++) {
			ret = NewDevice(ents[i]->d_name);
			if (ret) {
				if (ret == -EACCES) {
					m_Logger.Error("Couldn't open /dev/input/{0}: {1}",
							ents[i]->d_name, strerror(-ret));
					break;
				}
				continue;
			}
			m_Logger.Debug("Using device {} (/dev/input/{})",
					libevdev_get_name(m_Impl->devices.back().dev),
					ents[i]->d_name);
		}

		for (int i = 0; i < nents; i++) {
			free(ents[i]);
		}
		free(ents);

		return 0;
#else
		return -1;
#endif
	}

	int InputManager::NewDevice(const char *name) {
#if CEE_PLATFORM_BUILD_DRM
		xkb_state *state;
		xkb_compose_state *composeState = nullptr;
		Device device;
		int ret;

		device.path = fmt::format("/dev/input/{}", name);

		device.fd = open(device.path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
		if (device.fd < 0) {
			return -errno;
		}
		ret = libevdev_new_from_fd(device.fd, &device.dev);
		if (ret < 0) {
			m_Logger.Error("Failed to init libevdev ({})", strerror(-ret));
			goto err_fd;
		}

		if (IsPointer(device)) {
			device.state = nullptr;
			device.composeState = nullptr;
			device.type = DeviceType::Pointer;
			m_Impl->devices.emplace_back(std::move(device));
			return 0;
		}

		if (!IsKeyboard(device)) {
			ret = -ENOTSUP;
			goto err_evdev;
		}

		device.type = DeviceType::Keyboard;
		
		state = xkb_state_new(m_Impl->xkbKeymap);
		if (state == nullptr) {
			m_Logger.Error("Couldn't create state for {} ({})",
					libevdev_get_name(device.dev), device.path);
			ret = -EFAULT;
			goto err_evdev;
		}

		device.state = state;
		device.composeState = composeState;

		m_Impl->devices.emplace_back(std::move(device));

		return 0;

	err_evdev:
		libevdev_free(device.dev);
	err_fd:
		close(device.fd);
		return ret;
#else
		(void)name;
		return -1;
#endif
	}

	void InputManager::InitDrmCursor(const void *pixels) {
	}

	void InputManager::InitGlCursor(const void *pixels) {
		constexpr float vertices[] = {
			/* aPos */  0.0f,  0.0f, /* aUV */ 0.0f, 0.0f,
			/* aPos */  0.0f, 32.0f, /* aUV */ 0.0f, 1.0f,
			/* aPos */ 32.0f, 32.0f, /* aUV */ 1.0f, 1.0f,
			/* aPos */ 32.0f, 32.0f, /* aUV */ 1.0f, 1.0f,
			/* aPos */ 32.0f,  0.0f, /* aUV */ 1.0f, 0.0f,
			/* aPos */  0.0f,  0.0f, /* aUV */ 0.0f, 0.0f,
		};

		GLint status;
		GLuint vert = 0, frag = 0, prog = 0, tex = 0, vbo = 0;
		GLint uProj = 0, uPos = 0, uOff = 0;
		const char *vertShaderSrcs[] = { nullptr };
		int vertShaderSrcsLen[] = { 0 };
		const char *fragShaderSrcs[] = { nullptr };
		int fragShaderSrcsLen[] = { 0 };

		std::string glslVerString(reinterpret_cast<const char *>(
				glGetString(GL_SHADING_LANGUAGE_VERSION)));
		if (!glslVerString.length()) {
			throw core::SystemError("failed to get glsl version string", glGetError());
		}

		if (glslVerString.find("GLSL ES 1") != glslVerString.npos) {
			vertShaderSrcs[0] = cursorVertShaderGlsl100.data();
			vertShaderSrcsLen[0] = cursorVertShaderGlsl100.length();
			fragShaderSrcs[0] = cursorFragShaderGlsl100.data();
			fragShaderSrcsLen[0] = cursorFragShaderGlsl100.length();
		} else if (glslVerString.find("GLSL ES 3.2") != glslVerString.npos) {
			vertShaderSrcs[0] = cursorVertShaderGlsl320.data();
			vertShaderSrcsLen[0] = cursorVertShaderGlsl320.length();
			fragShaderSrcs[0] = cursorFragShaderGlsl320.data();
			fragShaderSrcsLen[0] = cursorFragShaderGlsl320.length();
		} else {
			throw core::InternalError(fmt::format("Unsupported GLSL version {}", glslVerString));
		}

		vert = glCreateShader(GL_VERTEX_SHADER);
		if (!vert) {
			glDeleteTextures(1, &m_Cursor.texId);
			throw core::SystemError("failed to create vertex shader for cursor", glGetError());
		}
		glShaderSource(vert, 1, vertShaderSrcs, vertShaderSrcsLen);
		glCompileShader(vert);
		glGetShaderiv(vert, GL_COMPILE_STATUS, &status);
		if (!status) {
			char msg[512];
			int logLen;
			glGetShaderInfoLog(vert, 512, &logLen, msg);
			if (logLen > 512) {
				char *longMsg = new char[logLen];
				if (!longMsg)
					throw core::SystemError("Failed to allocate for shader info log");
				memset(longMsg, 0, logLen);
				glGetShaderInfoLog(vert, logLen, &logLen, longMsg);
				m_Logger.Error("Failed to compile vertex shader:\n{}", longMsg);
				delete[] longMsg;
			} else {
				m_Logger.Error("Failed to compile vertex shader:\n{}", msg);
			}
			throw core::InternalError("Failed to compile vertex shader");
		}

		frag = glCreateShader(GL_FRAGMENT_SHADER);
		if (!frag) {
			glDeleteTextures(1, &m_Cursor.texId);
			glDeleteShader(vert);
			throw core::SystemError("failed to create fragment shader for cursor", glGetError());
		}
		glShaderSource(frag, 1, fragShaderSrcs, fragShaderSrcsLen);
		glCompileShader(frag);
		glGetShaderiv(frag, GL_COMPILE_STATUS, &status);
		if (!status) {
			char msg[512];
			int logLen;
			glGetShaderInfoLog(frag, 512, &logLen, msg);
			if (logLen > 512) {
				char *longMsg = new char[logLen];
				if (!longMsg)
					throw core::SystemError("Failed to allocate for shader info log");
				memset(longMsg, 0, logLen);
				glGetShaderInfoLog(frag, logLen, &logLen, longMsg);
				m_Logger.Error("Failed to compile fragment shader:\n{}", longMsg);
				delete[] longMsg;
			} else {
				m_Logger.Error("Failed to compile fragment shader:\n{}", msg);
			}
			throw core::InternalError("Failed to compile fragment shader");
		}

		prog = glCreateProgram();
		if (!prog) {
			glDeleteTextures(1, &m_Cursor.texId);
			glDeleteShader(vert);
			glDeleteShader(frag);
			throw core::SystemError("failed to create shader program for cursor", glGetError());
		}
		glAttachShader(prog, vert);
		glAttachShader(prog, frag);
		glLinkProgram(prog);
		glGetProgramiv(prog, GL_LINK_STATUS, &status);
		if (!status) {
			char msg[512];
			int logLen;
			glGetProgramInfoLog(prog, 512, &logLen, msg);
			if (logLen > 512) {
				char *longMsg = new char[logLen];
				if (!longMsg)
					throw core::SystemError("Failed to allocate for shader info log");
				memset(longMsg, 0, logLen);
				glGetProgramInfoLog(prog, logLen, &logLen, longMsg);
				m_Logger.Error("Failed to link shader:\n{}", longMsg);
				delete[] longMsg;
			} else {
				m_Logger.Error("Failed to link shader:\n{}", msg);
			}
			throw core::InternalError("Failed to link shader");
		}

		glDetachShader(prog, vert);
		glDetachShader(prog, frag);
		glDeleteShader(vert);
		glDeleteShader(frag);

		glUseProgram(prog);
		uProj = glGetUniformLocation(prog, "uProj");
		uPos = glGetUniformLocation(prog, "uCursorPos");
		uOff = glGetUniformLocation(prog, "uCursorOffset");
		if (uProj == -1 || uPos == -1 || uOff == -1) {
			throw core::SystemError("Failed to get cursor shader uniform locations");
		}

		{
			constexpr float l = 0.0f, b = 0.0f;
			float r = m_Width, t = m_Height;
			float proj[] = {
				 2.0f/(r-l),   0.0f,         0.0f, 0.0f,
				 0.0f,         2.0f/(b-t),   0.0f, 0.0f,
				 0.0f,         0.0f,        -1.0f, 0.0f,
				-(r+l)/(r-l), -(b+t)/(b-t),  0.0f, 1.0f };

			glUniformMatrix4fv(uProj, 1, GL_FALSE, proj);
		}

		glGenTextures(1, &tex);
		if (!tex) {
			throw core::SystemError("failed to create texture for cursor", glGetError());
		}

		glBindTexture(GL_TEXTURE_2D, tex);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
				m_Cursor.width, m_Cursor.height, 0,
				GL_RGBA, GL_UNSIGNED_BYTE, pixels);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		glGenBuffers(1, &vbo);
		if (!vbo) {
			throw core::SystemError("failed to create vertex buffer for curor", glGetError());
		}

		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
				sizeof(float) * 4, reinterpret_cast<void *>(0));
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE,
				sizeof(float) * 4, reinterpret_cast<void *>(sizeof(float) * 2));
		glEnableVertexAttribArray(0);
		glEnableVertexAttribArray(1);
		glDisableVertexAttribArray(2);

		m_Cursor.texId = tex;
		m_Cursor.texShader = prog;
		m_Cursor.vbo = vbo;
		m_Cursor.uProj = uProj;
		m_Cursor.uPos = uPos;
		m_Cursor.uOff = uOff;
	}

	void InputManager::DrawDrmCursor() {
	}

	void InputManager::DrawGlCursor() {
		glUseProgram(m_Cursor.texShader);
		glBindTexture(GL_TEXTURE_2D, m_Cursor.texId);

		if (m_Cursor.availableX != m_Width ||
				m_Cursor.availableY != m_Height) {
			m_Cursor.availableX = m_Width;
			m_Cursor.availableY = m_Height;
			constexpr float l = 0.0f, b = 0.0f;
			float r = m_Width, t = m_Height;
			float proj[] = {
				 2.0f/(r-l),   0.0f,         0.0f, 0.0f,
				 0.0f,         2.0f/(b-t),   0.0f, 0.0f,
				 0.0f,         0.0f,        -1.0f, 0.0f,
				-(r+l)/(r-l), -(b+t)/(b-t),  0.0f, 1.0f };

			glUniformMatrix4fv(m_Cursor.uProj, 1, GL_FALSE, proj);
		}
		float pos[] = { m_Cursor.x, m_Cursor.y };
		float off[] = { m_Cursor.xOff, m_Cursor.yOff };
		glUniform2fv(m_Cursor.uPos, 1, pos);
		glUniform2fv(m_Cursor.uOff, 1, off);

		glBindBuffer(GL_ARRAY_BUFFER, m_Cursor.vbo);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
				sizeof(float) * 4, reinterpret_cast<void *>(0));
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE,
				sizeof(float) * 4, reinterpret_cast<void *>(sizeof(float) * 2));
		glEnableVertexAttribArray(0);
		glEnableVertexAttribArray(1);
		glDisableVertexAttribArray(2);
		glDrawArrays(GL_TRIANGLES, 0, 6);
	}

	void InputManager::HandleEvdevMouseEvent(const struct Device &dev,
			const struct input_event &event) {
#if CEE_PLATFORM_BUILD_DRM
		using namespace event;

		switch (event.type) {
		case EV_KEY:
			if (event.value == InputManager::KEY_STATE_PRESS) {
				s_Events.Enqueue(MouseButtonDown{
						EventSource::Evdev, event.code - static_cast<uint32_t>(BTN_MOUSE)
						});
			} else if (event.value == InputManager::KEY_STATE_RELEASE) {
				s_Events.Enqueue(MouseButtonUp{
						EventSource::Evdev, event.code - static_cast<uint32_t>(BTN_MOUSE)
						});
			}
			break;

		case EV_REL:
			switch (event.code) {
			case REL_X:
				MoveCursorX(event.value);
				s_Events.Enqueue(MouseMoved{ EventSource::Evdev, event.value, 0 });
				break;

			case REL_Y:
				MoveCursorY(event.value);
				s_Events.Enqueue(MouseMoved{ EventSource::Evdev, 0, event.value });
				break;

			case REL_WHEEL:
				s_Events.Enqueue(MouseScrolled{ EventSource::Evdev, event.value, 0 });
				break;

			case REL_HWHEEL:
				s_Events.Enqueue(MouseScrolled{ EventSource::Evdev, 0, event.value });
			}
			break;

		case EV_ABS:
			switch (event.code) {
			case ABS_X:
				SetCursorX(m_Cursor.availableX * ((event.value - dev.absXMin) /
							(dev.absXMax - dev.absXMin)));
				s_Events.Enqueue(MouseMovedAbs{ EventSource::Evdev, event.value, 0,
						static_cast<int32_t>(dev.absXMin), static_cast<int32_t>(dev.absXMax),
						static_cast<int32_t>(dev.absYMin), static_cast<int32_t>(dev.absYMax) });
				break;

			case ABS_Y:
				SetCursorY(m_Cursor.availableY * ((event.value - dev.absYMin) /
								(dev.absYMax - dev.absYMin)));
				s_Events.Enqueue(MouseMovedAbs{ EventSource::Evdev, 0, event.value,
						static_cast<int32_t>(dev.absXMin), static_cast<int32_t>(dev.absXMax),
						static_cast<int32_t>(dev.absYMin), static_cast<int32_t>(dev.absYMax) });
			}
		}
#endif
	}

	void InputManager::HandleEvdevKeyboardEvent(const struct Device &dev, const struct input_event &event) {
#if CEE_PLATFORM_BUILD_DRM
		using namespace event;

		xkb_keymap *keymap = xkb_state_get_keymap(dev.state);

		if (event.type == EV_KEY) {
			if (event.code > KEY_MAX)
				return;

			const xkb_keycode_t keycode = event.code + EVDEV_OFFSET;
			const xkb_keysym_t keysym = xkb_state_key_get_one_sym(dev.state, keycode);

			KeyMods mods = GetActiveMods(dev)	;

			std::string utf8;
			GetKeycodeUtf8(dev, keycode, utf8);

			if (event.value == InputManager::KEY_STATE_PRESS) {
				xkb_state_update_key(dev.state, keycode, XKB_KEY_DOWN);
				s_Events.Enqueue(KeyDown{ EventSource::Evdev, keysym, mods });

				if (!utf8.empty() &&
						(mods & (event::MOD_CTRL | event::VMOD_SUPER)) == 0) {
					s_Events.Enqueue(KeyTyped{ EventSource::Evdev, keysym, mods, std::move(utf8) });
				}
			} else if (event.value == InputManager::KEY_STATE_RELEASE) {
				xkb_state_update_key(dev.state, keycode, XKB_KEY_UP);
				s_Events.Enqueue(KeyUp{ EventSource::Evdev, keysym, mods });
			} else if (event.value == InputManager::KEY_STATE_REPEAT &&
					xkb_keymap_key_repeats(keymap, keycode)) {
				s_Events.Enqueue(KeyRepeat{ EventSource::Evdev, keysym, mods });

				if (!utf8.empty() &&
						(mods & (event::MOD_CTRL | event::VMOD_SUPER)) == 0) {
					s_Events.Enqueue(KeyTyped{ EventSource::Evdev, keysym, mods, std::move(utf8) });
				}
			}
		}
#endif
	}
}
}

