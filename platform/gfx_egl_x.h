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

#ifndef CEE_PLATFORM_GFX_EGL_X_H_
#define CEE_PLATFORM_GFX_EGL_X_H_

#include <cee/platform/gfx.h>
#include <X11/Xlib.h>
#include <X11/X.h>
#include <X11/Xutil.h>

#include <glad/egl.h>

#include <functional>

namespace cee {
namespace platform {
	class X11GraphicsContext : public GraphicsContext {
		public:
			using MouseMovedCallback = std::function<void(int x, int y)>;
			using MouseButtonDownCallback = std::function<void(uint32_t button)>;
			using MouseButtonUpCallback = std::function<void(uint32_t button)>;
			using KeyDownCallback = std::function<void(uint32_t keysym, int mods)>;
			using KeyTypedCallback = std::function<
				void(uint32_t keysym, int mods, const std::string &utf8)
				>;
			using KeyUpCallback = std::function<void(uint32_t keysym, int mods)>;
			using AppExitCallback = std::function<void(void)>;
			using AppEnterCallback = std::function<void(void)>;
			using AppLeaveCallback = std::function<void(void)>;
			using AppFocusCallback = std::function<void(void)>;
			using AppUnfocusCallback = std::function<void(void)>;

		protected:
			X11GraphicsContext(GfxContextType ctxType, log::DispatcherRef logDispatcher, log::Level logLevel);

		public:
			virtual ~X11GraphicsContext();

			virtual void Init() override;
			virtual void Shutdown() override;

			virtual const char* GetVersionString() const override;
			virtual const char* GetShadingVersionString() const override;
			virtual float GetHDPI() const override { return m_HDPI; }
			virtual float GetVDPI() const override { return m_VDPI; }
			virtual void SwapBuffers() override;

			bool PointerVisible() const { return m_PointerVisible; }
			float GetPointerX() const { return m_PointerX; }
			float GetPointerY() const { return m_PointerY; }

			void SetMouseMovedCallback(MouseMovedCallback fn) {
				m_MouseMovedCallback = fn;
			}

			void SetMouseButtonDownCallback(MouseButtonDownCallback fn) {
				m_MouseButtonDownCallback = fn;
			}

			void SetMouseButtonUpCallback(MouseButtonUpCallback fn) {
				m_MouseButtonUpCallback = fn;
			}

			void SetKeyDownCallback(KeyDownCallback fn) {
				m_KeyDownCallback = fn;
			}

			void SetKeyTypedCallback(KeyTypedCallback fn) {
				m_KeyTypedCallback = fn;
			}

			void SetKeyUpCallback(KeyUpCallback fn) {
				m_KeyUpCallback = fn;
			}

			void SetExitCallback(AppExitCallback fn) {
				m_AppExitCallback = fn;
			}

			void SetEnterCallback(AppEnterCallback fn) {
				m_AppEnterCallback = fn;
			}

			void SetLeaveCallback(AppLeaveCallback fn) {
				m_AppLeaveCallback = fn;
			}

			void SetFocusCallback(AppFocusCallback fn) {
				m_AppFocusCallback = fn;
			}

			void SetUnfocusCallback(AppUnfocusCallback fn) {
				m_AppUnfocusCallback = fn;
			}

			Window GetWindow() { return m_Window; }

		private:
			Display *m_Display;
			Window m_Window;
			int m_Screen;
			Atom m_WmDeleteAtom;

			float m_HDPI, m_VDPI;
			float m_PointerX, m_PointerY;
			bool m_PointerVisible;

			EGLDisplay m_EglDisplay;
			EGLSurface m_EglSurface;
			EGLContext m_EglContext;

			XComposeStatus m_ComposeStatus;

			MouseMovedCallback m_MouseMovedCallback;
			MouseButtonDownCallback m_MouseButtonDownCallback;
			MouseButtonUpCallback m_MouseButtonUpCallback;
			KeyDownCallback m_KeyDownCallback;
			KeyTypedCallback m_KeyTypedCallback;
			KeyUpCallback m_KeyUpCallback;
			AppExitCallback m_AppExitCallback;
			AppEnterCallback m_AppEnterCallback;
			AppLeaveCallback m_AppLeaveCallback;
			AppFocusCallback m_AppFocusCallback;
			AppUnfocusCallback m_AppUnfocusCallback;

		public:
			friend std::unique_ptr<GraphicsContext> GraphicsContext::Create(GfxContextType ctxType, log::DispatcherRef logDispatcher, log::Level logLevel);
	};
}
}

#endif

