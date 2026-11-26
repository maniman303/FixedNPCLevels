#pragma once

#include <json/json.h>
#include "pch.h"

namespace FormUtil
{
	template <class T>
	T* GetFormByIdAs(uint32_t id)
	{
		auto form = RE::TESForm::GetFormByID(id);
		if (form == NULL)
		{
			return NULL;
		}

		return form->As<T>();
	}

	uint32_t GetFormId(const std::string& modname, uint32_t formid);

	template <class T>
	T* GetFormAs(const std::string& modname, uint32_t formid)
	{
		auto id = FormUtil::GetFormId(modname, formid);
		if (id == NULL)
		{
			return NULL;
		}

		auto form = RE::TESForm::GetFormByID(id);
		if (form == NULL)
		{
			return NULL;
		}

		return form->As<T>();
	}

	uint32_t GetFormIdFromJson(Json::Value container);

	std::vector<uint32_t> GetFormIdsFromJson(Json::Value container);

	uint32_t GetItemCount(RE::TESObjectREFR* container, RE::TESForm* itemBase);

	std::string GetHexFormId(int id);
}
