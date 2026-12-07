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

#include <assetManager/image.h>
#include <cee/core/except.h>

#include <vips/vips.h>

namespace cee {
	Image::Image(const char *path) {
		m_Image = vips_image_new_from_file(path, NULL);
		if (!m_Image) {
			throw core::InternalError(vips_error_buffer());
		}
	}

	Image::Image(Image &&other) {
		m_Image = other.m_Image;
		other.m_Image = nullptr;
	}

	Image& Image::operator=(Image &&other) {
		m_Image = other.m_Image;
		other.m_Image = nullptr;
		return *this;
	}

	Image::~Image() {
		if (m_Image)
			g_object_unref(m_Image);
	}

	size_t Image::GetWidth() const {
		return vips_image_get_width(m_Image);
	}

	size_t Image::GetHeight() const {
		return vips_image_get_height(m_Image);
	}

	int Image::GetChannels() const {
		return vips_image_get_bands(m_Image);
	}

	Image::Format Image::GetFormat() const {
		auto format = vips_image_get_format(m_Image);
		switch (format) {
			case VIPS_FORMAT_UCHAR:
				return Format::U8;

			case VIPS_FORMAT_CHAR:
				return Format::S8;

			case VIPS_FORMAT_USHORT:
				return Format::U16;

			case VIPS_FORMAT_SHORT:
				return Format::S16;

			case VIPS_FORMAT_UINT:
				return Format::U32;

			case VIPS_FORMAT_INT:
				return Format::S32;

			case VIPS_FORMAT_FLOAT:
				return Format::F32;

			case VIPS_FORMAT_DOUBLE:
				return Format::F64;

			default:
				return Format::NONE;
		}
	}

	int Image::GetChannelSize() const {
		auto format = vips_image_get_format(m_Image);
		switch (format) {
			case VIPS_FORMAT_UCHAR:
				return 1;

			case VIPS_FORMAT_CHAR:
				return 1;

			case VIPS_FORMAT_USHORT:
				return 2;

			case VIPS_FORMAT_SHORT:
				return 2;

			case VIPS_FORMAT_UINT:
				return 4;

			case VIPS_FORMAT_INT:
				return 4;

			case VIPS_FORMAT_FLOAT:
				return 4;

			case VIPS_FORMAT_DOUBLE:
				return 8;

			default:
				return 0;
		}
	}

	const void *Image::GetPixels() {
		return vips_image_get_data(m_Image);
	}

	void Image::Swap(Image &other) {
		VipsImage *tmp = m_Image;
		m_Image = other.m_Image;
		other.m_Image = tmp;
	}
}

