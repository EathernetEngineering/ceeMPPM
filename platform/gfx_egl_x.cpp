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
#include <gfx_egl_x.h>
#include <config.h>

#include <cee/core/except.h>

#include <dlfcn.h>

#include <glad/egl.h>
#include <glad/gles2.h>

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

#define SHIFT_MASK (1 <<  0)
#define CAPS_MASK  (1 <<  1)
#define CTRL_MASK  (1 <<  2)
#define MOD1_MASK  (1 <<  3)
#define MOD2_MASK  (1 <<  4)
#define MOD3_MASK  (1 <<  5)
#define MOD4_MASK  (1 <<  6)
#define MOD5_MASK  (1 <<  7)

namespace cee {
namespace platform {
	constexpr int GetModifiers(int mask) {
		int mods = 0;
		if (mask & ShiftMask)
			mods |= SHIFT_MASK;
		if (mask & LockMask)
			mods |= CAPS_MASK;
		if (mask & ControlMask)
			mods |= CTRL_MASK;
		if (mask & Mod1Mask)
			mods |= MOD1_MASK;
		if (mask & Mod2Mask)
			mods |= MOD2_MASK;
		if (mask & Mod3Mask)
			mods |= MOD3_MASK;
		if (mask & Mod4Mask)
			mods |= MOD4_MASK;
		if (mask & Mod5Mask)
			mods |= MOD5_MASK;
		return mods;
	}

	X11GraphicsContext::X11GraphicsContext(GfxContextType ctxType, log::DispatcherRef logDispatcher, log::Level logLevel)
	 : GraphicsContext(ctxType, "X11 Gfx", logDispatcher, logLevel), m_Display(nullptr), m_Window(0),
	   m_Screen(0), m_WmDeleteAtom(0), m_HDPI(0.f), m_VDPI(0.f),
	   m_PointerX(0.f), m_PointerY(0.f), m_EglDisplay(EGL_NO_DISPLAY),
	   m_EglSurface(EGL_NO_SURFACE), m_EglContext(EGL_NO_CONTEXT) {
	}

	X11GraphicsContext::~X11GraphicsContext()
	{
		m_Logger.Info("Shutting down graphics context");
		if (m_Display) {
			Shutdown();
		}
		m_Logger.Info("Successfully shut down graphics context");
	}

	void X11GraphicsContext::Init()
	{
		m_Display = XOpenDisplay(NULL);
		if (m_Display == 0) {
			m_Logger.Error("Failed to open X display");
			throw core::InternalError("Failed to open X display");
		}

		m_Screen = DefaultScreen(m_Display);

		if (!gladLoaderLoadEGL(EGL_NO_DISPLAY)) {
			m_Logger.Error("EGL loader error");
			throw core::InternalError("Failed to load egl function pointers");
		}

		Window root = RootWindow(m_Display, m_Screen);

		XSetWindowAttributes setWinAttribs;
		setWinAttribs.event_mask = KeyPressMask | KeyReleaseMask | ButtonPressMask
			| ButtonReleaseMask | EnterWindowMask | LeaveWindowMask |
			PointerMotionMask | ExposureMask | StructureNotifyMask |
			KeymapStateMask | FocusChangeMask;
		m_Window = XCreateWindow(m_Display, root,
				0, 0,
				1280, 720,
				0, CopyFromParent, InputOutput,
				CopyFromParent, CWEventMask, &setWinAttribs);

		XMapWindow(m_Display, m_Window);
		XStoreName(m_Display, m_Window, "ceeMPPM");

		XWindowAttributes winAttribs;
		XGetWindowAttributes(m_Display, m_Window, &winAttribs);
		m_Width = winAttribs.width;
		m_Height = winAttribs.height;

		{
			float displayWidthPx = DisplayWidth(m_Display, m_Screen);
			float displayHeightPx = DisplayHeight(m_Display, m_Screen);
			float displayWidthMM = DisplayWidthMM(m_Display, m_Screen);
			float displayHeightMM = DisplayHeightMM(m_Display, m_Screen);

			m_HDPI = displayWidthPx / (displayWidthMM / 25.4f);
			m_VDPI = displayHeightPx / (displayHeightMM / 25.4f);

			Window rootRet = 0, childRet = 0;
			int rootX, rootY, winX, winY;
			unsigned int mask;
			bool queryResult = XQueryPointer(m_Display, m_Window,
					&rootRet, &childRet,
					&rootX, &rootY, &winX, &winY,
					&mask);

			if (queryResult) {
				m_PointerX = winX;
				m_PointerY = winY;
				m_PointerVisible = true;
			} else {
				m_PointerVisible = false;
			}
		}

		m_EglDisplay = eglGetDisplay(reinterpret_cast<EGLNativeDisplayType>(m_Display));
		if (m_EglDisplay == EGL_NO_DISPLAY) {
			m_Logger.Error("Unable to get EGLDisplay from X");
			XDestroyWindow(m_Display, m_Window);
			throw core::InternalError("Failed to get EGL display from X");
		}
		m_WmDeleteAtom = XInternAtom(m_Display, "WM_DELETE_WINDOW", False);
		XSetWMProtocols(m_Display, m_Window, &m_WmDeleteAtom, 1);

		EGLint major, minor;
		if (!eglInitialize(m_EglDisplay, &major, &minor)) {
			m_Logger.Error("Failed to initialize EGL");
			XDestroyWindow(m_Display, m_Window);
			throw core::InternalError("Failed to initialize EGL");
		}
		m_Logger.Debug("Loaded EGL {}.{}", major, minor);

		if (!gladLoaderLoadEGL(m_EglDisplay)) {
			m_Logger.Error("Failed to load EGL");
			XDestroyWindow(m_Display, m_Window);
			throw core::InternalError("Failed to load egl function pointers with display");
		}

		eglBindAPI(EGL_OPENGL_ES2_BIT);

		EGLint surfaceAttributes[] = {
			EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
			EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
			EGL_RED_SIZE, 8,
			EGL_GREEN_SIZE, 8,
			EGL_BLUE_SIZE, 8,
			EGL_NONE
		};

		EGLConfig config;
		EGLint nConfigs;
		eglChooseConfig(m_EglDisplay, surfaceAttributes, &config, 1, &nConfigs);

		m_EglSurface = eglCreateWindowSurface(m_EglDisplay,
				config,
				reinterpret_cast<EGLNativeWindowType>(m_Window),
				NULL);
		if (m_EglSurface == EGL_NO_SURFACE) {
			m_Logger.Error("Failed to create EGL surface");
			XDestroyWindow(m_Display, m_Window);
			throw core::InternalError("Failed to create EGL surface");
		}

		EGLint contextAttribs[] = {
			EGL_CONTEXT_MAJOR_VERSION_KHR, 2,
			EGL_CONTEXT_MINOR_VERSION_KHR, 0,
			EGL_NONE
		};
		m_EglContext = eglCreateContext(m_EglDisplay,
										config,
										EGL_NO_CONTEXT,
										contextAttribs);
		if (m_EglContext == EGL_NO_CONTEXT) {
			m_Logger.Error("Failed to create EGL context");
			XDestroyWindow(m_Display, m_Window);
			eglDestroySurface(m_EglDisplay, m_EglSurface);
			throw core::InternalError("Failed to create EGL context");
		}

		if (!eglMakeCurrent(m_EglDisplay, m_EglSurface, m_EglSurface, m_EglContext)) {
			m_Logger.Error("Failed to make EGL context current");
			XDestroyWindow(m_Display, m_Window);
			eglDestroyContext(m_EglDisplay, m_EglContext);
			eglDestroySurface(m_EglDisplay, m_EglSurface);
			throw core::InternalError("Failed to make EGL context current");
		}

		int glVersion;
		if ((glVersion = gladLoaderLoadGLES2()) == 0) {
			m_Logger.Error("Failed to load OpenGL ES");
		}

		m_Logger.Debug("Loaded OpenGL {}.{}", GLAD_VERSION_MAJOR(glVersion), GLAD_VERSION_MINOR(glVersion));
		m_Logger.Debug("\tVersion: {}", this->GetVersionString());
		m_Logger.Debug("\tShading Language Version: {}", this->GetShadingVersionString());
		m_Logger.Debug("\tRenderer: {}", (const char *)glGetString(GL_RENDERER));

		glClearColor(0.f, 0.f, 0.f, 1.f);
		glClear(GL_COLOR_BUFFER_BIT);
		eglSwapBuffers(m_EglDisplay, m_EglSurface);
	}

	void X11GraphicsContext::Shutdown() {
		eglDestroySurface(m_EglDisplay, m_EglSurface);
		m_EglSurface = EGL_NO_SURFACE;
		eglDestroyContext(m_EglDisplay, m_EglContext);
		m_EglContext = EGL_NO_CONTEXT;
		eglTerminate(m_EglDisplay);
		m_EglDisplay = EGL_NO_DISPLAY;
		XDestroyWindow(m_Display, m_Window);
		m_Window = 0;
		XCloseDisplay(m_Display);
		m_Display = nullptr;
	}

	const char* X11GraphicsContext::GetVersionString() const
	{
		return reinterpret_cast<const char *>(glGetString(GL_VERSION));
	}

	const char* X11GraphicsContext::GetShadingVersionString() const
	{
		return reinterpret_cast<const char *>(glGetString(GL_SHADING_LANGUAGE_VERSION));
	}

	void X11GraphicsContext::APISwapBuffers()
	{
		if (!eglSwapBuffers(m_EglDisplay, m_EglSurface)) {
			m_Logger.Warning("eglSwapBuffers failed: 0x{:X}", glGetError());
			throw core::InternalError("eglSwapBuffers failed");
		}

		XEvent event;
		while (XPending(m_Display)) {
			XNextEvent(m_Display, &event);

			switch (event.type) {
				case ButtonPress:
					if (m_MouseButtonDownCallback)
						m_MouseButtonDownCallback(event.xbutton.button);
					break;

				case ButtonRelease:
					if (m_MouseButtonUpCallback)
						m_MouseButtonUpCallback(event.xbutton.button);
					break;

				case MotionNotify:
					m_PointerX = event.xmotion.x;
					m_PointerY = event.xmotion.y;
					if (m_MouseMovedCallback)
						m_MouseMovedCallback(m_PointerX, m_PointerY);
					break;

				case KeyPress: {
						char str[32];
						int strLength = sizeof(str)/sizeof(str[0]);
						KeySym keysym;
						int charCount = XLookupString(&event.xkey, str, strLength,
								&keysym, &m_ComposeStatus);
						if (keysym && m_KeyDownCallback)
							m_KeyDownCallback(keysym, GetModifiers(event.xkey.state));

						if (charCount > 0 && strlen(str) && m_KeyTypedCallback)
							m_KeyTypedCallback(keysym, GetModifiers(event.xkey.state), str);
					} break;

				case KeyRelease:
					if (m_KeyUpCallback)
						m_KeyUpCallback(event.xkey.keycode, GetModifiers(event.xkey.state));
					break;

				case EnterNotify:
					m_PointerVisible = true;
					if (m_AppEnterCallback)
						m_AppEnterCallback();
					break;

				case LeaveNotify:
					m_PointerVisible = false;
					if (m_AppLeaveCallback)
						m_AppLeaveCallback();
					break;

				case FocusIn:
					if (m_AppFocusCallback)
						m_AppFocusCallback();
					break;

				case FocusOut:
					if (m_AppUnfocusCallback)
						m_AppUnfocusCallback();
					break;

				case MappingNotify:
					XRefreshKeyboardMapping(&event.xmapping);
					break;

				case ConfigureNotify:
					m_Width = event.xconfigure.width;
					m_Height = event.xconfigure.height;
					break;

				case ClientMessage:
					if ((Atom)event.xclient.data.l[0] == m_WmDeleteAtom) {
						if (m_AppExitCallback)
							m_AppExitCallback();
						return;
					}
					break;

				default: {
					// Discard other events for now
				}
			}
		}
	}
}
}

