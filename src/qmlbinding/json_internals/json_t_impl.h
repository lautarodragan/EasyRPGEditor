/*
 * This file is part of EasyRPG Editor.
 *
 * EasyRPG Editor is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * EasyRPG Editor is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with EasyRPG Editor. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

// Do not include this file! Only include json_t.h

#include <QObject>
#include <QVariant>
// glaze uses `emit` as a name, which Qt defines as a keyword macro
#pragma push_macro("emit")
#undef emit
#include <glaze/json/generic.hpp>
#pragma pop_macro("emit")

#include "common/dbstring.h"
#include "lcf_glaze.h"
#include "json_view.h"
#include "json_list_view.h"
#include "json_t.h"

template<typename LCFTYPE>
JsonT<LCFTYPE>::JsonT(QObject* parent) : Json(parent) {}

template<typename LCFTYPE>
QString JsonT<LCFTYPE>::str(QString jsonPtr) const {
	auto res = glz::get<lcf::DBString>(*m_data, jsonPtr.toStdString());
	if (res) {
		return ToQString(res.value());
	}

	auto res2 = glz::get<std::string>(*m_data, jsonPtr.toStdString());
	if (res2) {
		return ToQString(res2.value());
	}

	qDebug() << "Json::str: Not pointing to String: " << jsonPtr;

	return "!BAD POINTER!";
}

template<typename LCFTYPE>
int JsonT<LCFTYPE>::num(QString jsonPtr) const {
	std::string ptr = jsonPtr.toStdString();

	if (auto res = glz::get<int32_t>(*m_data, ptr)) {
		return res.value().get();
	}

	if (auto res = glz::get<uint32_t>(*m_data, ptr)) {
		return static_cast<int>(res.value().get());
	}

	if (auto res = glz::get<int16_t>(*m_data, ptr)) {
		return static_cast<int>(res.value().get());
	}

	if (auto res = glz::get<uint16_t>(*m_data, ptr)) {
		return static_cast<int>(res.value().get());
	}

	if (auto res = glz::get<uint8_t>(*m_data, ptr)) {
		return static_cast<int>(res.value().get());
	}

	qDebug() << "Json::num: Not pointing to int: " << jsonPtr;

	return -0xEA51;
}

template <typename LCFTYPE>
bool JsonT<LCFTYPE>::boolean(QString jsonPtr) const {
	auto res = glz::get<bool>(*m_data, jsonPtr.toStdString());

	if (res) {
		return res.value();
	}

	qDebug() << "Json::boolean: Not pointing to bool: " << jsonPtr;

	return false;
}

template<typename LCFTYPE>
void JsonT<LCFTYPE>::set(QString jsonPtr, const QVariant& value) {
	bool ok = true;
	std::string ptr = jsonPtr.toStdString();

	switch (value.typeId()) {
		case QMetaType::Int: {
			const int v = value.toInt();
			ok = glz::set(m_data, ptr, v);
			// Smaller integer types (e.g. chipset data) reject the narrowing int
			if (!ok && v >= INT16_MIN && v <= INT16_MAX) {
				ok = glz::set(m_data, ptr, static_cast<int16_t>(v));
			}
			if (!ok && v >= 0 && v <= UINT8_MAX) {
				ok = glz::set(m_data, ptr, static_cast<uint8_t>(v));
			}
			break;
		}
		case QMetaType::Double:
			ok = glz::set(m_data, ptr, value.toDouble());
			break;
		case QMetaType::QString: {
			lcf::DBString s = ToDBString(value.value<QString>());
			ok = glz::set(m_data, ptr, s);

			if (!ok) {
				std::string s2 = value.value<QString>().toStdString();
				ok = glz::set(m_data, ptr, s2);
			}
			break;
		}
		case QMetaType::Bool: {
			ok = glz::set(m_data, ptr, value.toBool());
			break;
		}
		default:
			qDebug() << QString("Json::set: Type %1 unsupported for path %2").arg(value.typeName()).arg(jsonPtr);
			break;
	}

	if (!ok) {
		qDebug() << QString("Json::set: Assignment of type %1 failed for path %2").arg(value.typeName()).arg(jsonPtr);
	} else {
		emit valueChanged(jsonPtr);
	}
}

template<typename LCFTYPE>
bool JsonT<LCFTYPE>::bit(QString jsonPtr, int index) const {
	bool result = false;
	bool found = false;

	glz::seek([&](auto& val) {
		using T = std::decay_t<decltype(val)>;
		if constexpr (std::is_same_v<T, lcf::DBBitArray>) {
			found = true;
			if (index >= 0 && index < static_cast<int>(val.size())) {
				result = val[index];
			}
		}
	}, *m_data, jsonPtr.toStdString());

	if (!found) {
		qDebug() << "Json::bit: Not pointing to a bit array: " << jsonPtr;
	}

	return result;
}

template<typename LCFTYPE>
void JsonT<LCFTYPE>::setBit(QString jsonPtr, int index, bool value) {
	if (index < 0) {
		return;
	}

	bool found = false;

	glz::seek([&](auto& val) {
		using T = std::decay_t<decltype(val)>;
		if constexpr (std::is_same_v<T, lcf::DBBitArray>) {
			found = true;
			if (index >= static_cast<int>(val.size())) {
				if (!value) {
					return;
				}
				lcf::DBBitArray grown(index + 1);
				std::copy(val.begin(), val.end(), grown.begin());
				val = std::move(grown);
			}
			val[index] = value;
		}
	}, *m_data, jsonPtr.toStdString());

	if (!found) {
		qDebug() << "Json::setBit: Not pointing to a bit array: " << jsonPtr;
	} else {
		emit valueChanged(jsonPtr);
	}
}

template <typename T>
concept IsVector = requires {
	typename T::value_type;
} && std::is_class_v<typename T::value_type>;

template<typename LCFTYPE>
QVariant JsonT<LCFTYPE>::list(QString jsonPtr) {
	JsonListView* list_view = nullptr;

	glz::seek([&](auto& val) {
		using T = std::decay_t<decltype(val)>;

		if constexpr (IsVector<T>) {
			auto view = new JsonView(this);
			view->setPathPrefix(jsonPtr);
			list_view = new JsonListViewT<typename T::value_type>(this, &val, view);
		}
	}, *m_data, jsonPtr.toStdString());

	return QVariant::fromValue(list_view);
}

template<typename LCFTYPE>
QVariant JsonT<LCFTYPE>::subtree(QString jsonPtr) {
	JsonView* view = new JsonView(this);
	view->setPathPrefix(jsonPtr);
	return QVariant::fromValue(view);
}

template<typename LCFTYPE>
QString JsonT<LCFTYPE>::toJson(QString jsonPtr) const {
	std::string buffer{};
	auto ec = glz::write_json(*m_data, buffer);
	if (ec) {
		qDebug() << glz::format_error(ec, buffer);
		return {};
	}

	auto view = glz::get_view_json(jsonPtr.toStdString(), buffer);
	if (view) {
		return QString::fromUtf8(view->data(), view->size());
	}

	qDebug() << "Json::toJson: Invalid pointer: " << jsonPtr;

	return "!BAD POINTER!";
}

template<typename LCFTYPE>
void JsonT<LCFTYPE>::setData(LCFTYPE* data) {
	m_data = data;
}
