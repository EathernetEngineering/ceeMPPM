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

#include <cee/platform/gfx.h>

#if defined(CEE_PLATFORM_BUILD_DRM) && CEE_PLATFORM_BUILD_DRM == 1
#include <gfx_drm.h>
#endif
#if defined(CEE_PLATFORM_BUILD_X11) && CEE_PLATFORM_BUILD_X11 == 1
#include <gfx_egl_x.h>
#endif

namespace cee {
namespace platform {
	GraphicsContext::GraphicsContext(GfxContextType ctxType,
			const std::string &loggerName,
			log::DispatcherRef logDispatcher,
			log::Level logLevel)
	 : m_Width(0u), m_Height(0u), m_Logger(loggerName, logDispatcher), m_CtxType(ctxType) {
		m_Logger.SetLevel(logLevel);
	}

	GraphicsContext::~GraphicsContext() {
	}

	std::unique_ptr<GraphicsContext> GraphicsContext::Create(GfxContextType ctxType, log::DispatcherRef logDispatcher, log::Level logLevel) {
		switch (ctxType) {
			case GfxContextType::PLATFORM_GFX_CONTEXT_X11:
#if defined(CEE_PLATFORM_BUILD_X11) && CEE_PLATFORM_BUILD_X11 == 1
				return std::unique_ptr<X11GraphicsContext>(new X11GraphicsContext(ctxType, logDispatcher, logLevel));
#endif
				{
					log::Logger logger("GFX", logDispatcher);
					logger.Error("Cannot use X11 context. Not built in this version");
				}
				return nullptr;

			case GfxContextType::PLATFORM_GFX_CONTEXT_DRM:
#if defined(CEE_PLATFORM_BUILD_DRM) && CEE_PLATFORM_BUILD_DRM == 1
				return std::unique_ptr<DRMGraphicsContext>(new DRMGraphicsContext(ctxType, logDispatcher, logLevel));
#endif
				{
					log::Logger logger("GFX", logDispatcher);
					logger.Error("Cannot use DRM context. Not built in this version");
				}
				return nullptr;

			default:
				{
					log::Logger logger("GFX", logDispatcher);
					logger.Error("Invalid graphics backend!");
				}
				return nullptr;
		}
	}
}
}

