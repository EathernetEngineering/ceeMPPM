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

#ifndef CEE_MPPM_ASSET_MANAGER_H_
#define CEE_MPPM_ASSET_MANAGER_H_

#include <assetManager/image.h>
#include <cee/log/log.h>

namespace cee {
	class AssetManager {
	public:
		static void Init(log::DispatcherRef logDispatcher);
		static void Shutdown();

		static Image OpenImage(const std::string &path);

	private:
		static bool s_Initialized;
		static log::LoggerRef s_Logger;
		static std::vector<std::string> s_SearchPaths;
	};
}

#endif

