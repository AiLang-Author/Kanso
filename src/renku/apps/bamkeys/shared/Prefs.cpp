#include "Prefs.h"

#include <File.h>
#include <FindDirectory.h>

Prefs::Prefs(const char* fileName)
	:
	status(B_OK)
{
	status = find_directory(B_USER_SETTINGS_DIRECTORY, &path);
	if (status != B_OK)
		return;
	status = path.Append(fileName);
	if (status != B_OK)
		return;

	BFile file(path.Path(), B_READ_ONLY);
	status = file.InitCheck();
	if (status == B_OK)
		status = Unflatten(&file);
	else if (status == B_ENTRY_NOT_FOUND)
		status = B_OK;
}


Prefs::~Prefs()
{
	Save();
}


void
Prefs::Save()
{
	if (path.InitCheck() != B_OK)
		return;

	BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (file.InitCheck() == B_OK)
		Flatten(&file);
}


status_t
Prefs::SetBool(const char* name, bool value)
{
	if (HasBool(name))
		return ReplaceBool(name, value);
	return AddBool(name, value);
}


status_t
Prefs::SetInt8(const char* name, int8 value)
{
	if (HasInt8(name))
		return ReplaceInt8(name, value);
	return AddInt8(name, value);
}


status_t
Prefs::SetInt16(const char* name, int16 value)
{
	if (HasInt16(name))
		return ReplaceInt16(name, value);
	return AddInt16(name, value);
}


status_t
Prefs::SetInt32(const char* name, int32 value)
{
	if (HasInt32(name))
		return ReplaceInt32(name, value);
	return AddInt32(name, value);
}


status_t
Prefs::SetInt64(const char* name, int64 value)
{
	if (HasInt64(name))
		return ReplaceInt64(name, value);
	return AddInt64(name, value);
}


status_t
Prefs::SetFloat(const char* name, float value)
{
	if (HasFloat(name))
		return ReplaceFloat(name, value);
	return AddFloat(name, value);
}


status_t
Prefs::SetDouble(const char* name, double value)
{
	if (HasDouble(name))
		return ReplaceDouble(name, value);
	return AddDouble(name, value);
}


status_t
Prefs::SetString(const char* name, const char* string)
{
	if (HasString(name))
		return ReplaceString(name, string);
	return AddString(name, string);
}


status_t
Prefs::SetPoint(const char* name, BPoint point)
{
	if (HasPoint(name))
		return ReplacePoint(name, point);
	return AddPoint(name, point);
}


status_t
Prefs::SetRect(const char* name, BRect rect)
{
	if (HasRect(name))
		return ReplaceRect(name, rect);
	return AddRect(name, rect);
}


status_t
Prefs::SetMessage(const char* name, const BMessage* message)
{
	if (HasMessage(name))
		return ReplaceMessage(name, message);
	return AddMessage(name, message);
}


status_t
Prefs::SetFlat(const char* name, const BFlattenable* object)
{
	BFlattenable* flat = const_cast<BFlattenable*>(object);
	if (HasFlat(name, object))
		return ReplaceFlat(name, flat);
	return AddFlat(name, flat);
}
