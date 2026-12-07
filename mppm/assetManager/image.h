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

#ifndef CEE_MPPM_ASSET_MANAGER_IMAGE_H_
#define CEE_MPPM_ASSET_MANAGER_IMAGE_H_

#include <glib.h>
#include <vips/basic.h>

namespace cee {
	class Image {
	public:
		enum class Format {
			NONE = 0,
			U8,
			S8,
			U16,
			S16,
			U32,
			S32,
			F32,
			F64,
		};

	protected:
		Image(const char *path);

	public:
		Image(const Image &) = delete;
		Image &operator=(const Image &) = delete;
		Image(Image &&other);
		Image& operator=(Image &&other);
		~Image();

		size_t GetWidth() const;
		size_t GetHeight() const;
		int GetChannels() const;
		Format GetFormat() const;
		int GetChannelSize() const;
		const void *GetPixels();

		void Swap(Image &other);

	private:
		VipsImage *m_Image = nullptr;

	public:
		friend class AssetManager;
	};
}

#endif

