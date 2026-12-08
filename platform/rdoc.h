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

#ifndef CEE_PLATFORM_RDOC_H_
#define CEE_PLATFORM_RDOC_H_

#include <glad/egl.h>

namespace cee {
namespace platform::rdoc {
	int LoadRenderDoc();
	int BeginCapture(EGLContext ctx);
	void EndCapture(EGLContext ctx);
}
}

#endif

