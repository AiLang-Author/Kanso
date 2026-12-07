/*
 * Copyright 2010, Ingo Weinhold, ingo_weinhold@gmx.de.
 * Distributed under the terms of the MIT License.
 */


#include "ShellInfo.h"

#include "TermConst.h"


// IANA names in the same order as textencoding/character_sets.cpp
// character_sets_by_id. GetCharacterSetByConversionID(id) is entry id+1,
// and GetName() is the IANA string. Kept here so spawning a shell does not
// run the charset table's catalog constructors.
static const char* kIanaNames[] = {
	"UTF-8",
	"ISO_8859-1:1987",
	"ISO_8859-2:1987",
	"ISO_8859-3:1988",
	"ISO_8859-4:1988",
	"ISO_8859-5:1988",
	"ISO_8859-6:1987",
	"ISO_8859-7:1987",
	"ISO_8859-8:1988",
	"ISO_8859-9:1989",
	"ISO-8859-10",
	"macintosh",
	"Shift_JIS",
	"Extended_UNIX_Code_Packed_Format_for_Japanese",
	"ISO-2022-JP",
	"windows-1252",
	"ISO-10646-UCS-2",
	"KOI8-R",
	"windows-1251",
	"IBM866",
	"IBM437",
	"EUC-KR",
	"ISO-8859-13",
	"ISO-8859-14",
	"ISO-8859-15",
	"Big5",
	"GB18030",
	"UTF-16",
	"windows-1250",
};


ShellInfo::ShellInfo()
	:
	fProcessID(-1),
	fIsDefaultShell(true),
	fEncoding(M_UTF8),
	fEncodingName("UTF-8")
{
}


void
ShellInfo::SetEncoding(int encoding)
{
	fEncoding = encoding;

	int index = encoding + 1;
	if (index >= 0 && index < (int)(sizeof(kIanaNames) / sizeof(kIanaNames[0])))
		fEncodingName = kIanaNames[index];
	else
		fEncodingName = "UTF-8";
}
