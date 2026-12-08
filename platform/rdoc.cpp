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

#include <rdoc.h>

#if defined(CEE_PLATFORM_USE_RENDERDOC_API) && CEE_PLATFORM_USE_RENDERDOC_API == 1
#include <dlfcn.h>
#include <renderdoc_app.h>
#endif

#include <string_view>

namespace cee {
namespace platform::rdoc {
#if defined(CEE_PLATFORM_USE_RENDERDOC_API) && CEE_PLATFORM_USE_RENDERDOC_API == 1
	constexpr std::string_view RENDERDOC_LIBNAME{ "librenderdoc.so" };
	void *g_RenderDocLib = nullptr;
	static RENDERDOC_API_1_1_2 *g_RenderDocAPI = nullptr;
#endif

	int LoadRenderDoc() {
#if defined(CEE_PLATFORM_USE_RENDERDOC_API) && CEE_PLATFORM_USE_RENDERDOC_API == 1
		g_RenderDocLib = dlopen(RENDERDOC_LIBNAME.data(), RTLD_NOW | RTLD_NOLOAD);
		if (g_RenderDocLib) {
			auto GetAPI = reinterpret_cast<pRENDERDOC_GetAPI>(dlsym(g_RenderDocLib, "RENDERDOC_GetAPI"));
			int ret = GetAPI(eRENDERDOC_API_Version_1_1_2, (void **)&g_RenderDocAPI);
			if (ret == 1) {
				return 1;
			} else {
				g_RenderDocLib = nullptr;
				return -1;
			}
		} else {
			return -1;
		}
#endif
		return 0;
	}

	int BeginCapture(EGLContext ctx) {
#if defined(CEE_PLATFORM_USE_RENDERDOC_API) && CEE_PLATFORM_USE_RENDERDOC_API == 1
		if (g_RenderDocAPI) {
			g_RenderDocAPI->StartFrameCapture(ctx, NULL);
			return 1;
		}
		return -1;
#else
		return 0;
#endif
	}

	void EndCapture(EGLContext ctx) {
#if defined(CEE_PLATFORM_USE_RENDERDOC_API) && CEE_PLATFORM_USE_RENDERDOC_API == 1
		if (g_RenderDocAPI)
			g_RenderDocAPI->EndFrameCapture(ctx, NULL);
#endif
	}
}
}

