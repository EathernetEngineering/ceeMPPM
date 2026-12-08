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

#include <cee/mppm/assetManager.h>

#include <filesystem>

namespace cee {
	constexpr std::string_view SYSTEM_SEARCH_PATH = "/usr/share/cee/mppm/assets";
	constexpr std::string_view INSTALL_SEARCH_PATH = "/usr/local/share/cee/mppm/assets";
	constexpr std::string_view HOME_SEARCH_PATH = ".local/share/cee/mppm/assets";

	bool AssetManager::s_Initialized = false;
	log::LoggerRef AssetManager::s_Logger = nullptr;
	std::vector<std::string> AssetManager::s_SearchPaths;

	void AssetManager::Init(log::DispatcherRef logDispatcher) {
		if (s_Initialized) {
			s_Logger->Warning("AssetManager::Init() called more than once");
			return;
		}
		s_Initialized = true;
		s_Logger = std::make_shared<log::Logger>("Asset Manager", logDispatcher);
		s_Logger->SetLevel(log::Level::Trace);

		char *workingDirectory = reinterpret_cast<char *>(calloc(PATH_MAX, sizeof(char)));
		getcwd(workingDirectory, PATH_MAX);
		if (strlen(workingDirectory) > 0) {
			std::filesystem::path cwdAssetPath(workingDirectory);
			cwdAssetPath /= "assets";
			if (std::filesystem::exists(cwdAssetPath)) {
				s_SearchPaths.emplace_back(cwdAssetPath.string());
				s_Logger->Debug("Added asset path \'{}\'", cwdAssetPath.string());
			} else {
				s_Logger->Trace("Skipped asset path from working dir: \'{}\' does not exist",
						cwdAssetPath.string());
			}
		} else {
			s_Logger->Warning("Failed to get working directory");
		}
		free(workingDirectory);

		const char *envAssetPath = getenv("CEEMPPM_ASSET_PATH");
		if (envAssetPath && strlen(envAssetPath) > 0) {
			std::string envSearchPath;
			if (std::filesystem::exists(envSearchPath)) {
				s_SearchPaths.emplace_back(envSearchPath);
				s_Logger->Debug("Added asset path \'{}\'", envSearchPath);
			} else {
				s_Logger->Warning("Skipped asset path from environment: \'{}\' does not exist",
						envSearchPath);
			}
		}

		const char *envHome = getenv("HOME");
		if (envHome && strlen(envHome) > 0) {
			std::string homeSearchPath(envHome);
			homeSearchPath.push_back('/');
			homeSearchPath.append(HOME_SEARCH_PATH);
			if (std::filesystem::exists(homeSearchPath)) {
				s_SearchPaths.emplace_back(homeSearchPath);
				s_Logger->Debug("Added asset path \'{}\'", homeSearchPath);
			} else {
				s_Logger->Trace("Skipped asset path from home dir: \'{}\' does not exist",
						homeSearchPath);
			}
		}

		if (std::filesystem::exists(INSTALL_SEARCH_PATH)) {
		s_SearchPaths.emplace_back(INSTALL_SEARCH_PATH);
			s_Logger->Debug("Added asset path \'{}\'", INSTALL_SEARCH_PATH);
		} else {
			s_Logger->Trace("Skipped asset path from system: \'{}\' does not exist",
					INSTALL_SEARCH_PATH);
		}
		if (std::filesystem::exists(SYSTEM_SEARCH_PATH)) {
			s_SearchPaths.emplace_back(SYSTEM_SEARCH_PATH);
			s_Logger->Debug("Added asset path \'{}\'", SYSTEM_SEARCH_PATH);
		} else {
			s_Logger->Trace("Skipped asset path from system: \'{}\' does not exist",
					SYSTEM_SEARCH_PATH);
		}
	}

	void AssetManager::Shutdown() {
		s_Initialized = false;
		s_SearchPaths.clear();
		s_SearchPaths.shrink_to_fit();
		if (s_Logger) {
			s_Logger->Info("Asset manager successfully shut down");
			s_Logger.reset();
		}
	}

	Image AssetManager::OpenImage(const std::string &path) {
		if (std::filesystem::path(path).is_absolute()) {
			if (std::filesystem::exists(path))
				return Image(path.c_str());
			else
				throw core::FileError(fmt::format("File \'{}\' does not exist", path));
		}

		for (auto it = s_SearchPaths.begin(); it != s_SearchPaths.end(); ++it) {
			std::filesystem::path searchPath(*it);
			searchPath /= path;
			if (std::filesystem::exists(searchPath))
				return Image(searchPath.c_str());
		}
		throw core::FileError(fmt::format("File \'{}\' does not exist", path));
	}
}

