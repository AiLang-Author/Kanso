/*
 * Generated Model Object for DumpExportReferenceModel.cpp
 */

#include "DumpExportReferenceModel.h"

#include <Catalog.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "DumpExportReferenceCountry"


/*static*/ const uint16 DumpExportReferenceCountry::kCodeBitmask = (1 << 0);
/*static*/ const uint16 DumpExportReferenceCountry::kNameBitmask = (1 << 1);


/*static*/ const char* DumpExportReferenceCountry::kCodePropertyName = "Code";
/*static*/ const char* DumpExportReferenceCountry::kNamePropertyName = "Name";


DumpExportReferenceCountry::DumpExportReferenceCountry()
    :
    fHasValueBitmask(0),
    fCode(""),
    fName("")
{
}


DumpExportReferenceCountry::DumpExportReferenceCountry(const BMessage* from)
    :
    fHasValueBitmask(0)
{

    if (from->FindString("Code", &fCode) == B_OK)
        fHasValueBitmask |= kCodeBitmask;
    if (from->FindString("Name", &fName) == B_OK)
        fHasValueBitmask |= kNameBitmask;

}


DumpExportReferenceCountry::~DumpExportReferenceCountry()
{
}


bool
DumpExportReferenceCountry::operator==(const DumpExportReferenceCountry& other) const
{
    if (fHasValueBitmask != other.fHasValueBitmask)
        return false;
    if (0 != (fHasValueBitmask & kCodeBitmask) && fCode != other.fCode)
        return false;
    if (0 != (fHasValueBitmask & kNameBitmask) && fName != other.fName)
        return false;

    return true;
}


bool
DumpExportReferenceCountry::operator!=(const DumpExportReferenceCountry& other) const
{
	return !(*this == other);
}


status_t
DumpExportReferenceCountry::IsValid() const
{
    return IsValid(NULL);
}


status_t
DumpExportReferenceCountry::IsValid(ValidationFailures* failures) const
{
    status_t result = B_OK;

    {
        status_t propResult = IsValidCode(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidName(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }

    return result;
}


void
DumpExportReferenceCountry::_SetCode(const BString& value)
{
    fHasValueBitmask |= kCodeBitmask;
    fCode = value;
}


void
DumpExportReferenceCountry::_UnsetCode()
{
    fHasValueBitmask &= ~kCodeBitmask;
    fCode = "";
}


bool
DumpExportReferenceCountry::IsSetCode() const
{
    return 0 != (fHasValueBitmask & kCodeBitmask);
}


status_t
DumpExportReferenceCountry::IsValidCode() const
{
    return IsValidCode(NULL);
}


status_t
DumpExportReferenceCountry::IsValidCode(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportReferenceCountry::Code() const
{
    return fCode;
}


void
DumpExportReferenceCountry::_SetName(const BString& value)
{
    fHasValueBitmask |= kNameBitmask;
    fName = value;
}


void
DumpExportReferenceCountry::_UnsetName()
{
    fHasValueBitmask &= ~kNameBitmask;
    fName = "";
}


bool
DumpExportReferenceCountry::IsSetName() const
{
    return 0 != (fHasValueBitmask & kNameBitmask);
}


status_t
DumpExportReferenceCountry::IsValidName() const
{
    return IsValidName(NULL);
}


status_t
DumpExportReferenceCountry::IsValidName(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportReferenceCountry::Name() const
{
    return fName;
}



status_t
DumpExportReferenceCountry::Archive(BMessage* into, bool deep) const
{

    status_t result = B_OK;

    if (result == B_OK && 0 != (fHasValueBitmask & kCodeBitmask))
        result = into->AddString("Code", fCode);

    if (result == B_OK && 0 != (fHasValueBitmask & kNameBitmask))
        result = into->AddString("Name", fName);

    return result;
}


DumpExportReferenceCountryBuilder::DumpExportReferenceCountryBuilder()
    :
    fHasValueBitmask(0),
    fSourceRef(),
    fCode(""),
    fName("")
{
}


DumpExportReferenceCountryBuilder::DumpExportReferenceCountryBuilder(const DumpExportReferenceCountryRef& source)
    :
    fHasValueBitmask(0),
    fSourceRef(source),
    fCode(""),
    fName("")
{
}


DumpExportReferenceCountryBuilder::~DumpExportReferenceCountryBuilder()
{
}


void
DumpExportReferenceCountryBuilder::_InitFromSource()
{
    if (fSourceRef.IsSet()) {
        _Init(fSourceRef.Get());
        fSourceRef.Unset();
    }
}


void
DumpExportReferenceCountryBuilder::_Init(const DumpExportReferenceCountry* source)
{
    if (source->IsSetCode()) {
        fHasValueBitmask |= DumpExportReferenceCountry::kCodeBitmask;
        fCode = source->Code();
    }
    if (source->IsSetName()) {
        fHasValueBitmask |= DumpExportReferenceCountry::kNameBitmask;
        fName = source->Name();
    }

}




DumpExportReferenceCountryBuilder&
DumpExportReferenceCountryBuilder::WithCode(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetCode() || fSourceRef->Code() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReferenceCountry::kCodeBitmask;
        fCode = value;
    }
    return *this;
}


DumpExportReferenceCountryBuilder&
DumpExportReferenceCountryBuilder::WithoutCode()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetCode()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportReferenceCountry::kCodeBitmask;
        fCode = "";
    }
    return *this;
}


DumpExportReferenceCountryBuilder&
DumpExportReferenceCountryBuilder::WithName(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetName() || fSourceRef->Name() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReferenceCountry::kNameBitmask;
        fName = value;
    }
    return *this;
}


DumpExportReferenceCountryBuilder&
DumpExportReferenceCountryBuilder::WithoutName()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetName()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportReferenceCountry::kNameBitmask;
        fName = "";
    }
    return *this;
}


DumpExportReferenceCountryRef
DumpExportReferenceCountryBuilder::BuildRef()
{
    if (fSourceRef.IsSet())
        return fSourceRef;

    DumpExportReferenceCountry* result = new DumpExportReferenceCountry();

    if (0 != (fHasValueBitmask & DumpExportReferenceCountry::kCodeBitmask))
        result->_SetCode(fCode);
    if (0 != (fHasValueBitmask & DumpExportReferenceCountry::kNameBitmask))
        result->_SetName(fName);

    return DumpExportReferenceCountryRef(result, true);
}


/*! Sets the builder as if it had no values set. Even if it was initialized
    with an existing object, it will be reset with no values.
*/
DumpExportReferenceCountryBuilder&
DumpExportReferenceCountryBuilder::Clear()
{
    fHasValueBitmask = 0;
    fSourceRef.Unset();
    return *this;
}

#include <Catalog.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "DumpExportReferenceNaturalLanguage"


/*static*/ const uint16 DumpExportReferenceNaturalLanguage::kCodeBitmask = (1 << 0);
/*static*/ const uint16 DumpExportReferenceNaturalLanguage::kCountryCodeBitmask = (1 << 1);
/*static*/ const uint16 DumpExportReferenceNaturalLanguage::kHasDataBitmask = (1 << 2);
/*static*/ const uint16 DumpExportReferenceNaturalLanguage::kHasLocalizationMessagesBitmask = (1 << 3);
/*static*/ const uint16 DumpExportReferenceNaturalLanguage::kIsPopularBitmask = (1 << 4);
/*static*/ const uint16 DumpExportReferenceNaturalLanguage::kLanguageCodeBitmask = (1 << 5);
/*static*/ const uint16 DumpExportReferenceNaturalLanguage::kNameBitmask = (1 << 6);
/*static*/ const uint16 DumpExportReferenceNaturalLanguage::kScriptCodeBitmask = (1 << 7);


/*static*/ const char* DumpExportReferenceNaturalLanguage::kCodePropertyName = "Code";
/*static*/ const char* DumpExportReferenceNaturalLanguage::kCountryCodePropertyName = "CountryCode";
/*static*/ const char* DumpExportReferenceNaturalLanguage::kHasDataPropertyName = "HasData";
/*static*/ const char* DumpExportReferenceNaturalLanguage::kHasLocalizationMessagesPropertyName = "HasLocalizationMessages";
/*static*/ const char* DumpExportReferenceNaturalLanguage::kIsPopularPropertyName = "IsPopular";
/*static*/ const char* DumpExportReferenceNaturalLanguage::kLanguageCodePropertyName = "LanguageCode";
/*static*/ const char* DumpExportReferenceNaturalLanguage::kNamePropertyName = "Name";
/*static*/ const char* DumpExportReferenceNaturalLanguage::kScriptCodePropertyName = "ScriptCode";


DumpExportReferenceNaturalLanguage::DumpExportReferenceNaturalLanguage()
    :
    fHasValueBitmask(0),
    fCode(""),
    fCountryCode(""),
    fHasData(false),
    fHasLocalizationMessages(false),
    fIsPopular(false),
    fLanguageCode(""),
    fName(""),
    fScriptCode("")
{
}


DumpExportReferenceNaturalLanguage::DumpExportReferenceNaturalLanguage(const BMessage* from)
    :
    fHasValueBitmask(0)
{

    if (from->FindString("Code", &fCode) == B_OK)
        fHasValueBitmask |= kCodeBitmask;
    if (from->FindString("CountryCode", &fCountryCode) == B_OK)
        fHasValueBitmask |= kCountryCodeBitmask;
    if (from->FindBool("HasData", &fHasData) == B_OK)
         fHasValueBitmask |= kHasDataBitmask;
    if (from->FindBool("HasLocalizationMessages", &fHasLocalizationMessages) == B_OK)
         fHasValueBitmask |= kHasLocalizationMessagesBitmask;
    if (from->FindBool("IsPopular", &fIsPopular) == B_OK)
         fHasValueBitmask |= kIsPopularBitmask;
    if (from->FindString("LanguageCode", &fLanguageCode) == B_OK)
        fHasValueBitmask |= kLanguageCodeBitmask;
    if (from->FindString("Name", &fName) == B_OK)
        fHasValueBitmask |= kNameBitmask;
    if (from->FindString("ScriptCode", &fScriptCode) == B_OK)
        fHasValueBitmask |= kScriptCodeBitmask;

}


DumpExportReferenceNaturalLanguage::~DumpExportReferenceNaturalLanguage()
{
}


bool
DumpExportReferenceNaturalLanguage::operator==(const DumpExportReferenceNaturalLanguage& other) const
{
    if (fHasValueBitmask != other.fHasValueBitmask)
        return false;
    if (0 != (fHasValueBitmask & kHasDataBitmask) && fHasData != other.fHasData)
        return false;
    if (0 != (fHasValueBitmask & kHasLocalizationMessagesBitmask) && fHasLocalizationMessages != other.fHasLocalizationMessages)
        return false;
    if (0 != (fHasValueBitmask & kIsPopularBitmask) && fIsPopular != other.fIsPopular)
        return false;
    if (0 != (fHasValueBitmask & kCodeBitmask) && fCode != other.fCode)
        return false;
    if (0 != (fHasValueBitmask & kCountryCodeBitmask) && fCountryCode != other.fCountryCode)
        return false;
    if (0 != (fHasValueBitmask & kLanguageCodeBitmask) && fLanguageCode != other.fLanguageCode)
        return false;
    if (0 != (fHasValueBitmask & kNameBitmask) && fName != other.fName)
        return false;
    if (0 != (fHasValueBitmask & kScriptCodeBitmask) && fScriptCode != other.fScriptCode)
        return false;

    return true;
}


bool
DumpExportReferenceNaturalLanguage::operator!=(const DumpExportReferenceNaturalLanguage& other) const
{
	return !(*this == other);
}


status_t
DumpExportReferenceNaturalLanguage::IsValid() const
{
    return IsValid(NULL);
}


status_t
DumpExportReferenceNaturalLanguage::IsValid(ValidationFailures* failures) const
{
    status_t result = B_OK;

    {
        status_t propResult = IsValidCode(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidCountryCode(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidHasData(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidHasLocalizationMessages(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidIsPopular(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidLanguageCode(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidName(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidScriptCode(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }

    return result;
}


void
DumpExportReferenceNaturalLanguage::_SetCode(const BString& value)
{
    fHasValueBitmask |= kCodeBitmask;
    fCode = value;
}


void
DumpExportReferenceNaturalLanguage::_UnsetCode()
{
    fHasValueBitmask &= ~kCodeBitmask;
    fCode = "";
}


bool
DumpExportReferenceNaturalLanguage::IsSetCode() const
{
    return 0 != (fHasValueBitmask & kCodeBitmask);
}


status_t
DumpExportReferenceNaturalLanguage::IsValidCode() const
{
    return IsValidCode(NULL);
}


status_t
DumpExportReferenceNaturalLanguage::IsValidCode(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportReferenceNaturalLanguage::Code() const
{
    return fCode;
}


void
DumpExportReferenceNaturalLanguage::_SetCountryCode(const BString& value)
{
    fHasValueBitmask |= kCountryCodeBitmask;
    fCountryCode = value;
}


void
DumpExportReferenceNaturalLanguage::_UnsetCountryCode()
{
    fHasValueBitmask &= ~kCountryCodeBitmask;
    fCountryCode = "";
}


bool
DumpExportReferenceNaturalLanguage::IsSetCountryCode() const
{
    return 0 != (fHasValueBitmask & kCountryCodeBitmask);
}


status_t
DumpExportReferenceNaturalLanguage::IsValidCountryCode() const
{
    return IsValidCountryCode(NULL);
}


status_t
DumpExportReferenceNaturalLanguage::IsValidCountryCode(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportReferenceNaturalLanguage::CountryCode() const
{
    return fCountryCode;
}


void
DumpExportReferenceNaturalLanguage::_SetHasData(bool value)
{
    fHasValueBitmask |= kHasDataBitmask;
    fHasData = value;
}


void
DumpExportReferenceNaturalLanguage::_UnsetHasData()
{
    fHasValueBitmask &= ~kHasDataBitmask;
    fHasData = false;
}


bool
DumpExportReferenceNaturalLanguage::IsSetHasData() const
{
    return 0 != (fHasValueBitmask & kHasDataBitmask);
}


status_t
DumpExportReferenceNaturalLanguage::IsValidHasData() const
{
    return IsValidHasData(NULL);
}


status_t
DumpExportReferenceNaturalLanguage::IsValidHasData(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


bool
DumpExportReferenceNaturalLanguage::HasData() const
{
    return fHasData;
}


void
DumpExportReferenceNaturalLanguage::_SetHasLocalizationMessages(bool value)
{
    fHasValueBitmask |= kHasLocalizationMessagesBitmask;
    fHasLocalizationMessages = value;
}


void
DumpExportReferenceNaturalLanguage::_UnsetHasLocalizationMessages()
{
    fHasValueBitmask &= ~kHasLocalizationMessagesBitmask;
    fHasLocalizationMessages = false;
}


bool
DumpExportReferenceNaturalLanguage::IsSetHasLocalizationMessages() const
{
    return 0 != (fHasValueBitmask & kHasLocalizationMessagesBitmask);
}


status_t
DumpExportReferenceNaturalLanguage::IsValidHasLocalizationMessages() const
{
    return IsValidHasLocalizationMessages(NULL);
}


status_t
DumpExportReferenceNaturalLanguage::IsValidHasLocalizationMessages(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


bool
DumpExportReferenceNaturalLanguage::HasLocalizationMessages() const
{
    return fHasLocalizationMessages;
}


void
DumpExportReferenceNaturalLanguage::_SetIsPopular(bool value)
{
    fHasValueBitmask |= kIsPopularBitmask;
    fIsPopular = value;
}


void
DumpExportReferenceNaturalLanguage::_UnsetIsPopular()
{
    fHasValueBitmask &= ~kIsPopularBitmask;
    fIsPopular = false;
}


bool
DumpExportReferenceNaturalLanguage::IsSetIsPopular() const
{
    return 0 != (fHasValueBitmask & kIsPopularBitmask);
}


status_t
DumpExportReferenceNaturalLanguage::IsValidIsPopular() const
{
    return IsValidIsPopular(NULL);
}


status_t
DumpExportReferenceNaturalLanguage::IsValidIsPopular(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


bool
DumpExportReferenceNaturalLanguage::IsPopular() const
{
    return fIsPopular;
}


void
DumpExportReferenceNaturalLanguage::_SetLanguageCode(const BString& value)
{
    fHasValueBitmask |= kLanguageCodeBitmask;
    fLanguageCode = value;
}


void
DumpExportReferenceNaturalLanguage::_UnsetLanguageCode()
{
    fHasValueBitmask &= ~kLanguageCodeBitmask;
    fLanguageCode = "";
}


bool
DumpExportReferenceNaturalLanguage::IsSetLanguageCode() const
{
    return 0 != (fHasValueBitmask & kLanguageCodeBitmask);
}


status_t
DumpExportReferenceNaturalLanguage::IsValidLanguageCode() const
{
    return IsValidLanguageCode(NULL);
}


status_t
DumpExportReferenceNaturalLanguage::IsValidLanguageCode(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportReferenceNaturalLanguage::LanguageCode() const
{
    return fLanguageCode;
}


void
DumpExportReferenceNaturalLanguage::_SetName(const BString& value)
{
    fHasValueBitmask |= kNameBitmask;
    fName = value;
}


void
DumpExportReferenceNaturalLanguage::_UnsetName()
{
    fHasValueBitmask &= ~kNameBitmask;
    fName = "";
}


bool
DumpExportReferenceNaturalLanguage::IsSetName() const
{
    return 0 != (fHasValueBitmask & kNameBitmask);
}


status_t
DumpExportReferenceNaturalLanguage::IsValidName() const
{
    return IsValidName(NULL);
}


status_t
DumpExportReferenceNaturalLanguage::IsValidName(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportReferenceNaturalLanguage::Name() const
{
    return fName;
}


void
DumpExportReferenceNaturalLanguage::_SetScriptCode(const BString& value)
{
    fHasValueBitmask |= kScriptCodeBitmask;
    fScriptCode = value;
}


void
DumpExportReferenceNaturalLanguage::_UnsetScriptCode()
{
    fHasValueBitmask &= ~kScriptCodeBitmask;
    fScriptCode = "";
}


bool
DumpExportReferenceNaturalLanguage::IsSetScriptCode() const
{
    return 0 != (fHasValueBitmask & kScriptCodeBitmask);
}


status_t
DumpExportReferenceNaturalLanguage::IsValidScriptCode() const
{
    return IsValidScriptCode(NULL);
}


status_t
DumpExportReferenceNaturalLanguage::IsValidScriptCode(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportReferenceNaturalLanguage::ScriptCode() const
{
    return fScriptCode;
}



status_t
DumpExportReferenceNaturalLanguage::Archive(BMessage* into, bool deep) const
{

    status_t result = B_OK;

    if (result == B_OK && 0 != (fHasValueBitmask & kCodeBitmask))
        result = into->AddString("Code", fCode);

    if (result == B_OK && 0 != (fHasValueBitmask & kCountryCodeBitmask))
        result = into->AddString("CountryCode", fCountryCode);

    if (result == B_OK && 0 != (fHasValueBitmask & kHasDataBitmask))
        result = into->AddBool("HasData", fHasData);

    if (result == B_OK && 0 != (fHasValueBitmask & kHasLocalizationMessagesBitmask))
        result = into->AddBool("HasLocalizationMessages", fHasLocalizationMessages);

    if (result == B_OK && 0 != (fHasValueBitmask & kIsPopularBitmask))
        result = into->AddBool("IsPopular", fIsPopular);

    if (result == B_OK && 0 != (fHasValueBitmask & kLanguageCodeBitmask))
        result = into->AddString("LanguageCode", fLanguageCode);

    if (result == B_OK && 0 != (fHasValueBitmask & kNameBitmask))
        result = into->AddString("Name", fName);

    if (result == B_OK && 0 != (fHasValueBitmask & kScriptCodeBitmask))
        result = into->AddString("ScriptCode", fScriptCode);

    return result;
}


DumpExportReferenceNaturalLanguageBuilder::DumpExportReferenceNaturalLanguageBuilder()
    :
    fHasValueBitmask(0),
    fSourceRef(),
    fCode(""),
    fCountryCode(""),
    fHasData(false),
    fHasLocalizationMessages(false),
    fIsPopular(false),
    fLanguageCode(""),
    fName(""),
    fScriptCode("")
{
}


DumpExportReferenceNaturalLanguageBuilder::DumpExportReferenceNaturalLanguageBuilder(const DumpExportReferenceNaturalLanguageRef& source)
    :
    fHasValueBitmask(0),
    fSourceRef(source),
    fCode(""),
    fCountryCode(""),
    fHasData(false),
    fHasLocalizationMessages(false),
    fIsPopular(false),
    fLanguageCode(""),
    fName(""),
    fScriptCode("")
{
}


DumpExportReferenceNaturalLanguageBuilder::~DumpExportReferenceNaturalLanguageBuilder()
{
}


void
DumpExportReferenceNaturalLanguageBuilder::_InitFromSource()
{
    if (fSourceRef.IsSet()) {
        _Init(fSourceRef.Get());
        fSourceRef.Unset();
    }
}


void
DumpExportReferenceNaturalLanguageBuilder::_Init(const DumpExportReferenceNaturalLanguage* source)
{
    if (source->IsSetCode()) {
        fHasValueBitmask |= DumpExportReferenceNaturalLanguage::kCodeBitmask;
        fCode = source->Code();
    }
    if (source->IsSetCountryCode()) {
        fHasValueBitmask |= DumpExportReferenceNaturalLanguage::kCountryCodeBitmask;
        fCountryCode = source->CountryCode();
    }
    if (source->IsSetHasData()) {
        fHasValueBitmask |= DumpExportReferenceNaturalLanguage::kHasDataBitmask;
        fHasData = source->HasData();
    }
    if (source->IsSetHasLocalizationMessages()) {
        fHasValueBitmask |= DumpExportReferenceNaturalLanguage::kHasLocalizationMessagesBitmask;
        fHasLocalizationMessages = source->HasLocalizationMessages();
    }
    if (source->IsSetIsPopular()) {
        fHasValueBitmask |= DumpExportReferenceNaturalLanguage::kIsPopularBitmask;
        fIsPopular = source->IsPopular();
    }
    if (source->IsSetLanguageCode()) {
        fHasValueBitmask |= DumpExportReferenceNaturalLanguage::kLanguageCodeBitmask;
        fLanguageCode = source->LanguageCode();
    }
    if (source->IsSetName()) {
        fHasValueBitmask |= DumpExportReferenceNaturalLanguage::kNameBitmask;
        fName = source->Name();
    }
    if (source->IsSetScriptCode()) {
        fHasValueBitmask |= DumpExportReferenceNaturalLanguage::kScriptCodeBitmask;
        fScriptCode = source->ScriptCode();
    }

}




DumpExportReferenceNaturalLanguageBuilder&
DumpExportReferenceNaturalLanguageBuilder::WithCode(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetCode() || fSourceRef->Code() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReferenceNaturalLanguage::kCodeBitmask;
        fCode = value;
    }
    return *this;
}


DumpExportReferenceNaturalLanguageBuilder&
DumpExportReferenceNaturalLanguageBuilder::WithoutCode()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetCode()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportReferenceNaturalLanguage::kCodeBitmask;
        fCode = "";
    }
    return *this;
}


DumpExportReferenceNaturalLanguageBuilder&
DumpExportReferenceNaturalLanguageBuilder::WithCountryCode(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetCountryCode() || fSourceRef->CountryCode() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReferenceNaturalLanguage::kCountryCodeBitmask;
        fCountryCode = value;
    }
    return *this;
}


DumpExportReferenceNaturalLanguageBuilder&
DumpExportReferenceNaturalLanguageBuilder::WithoutCountryCode()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetCountryCode()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportReferenceNaturalLanguage::kCountryCodeBitmask;
        fCountryCode = "";
    }
    return *this;
}


DumpExportReferenceNaturalLanguageBuilder&
DumpExportReferenceNaturalLanguageBuilder::WithHasData(bool value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetHasData() || fSourceRef->HasData() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReferenceNaturalLanguage::kHasDataBitmask;
        fHasData = value;
    }
    return *this;
}


DumpExportReferenceNaturalLanguageBuilder&
DumpExportReferenceNaturalLanguageBuilder::WithoutHasData()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetHasData()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportReferenceNaturalLanguage::kHasDataBitmask;
        fHasData = false;
    }
    return *this;
}


DumpExportReferenceNaturalLanguageBuilder&
DumpExportReferenceNaturalLanguageBuilder::WithHasLocalizationMessages(bool value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetHasLocalizationMessages() || fSourceRef->HasLocalizationMessages() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReferenceNaturalLanguage::kHasLocalizationMessagesBitmask;
        fHasLocalizationMessages = value;
    }
    return *this;
}


DumpExportReferenceNaturalLanguageBuilder&
DumpExportReferenceNaturalLanguageBuilder::WithoutHasLocalizationMessages()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetHasLocalizationMessages()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportReferenceNaturalLanguage::kHasLocalizationMessagesBitmask;
        fHasLocalizationMessages = false;
    }
    return *this;
}


DumpExportReferenceNaturalLanguageBuilder&
DumpExportReferenceNaturalLanguageBuilder::WithIsPopular(bool value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetIsPopular() || fSourceRef->IsPopular() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReferenceNaturalLanguage::kIsPopularBitmask;
        fIsPopular = value;
    }
    return *this;
}


DumpExportReferenceNaturalLanguageBuilder&
DumpExportReferenceNaturalLanguageBuilder::WithoutIsPopular()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetIsPopular()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportReferenceNaturalLanguage::kIsPopularBitmask;
        fIsPopular = false;
    }
    return *this;
}


DumpExportReferenceNaturalLanguageBuilder&
DumpExportReferenceNaturalLanguageBuilder::WithLanguageCode(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetLanguageCode() || fSourceRef->LanguageCode() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReferenceNaturalLanguage::kLanguageCodeBitmask;
        fLanguageCode = value;
    }
    return *this;
}


DumpExportReferenceNaturalLanguageBuilder&
DumpExportReferenceNaturalLanguageBuilder::WithoutLanguageCode()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetLanguageCode()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportReferenceNaturalLanguage::kLanguageCodeBitmask;
        fLanguageCode = "";
    }
    return *this;
}


DumpExportReferenceNaturalLanguageBuilder&
DumpExportReferenceNaturalLanguageBuilder::WithName(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetName() || fSourceRef->Name() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReferenceNaturalLanguage::kNameBitmask;
        fName = value;
    }
    return *this;
}


DumpExportReferenceNaturalLanguageBuilder&
DumpExportReferenceNaturalLanguageBuilder::WithoutName()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetName()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportReferenceNaturalLanguage::kNameBitmask;
        fName = "";
    }
    return *this;
}


DumpExportReferenceNaturalLanguageBuilder&
DumpExportReferenceNaturalLanguageBuilder::WithScriptCode(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetScriptCode() || fSourceRef->ScriptCode() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReferenceNaturalLanguage::kScriptCodeBitmask;
        fScriptCode = value;
    }
    return *this;
}


DumpExportReferenceNaturalLanguageBuilder&
DumpExportReferenceNaturalLanguageBuilder::WithoutScriptCode()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetScriptCode()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportReferenceNaturalLanguage::kScriptCodeBitmask;
        fScriptCode = "";
    }
    return *this;
}


DumpExportReferenceNaturalLanguageRef
DumpExportReferenceNaturalLanguageBuilder::BuildRef()
{
    if (fSourceRef.IsSet())
        return fSourceRef;

    DumpExportReferenceNaturalLanguage* result = new DumpExportReferenceNaturalLanguage();

    if (0 != (fHasValueBitmask & DumpExportReferenceNaturalLanguage::kCodeBitmask))
        result->_SetCode(fCode);
    if (0 != (fHasValueBitmask & DumpExportReferenceNaturalLanguage::kCountryCodeBitmask))
        result->_SetCountryCode(fCountryCode);
    if (0 != (fHasValueBitmask & DumpExportReferenceNaturalLanguage::kHasDataBitmask))
        result->_SetHasData(fHasData);
    if (0 != (fHasValueBitmask & DumpExportReferenceNaturalLanguage::kHasLocalizationMessagesBitmask))
        result->_SetHasLocalizationMessages(fHasLocalizationMessages);
    if (0 != (fHasValueBitmask & DumpExportReferenceNaturalLanguage::kIsPopularBitmask))
        result->_SetIsPopular(fIsPopular);
    if (0 != (fHasValueBitmask & DumpExportReferenceNaturalLanguage::kLanguageCodeBitmask))
        result->_SetLanguageCode(fLanguageCode);
    if (0 != (fHasValueBitmask & DumpExportReferenceNaturalLanguage::kNameBitmask))
        result->_SetName(fName);
    if (0 != (fHasValueBitmask & DumpExportReferenceNaturalLanguage::kScriptCodeBitmask))
        result->_SetScriptCode(fScriptCode);

    return DumpExportReferenceNaturalLanguageRef(result, true);
}


/*! Sets the builder as if it had no values set. Even if it was initialized
    with an existing object, it will be reset with no values.
*/
DumpExportReferenceNaturalLanguageBuilder&
DumpExportReferenceNaturalLanguageBuilder::Clear()
{
    fHasValueBitmask = 0;
    fSourceRef.Unset();
    return *this;
}

#include <Catalog.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "DumpExportReferencePkgCategory"


/*static*/ const uint16 DumpExportReferencePkgCategory::kCodeBitmask = (1 << 0);
/*static*/ const uint16 DumpExportReferencePkgCategory::kNameBitmask = (1 << 1);


/*static*/ const char* DumpExportReferencePkgCategory::kCodePropertyName = "Code";
/*static*/ const char* DumpExportReferencePkgCategory::kNamePropertyName = "Name";


DumpExportReferencePkgCategory::DumpExportReferencePkgCategory()
    :
    fHasValueBitmask(0),
    fCode(""),
    fName("")
{
}


DumpExportReferencePkgCategory::DumpExportReferencePkgCategory(const BMessage* from)
    :
    fHasValueBitmask(0)
{

    if (from->FindString("Code", &fCode) == B_OK)
        fHasValueBitmask |= kCodeBitmask;
    if (from->FindString("Name", &fName) == B_OK)
        fHasValueBitmask |= kNameBitmask;

}


DumpExportReferencePkgCategory::~DumpExportReferencePkgCategory()
{
}


bool
DumpExportReferencePkgCategory::operator==(const DumpExportReferencePkgCategory& other) const
{
    if (fHasValueBitmask != other.fHasValueBitmask)
        return false;
    if (0 != (fHasValueBitmask & kCodeBitmask) && fCode != other.fCode)
        return false;
    if (0 != (fHasValueBitmask & kNameBitmask) && fName != other.fName)
        return false;

    return true;
}


bool
DumpExportReferencePkgCategory::operator!=(const DumpExportReferencePkgCategory& other) const
{
	return !(*this == other);
}


status_t
DumpExportReferencePkgCategory::IsValid() const
{
    return IsValid(NULL);
}


status_t
DumpExportReferencePkgCategory::IsValid(ValidationFailures* failures) const
{
    status_t result = B_OK;

    {
        status_t propResult = IsValidCode(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidName(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }

    return result;
}


void
DumpExportReferencePkgCategory::_SetCode(const BString& value)
{
    fHasValueBitmask |= kCodeBitmask;
    fCode = value;
}


void
DumpExportReferencePkgCategory::_UnsetCode()
{
    fHasValueBitmask &= ~kCodeBitmask;
    fCode = "";
}


bool
DumpExportReferencePkgCategory::IsSetCode() const
{
    return 0 != (fHasValueBitmask & kCodeBitmask);
}


status_t
DumpExportReferencePkgCategory::IsValidCode() const
{
    return IsValidCode(NULL);
}


status_t
DumpExportReferencePkgCategory::IsValidCode(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportReferencePkgCategory::Code() const
{
    return fCode;
}


void
DumpExportReferencePkgCategory::_SetName(const BString& value)
{
    fHasValueBitmask |= kNameBitmask;
    fName = value;
}


void
DumpExportReferencePkgCategory::_UnsetName()
{
    fHasValueBitmask &= ~kNameBitmask;
    fName = "";
}


bool
DumpExportReferencePkgCategory::IsSetName() const
{
    return 0 != (fHasValueBitmask & kNameBitmask);
}


status_t
DumpExportReferencePkgCategory::IsValidName() const
{
    return IsValidName(NULL);
}


status_t
DumpExportReferencePkgCategory::IsValidName(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportReferencePkgCategory::Name() const
{
    return fName;
}



status_t
DumpExportReferencePkgCategory::Archive(BMessage* into, bool deep) const
{

    status_t result = B_OK;

    if (result == B_OK && 0 != (fHasValueBitmask & kCodeBitmask))
        result = into->AddString("Code", fCode);

    if (result == B_OK && 0 != (fHasValueBitmask & kNameBitmask))
        result = into->AddString("Name", fName);

    return result;
}


DumpExportReferencePkgCategoryBuilder::DumpExportReferencePkgCategoryBuilder()
    :
    fHasValueBitmask(0),
    fSourceRef(),
    fCode(""),
    fName("")
{
}


DumpExportReferencePkgCategoryBuilder::DumpExportReferencePkgCategoryBuilder(const DumpExportReferencePkgCategoryRef& source)
    :
    fHasValueBitmask(0),
    fSourceRef(source),
    fCode(""),
    fName("")
{
}


DumpExportReferencePkgCategoryBuilder::~DumpExportReferencePkgCategoryBuilder()
{
}


void
DumpExportReferencePkgCategoryBuilder::_InitFromSource()
{
    if (fSourceRef.IsSet()) {
        _Init(fSourceRef.Get());
        fSourceRef.Unset();
    }
}


void
DumpExportReferencePkgCategoryBuilder::_Init(const DumpExportReferencePkgCategory* source)
{
    if (source->IsSetCode()) {
        fHasValueBitmask |= DumpExportReferencePkgCategory::kCodeBitmask;
        fCode = source->Code();
    }
    if (source->IsSetName()) {
        fHasValueBitmask |= DumpExportReferencePkgCategory::kNameBitmask;
        fName = source->Name();
    }

}




DumpExportReferencePkgCategoryBuilder&
DumpExportReferencePkgCategoryBuilder::WithCode(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetCode() || fSourceRef->Code() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReferencePkgCategory::kCodeBitmask;
        fCode = value;
    }
    return *this;
}


DumpExportReferencePkgCategoryBuilder&
DumpExportReferencePkgCategoryBuilder::WithoutCode()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetCode()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportReferencePkgCategory::kCodeBitmask;
        fCode = "";
    }
    return *this;
}


DumpExportReferencePkgCategoryBuilder&
DumpExportReferencePkgCategoryBuilder::WithName(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetName() || fSourceRef->Name() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReferencePkgCategory::kNameBitmask;
        fName = value;
    }
    return *this;
}


DumpExportReferencePkgCategoryBuilder&
DumpExportReferencePkgCategoryBuilder::WithoutName()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetName()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportReferencePkgCategory::kNameBitmask;
        fName = "";
    }
    return *this;
}


DumpExportReferencePkgCategoryRef
DumpExportReferencePkgCategoryBuilder::BuildRef()
{
    if (fSourceRef.IsSet())
        return fSourceRef;

    DumpExportReferencePkgCategory* result = new DumpExportReferencePkgCategory();

    if (0 != (fHasValueBitmask & DumpExportReferencePkgCategory::kCodeBitmask))
        result->_SetCode(fCode);
    if (0 != (fHasValueBitmask & DumpExportReferencePkgCategory::kNameBitmask))
        result->_SetName(fName);

    return DumpExportReferencePkgCategoryRef(result, true);
}


/*! Sets the builder as if it had no values set. Even if it was initialized
    with an existing object, it will be reset with no values.
*/
DumpExportReferencePkgCategoryBuilder&
DumpExportReferencePkgCategoryBuilder::Clear()
{
    fHasValueBitmask = 0;
    fSourceRef.Unset();
    return *this;
}

#include <Catalog.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "DumpExportReferenceUserRatingStability"


/*static*/ const uint16 DumpExportReferenceUserRatingStability::kCodeBitmask = (1 << 0);
/*static*/ const uint16 DumpExportReferenceUserRatingStability::kNameBitmask = (1 << 1);
/*static*/ const uint16 DumpExportReferenceUserRatingStability::kOrderingBitmask = (1 << 2);


/*static*/ const char* DumpExportReferenceUserRatingStability::kCodePropertyName = "Code";
/*static*/ const char* DumpExportReferenceUserRatingStability::kNamePropertyName = "Name";
/*static*/ const char* DumpExportReferenceUserRatingStability::kOrderingPropertyName = "Ordering";


DumpExportReferenceUserRatingStability::DumpExportReferenceUserRatingStability()
    :
    fHasValueBitmask(0),
    fCode(""),
    fName(""),
    fOrdering(0)
{
}


DumpExportReferenceUserRatingStability::DumpExportReferenceUserRatingStability(const BMessage* from)
    :
    fHasValueBitmask(0)
{

    if (from->FindString("Code", &fCode) == B_OK)
        fHasValueBitmask |= kCodeBitmask;
    if (from->FindString("Name", &fName) == B_OK)
        fHasValueBitmask |= kNameBitmask;
    if (from->FindInt64("Ordering", &fOrdering) == B_OK)
         fHasValueBitmask |= kOrderingBitmask;

}


DumpExportReferenceUserRatingStability::~DumpExportReferenceUserRatingStability()
{
}


bool
DumpExportReferenceUserRatingStability::operator==(const DumpExportReferenceUserRatingStability& other) const
{
    if (fHasValueBitmask != other.fHasValueBitmask)
        return false;
    if (0 != (fHasValueBitmask & kOrderingBitmask) && fOrdering != other.fOrdering)
        return false;
    if (0 != (fHasValueBitmask & kCodeBitmask) && fCode != other.fCode)
        return false;
    if (0 != (fHasValueBitmask & kNameBitmask) && fName != other.fName)
        return false;

    return true;
}


bool
DumpExportReferenceUserRatingStability::operator!=(const DumpExportReferenceUserRatingStability& other) const
{
	return !(*this == other);
}


status_t
DumpExportReferenceUserRatingStability::IsValid() const
{
    return IsValid(NULL);
}


status_t
DumpExportReferenceUserRatingStability::IsValid(ValidationFailures* failures) const
{
    status_t result = B_OK;

    {
        status_t propResult = IsValidCode(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidName(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidOrdering(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }

    return result;
}


void
DumpExportReferenceUserRatingStability::_SetCode(const BString& value)
{
    fHasValueBitmask |= kCodeBitmask;
    fCode = value;
}


void
DumpExportReferenceUserRatingStability::_UnsetCode()
{
    fHasValueBitmask &= ~kCodeBitmask;
    fCode = "";
}


bool
DumpExportReferenceUserRatingStability::IsSetCode() const
{
    return 0 != (fHasValueBitmask & kCodeBitmask);
}


status_t
DumpExportReferenceUserRatingStability::IsValidCode() const
{
    return IsValidCode(NULL);
}


status_t
DumpExportReferenceUserRatingStability::IsValidCode(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportReferenceUserRatingStability::Code() const
{
    return fCode;
}


void
DumpExportReferenceUserRatingStability::_SetName(const BString& value)
{
    fHasValueBitmask |= kNameBitmask;
    fName = value;
}


void
DumpExportReferenceUserRatingStability::_UnsetName()
{
    fHasValueBitmask &= ~kNameBitmask;
    fName = "";
}


bool
DumpExportReferenceUserRatingStability::IsSetName() const
{
    return 0 != (fHasValueBitmask & kNameBitmask);
}


status_t
DumpExportReferenceUserRatingStability::IsValidName() const
{
    return IsValidName(NULL);
}


status_t
DumpExportReferenceUserRatingStability::IsValidName(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportReferenceUserRatingStability::Name() const
{
    return fName;
}


void
DumpExportReferenceUserRatingStability::_SetOrdering(int64 value)
{
    fHasValueBitmask |= kOrderingBitmask;
    fOrdering = value;
}


void
DumpExportReferenceUserRatingStability::_UnsetOrdering()
{
    fHasValueBitmask &= ~kOrderingBitmask;
    fOrdering = 0;
}


bool
DumpExportReferenceUserRatingStability::IsSetOrdering() const
{
    return 0 != (fHasValueBitmask & kOrderingBitmask);
}


status_t
DumpExportReferenceUserRatingStability::IsValidOrdering() const
{
    return IsValidOrdering(NULL);
}


status_t
DumpExportReferenceUserRatingStability::IsValidOrdering(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


int64
DumpExportReferenceUserRatingStability::Ordering() const
{
    return fOrdering;
}



status_t
DumpExportReferenceUserRatingStability::Archive(BMessage* into, bool deep) const
{

    status_t result = B_OK;

    if (result == B_OK && 0 != (fHasValueBitmask & kCodeBitmask))
        result = into->AddString("Code", fCode);

    if (result == B_OK && 0 != (fHasValueBitmask & kNameBitmask))
        result = into->AddString("Name", fName);

    if (result == B_OK && 0 != (fHasValueBitmask & kOrderingBitmask))
        result = into->AddInt64("Ordering", fOrdering);

    return result;
}


DumpExportReferenceUserRatingStabilityBuilder::DumpExportReferenceUserRatingStabilityBuilder()
    :
    fHasValueBitmask(0),
    fSourceRef(),
    fCode(""),
    fName(""),
    fOrdering(0)
{
}


DumpExportReferenceUserRatingStabilityBuilder::DumpExportReferenceUserRatingStabilityBuilder(const DumpExportReferenceUserRatingStabilityRef& source)
    :
    fHasValueBitmask(0),
    fSourceRef(source),
    fCode(""),
    fName(""),
    fOrdering(0)
{
}


DumpExportReferenceUserRatingStabilityBuilder::~DumpExportReferenceUserRatingStabilityBuilder()
{
}


void
DumpExportReferenceUserRatingStabilityBuilder::_InitFromSource()
{
    if (fSourceRef.IsSet()) {
        _Init(fSourceRef.Get());
        fSourceRef.Unset();
    }
}


void
DumpExportReferenceUserRatingStabilityBuilder::_Init(const DumpExportReferenceUserRatingStability* source)
{
    if (source->IsSetCode()) {
        fHasValueBitmask |= DumpExportReferenceUserRatingStability::kCodeBitmask;
        fCode = source->Code();
    }
    if (source->IsSetName()) {
        fHasValueBitmask |= DumpExportReferenceUserRatingStability::kNameBitmask;
        fName = source->Name();
    }
    if (source->IsSetOrdering()) {
        fHasValueBitmask |= DumpExportReferenceUserRatingStability::kOrderingBitmask;
        fOrdering = source->Ordering();
    }

}




DumpExportReferenceUserRatingStabilityBuilder&
DumpExportReferenceUserRatingStabilityBuilder::WithCode(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetCode() || fSourceRef->Code() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReferenceUserRatingStability::kCodeBitmask;
        fCode = value;
    }
    return *this;
}


DumpExportReferenceUserRatingStabilityBuilder&
DumpExportReferenceUserRatingStabilityBuilder::WithoutCode()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetCode()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportReferenceUserRatingStability::kCodeBitmask;
        fCode = "";
    }
    return *this;
}


DumpExportReferenceUserRatingStabilityBuilder&
DumpExportReferenceUserRatingStabilityBuilder::WithName(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetName() || fSourceRef->Name() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReferenceUserRatingStability::kNameBitmask;
        fName = value;
    }
    return *this;
}


DumpExportReferenceUserRatingStabilityBuilder&
DumpExportReferenceUserRatingStabilityBuilder::WithoutName()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetName()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportReferenceUserRatingStability::kNameBitmask;
        fName = "";
    }
    return *this;
}


DumpExportReferenceUserRatingStabilityBuilder&
DumpExportReferenceUserRatingStabilityBuilder::WithOrdering(int64 value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetOrdering() || fSourceRef->Ordering() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReferenceUserRatingStability::kOrderingBitmask;
        fOrdering = value;
    }
    return *this;
}


DumpExportReferenceUserRatingStabilityBuilder&
DumpExportReferenceUserRatingStabilityBuilder::WithoutOrdering()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetOrdering()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportReferenceUserRatingStability::kOrderingBitmask;
        fOrdering = 0;
    }
    return *this;
}


DumpExportReferenceUserRatingStabilityRef
DumpExportReferenceUserRatingStabilityBuilder::BuildRef()
{
    if (fSourceRef.IsSet())
        return fSourceRef;

    DumpExportReferenceUserRatingStability* result = new DumpExportReferenceUserRatingStability();

    if (0 != (fHasValueBitmask & DumpExportReferenceUserRatingStability::kCodeBitmask))
        result->_SetCode(fCode);
    if (0 != (fHasValueBitmask & DumpExportReferenceUserRatingStability::kNameBitmask))
        result->_SetName(fName);
    if (0 != (fHasValueBitmask & DumpExportReferenceUserRatingStability::kOrderingBitmask))
        result->_SetOrdering(fOrdering);

    return DumpExportReferenceUserRatingStabilityRef(result, true);
}


/*! Sets the builder as if it had no values set. Even if it was initialized
    with an existing object, it will be reset with no values.
*/
DumpExportReferenceUserRatingStabilityBuilder&
DumpExportReferenceUserRatingStabilityBuilder::Clear()
{
    fHasValueBitmask = 0;
    fSourceRef.Unset();
    return *this;
}

#include <Catalog.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "DumpExportReference"


/*static*/ const uint16 DumpExportReference::kCountriesBitmask = (1 << 0);
/*static*/ const uint16 DumpExportReference::kNaturalLanguagesBitmask = (1 << 1);
/*static*/ const uint16 DumpExportReference::kPkgCategoriesBitmask = (1 << 2);
/*static*/ const uint16 DumpExportReference::kUserRatingStabilitiesBitmask = (1 << 3);


/*static*/ const char* DumpExportReference::kCountriesPropertyName = "Countries";
/*static*/ const char* DumpExportReference::kNaturalLanguagesPropertyName = "NaturalLanguages";
/*static*/ const char* DumpExportReference::kPkgCategoriesPropertyName = "PkgCategories";
/*static*/ const char* DumpExportReference::kUserRatingStabilitiesPropertyName = "UserRatingStabilities";


DumpExportReference::DumpExportReference()
    :
    fHasValueBitmask(0),
    fCountries(std::vector<DumpExportReferenceCountryRef>()),
    fNaturalLanguages(std::vector<DumpExportReferenceNaturalLanguageRef>()),
    fPkgCategories(std::vector<DumpExportReferencePkgCategoryRef>()),
    fUserRatingStabilities(std::vector<DumpExportReferenceUserRatingStabilityRef>())
{
}


DumpExportReference::DumpExportReference(const BMessage* from)
    :
    fHasValueBitmask(0)
{
    bool arrayIsSet;
    BString arrayItemKey;

    if (from->FindBool("Countries_isSet", &arrayIsSet) == B_OK && arrayIsSet) {
        status_t arrayItemFindResult = B_OK;

        for (int32 i = 0; arrayItemFindResult == B_OK; i++) {
            arrayItemKey.SetToFormat("Countries_%" B_PRId32, i);
            BMessage arrayItemMessage;
            arrayItemFindResult = from->FindMessage(arrayItemKey, &arrayItemMessage);
            if (arrayItemFindResult == B_OK) {
                DumpExportReferenceCountry* arrayItemObject = new DumpExportReferenceCountry(&arrayItemMessage);
                fCountries.push_back(DumpExportReferenceCountryRef(arrayItemObject, true));
            }
        }
    }
    if (from->FindBool("NaturalLanguages_isSet", &arrayIsSet) == B_OK && arrayIsSet) {
        status_t arrayItemFindResult = B_OK;

        for (int32 i = 0; arrayItemFindResult == B_OK; i++) {
            arrayItemKey.SetToFormat("NaturalLanguages_%" B_PRId32, i);
            BMessage arrayItemMessage;
            arrayItemFindResult = from->FindMessage(arrayItemKey, &arrayItemMessage);
            if (arrayItemFindResult == B_OK) {
                DumpExportReferenceNaturalLanguage* arrayItemObject = new DumpExportReferenceNaturalLanguage(&arrayItemMessage);
                fNaturalLanguages.push_back(DumpExportReferenceNaturalLanguageRef(arrayItemObject, true));
            }
        }
    }
    if (from->FindBool("PkgCategories_isSet", &arrayIsSet) == B_OK && arrayIsSet) {
        status_t arrayItemFindResult = B_OK;

        for (int32 i = 0; arrayItemFindResult == B_OK; i++) {
            arrayItemKey.SetToFormat("PkgCategories_%" B_PRId32, i);
            BMessage arrayItemMessage;
            arrayItemFindResult = from->FindMessage(arrayItemKey, &arrayItemMessage);
            if (arrayItemFindResult == B_OK) {
                DumpExportReferencePkgCategory* arrayItemObject = new DumpExportReferencePkgCategory(&arrayItemMessage);
                fPkgCategories.push_back(DumpExportReferencePkgCategoryRef(arrayItemObject, true));
            }
        }
    }
    if (from->FindBool("UserRatingStabilities_isSet", &arrayIsSet) == B_OK && arrayIsSet) {
        status_t arrayItemFindResult = B_OK;

        for (int32 i = 0; arrayItemFindResult == B_OK; i++) {
            arrayItemKey.SetToFormat("UserRatingStabilities_%" B_PRId32, i);
            BMessage arrayItemMessage;
            arrayItemFindResult = from->FindMessage(arrayItemKey, &arrayItemMessage);
            if (arrayItemFindResult == B_OK) {
                DumpExportReferenceUserRatingStability* arrayItemObject = new DumpExportReferenceUserRatingStability(&arrayItemMessage);
                fUserRatingStabilities.push_back(DumpExportReferenceUserRatingStabilityRef(arrayItemObject, true));
            }
        }
    }

}


DumpExportReference::~DumpExportReference()
{
}


bool
DumpExportReference::operator==(const DumpExportReference& other) const
{
    if (fHasValueBitmask != other.fHasValueBitmask)
        return false;
    if (0 != (fHasValueBitmask & kCountriesBitmask)) {
        if (fCountries.size() != other.fCountries.size())
            return false;
        for (int32 i = fCountries.size() - 1; i >= 0; i--) {
            if (*(fCountries[i].Get()) != *(other.fCountries[i].Get()))
                return false;

        }
    }
    if (0 != (fHasValueBitmask & kNaturalLanguagesBitmask)) {
        if (fNaturalLanguages.size() != other.fNaturalLanguages.size())
            return false;
        for (int32 i = fNaturalLanguages.size() - 1; i >= 0; i--) {
            if (*(fNaturalLanguages[i].Get()) != *(other.fNaturalLanguages[i].Get()))
                return false;

        }
    }
    if (0 != (fHasValueBitmask & kPkgCategoriesBitmask)) {
        if (fPkgCategories.size() != other.fPkgCategories.size())
            return false;
        for (int32 i = fPkgCategories.size() - 1; i >= 0; i--) {
            if (*(fPkgCategories[i].Get()) != *(other.fPkgCategories[i].Get()))
                return false;

        }
    }
    if (0 != (fHasValueBitmask & kUserRatingStabilitiesBitmask)) {
        if (fUserRatingStabilities.size() != other.fUserRatingStabilities.size())
            return false;
        for (int32 i = fUserRatingStabilities.size() - 1; i >= 0; i--) {
            if (*(fUserRatingStabilities[i].Get()) != *(other.fUserRatingStabilities[i].Get()))
                return false;

        }
    }

    return true;
}


bool
DumpExportReference::operator!=(const DumpExportReference& other) const
{
	return !(*this == other);
}


status_t
DumpExportReference::IsValid() const
{
    return IsValid(NULL);
}


status_t
DumpExportReference::IsValid(ValidationFailures* failures) const
{
    status_t result = B_OK;

    {
        status_t propResult = IsValidCountries(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidNaturalLanguages(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidPkgCategories(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidUserRatingStabilities(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }

    return result;
}


void
DumpExportReference::_SetCountries(const std::vector<DumpExportReferenceCountryRef>& value)
{
    fHasValueBitmask |= kCountriesBitmask;
    fCountries = value;
}


void
DumpExportReference::_UnsetCountries()
{
    fHasValueBitmask &= ~kCountriesBitmask;
    fCountries = std::vector<DumpExportReferenceCountryRef>();
}


bool
DumpExportReference::IsSetCountries() const
{
    return 0 != (fHasValueBitmask & kCountriesBitmask);
}


status_t
DumpExportReference::IsValidCountries() const
{
    return IsValidCountries(NULL);
}


status_t
DumpExportReference::IsValidCountries(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


void
DumpExportReference::_AddToCountries(const DumpExportReferenceCountryRef& value)
{
    if (!value.IsSet()) {
        debugger("attempt to inset an unset object into an array field [fCountries] of [DumpExportReference]");
        return;
    }
    fHasValueBitmask |= kCountriesBitmask;
    fCountries.push_back(value);
}


const std::vector<DumpExportReferenceCountryRef>
DumpExportReference::Countries() const
{
    return fCountries;
}


int32
DumpExportReference::CountCountries() const
{
    return fCountries.size();
}


const DumpExportReferenceCountryRef&
DumpExportReference::CountriesItemAt(int32 index) const
{
    return fCountries[index];
}


void
DumpExportReference::_SetNaturalLanguages(const std::vector<DumpExportReferenceNaturalLanguageRef>& value)
{
    fHasValueBitmask |= kNaturalLanguagesBitmask;
    fNaturalLanguages = value;
}


void
DumpExportReference::_UnsetNaturalLanguages()
{
    fHasValueBitmask &= ~kNaturalLanguagesBitmask;
    fNaturalLanguages = std::vector<DumpExportReferenceNaturalLanguageRef>();
}


bool
DumpExportReference::IsSetNaturalLanguages() const
{
    return 0 != (fHasValueBitmask & kNaturalLanguagesBitmask);
}


status_t
DumpExportReference::IsValidNaturalLanguages() const
{
    return IsValidNaturalLanguages(NULL);
}


status_t
DumpExportReference::IsValidNaturalLanguages(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


void
DumpExportReference::_AddToNaturalLanguages(const DumpExportReferenceNaturalLanguageRef& value)
{
    if (!value.IsSet()) {
        debugger("attempt to inset an unset object into an array field [fNaturalLanguages] of [DumpExportReference]");
        return;
    }
    fHasValueBitmask |= kNaturalLanguagesBitmask;
    fNaturalLanguages.push_back(value);
}


const std::vector<DumpExportReferenceNaturalLanguageRef>
DumpExportReference::NaturalLanguages() const
{
    return fNaturalLanguages;
}


int32
DumpExportReference::CountNaturalLanguages() const
{
    return fNaturalLanguages.size();
}


const DumpExportReferenceNaturalLanguageRef&
DumpExportReference::NaturalLanguagesItemAt(int32 index) const
{
    return fNaturalLanguages[index];
}


void
DumpExportReference::_SetPkgCategories(const std::vector<DumpExportReferencePkgCategoryRef>& value)
{
    fHasValueBitmask |= kPkgCategoriesBitmask;
    fPkgCategories = value;
}


void
DumpExportReference::_UnsetPkgCategories()
{
    fHasValueBitmask &= ~kPkgCategoriesBitmask;
    fPkgCategories = std::vector<DumpExportReferencePkgCategoryRef>();
}


bool
DumpExportReference::IsSetPkgCategories() const
{
    return 0 != (fHasValueBitmask & kPkgCategoriesBitmask);
}


status_t
DumpExportReference::IsValidPkgCategories() const
{
    return IsValidPkgCategories(NULL);
}


status_t
DumpExportReference::IsValidPkgCategories(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


void
DumpExportReference::_AddToPkgCategories(const DumpExportReferencePkgCategoryRef& value)
{
    if (!value.IsSet()) {
        debugger("attempt to inset an unset object into an array field [fPkgCategories] of [DumpExportReference]");
        return;
    }
    fHasValueBitmask |= kPkgCategoriesBitmask;
    fPkgCategories.push_back(value);
}


const std::vector<DumpExportReferencePkgCategoryRef>
DumpExportReference::PkgCategories() const
{
    return fPkgCategories;
}


int32
DumpExportReference::CountPkgCategories() const
{
    return fPkgCategories.size();
}


const DumpExportReferencePkgCategoryRef&
DumpExportReference::PkgCategoriesItemAt(int32 index) const
{
    return fPkgCategories[index];
}


void
DumpExportReference::_SetUserRatingStabilities(const std::vector<DumpExportReferenceUserRatingStabilityRef>& value)
{
    fHasValueBitmask |= kUserRatingStabilitiesBitmask;
    fUserRatingStabilities = value;
}


void
DumpExportReference::_UnsetUserRatingStabilities()
{
    fHasValueBitmask &= ~kUserRatingStabilitiesBitmask;
    fUserRatingStabilities = std::vector<DumpExportReferenceUserRatingStabilityRef>();
}


bool
DumpExportReference::IsSetUserRatingStabilities() const
{
    return 0 != (fHasValueBitmask & kUserRatingStabilitiesBitmask);
}


status_t
DumpExportReference::IsValidUserRatingStabilities() const
{
    return IsValidUserRatingStabilities(NULL);
}


status_t
DumpExportReference::IsValidUserRatingStabilities(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


void
DumpExportReference::_AddToUserRatingStabilities(const DumpExportReferenceUserRatingStabilityRef& value)
{
    if (!value.IsSet()) {
        debugger("attempt to inset an unset object into an array field [fUserRatingStabilities] of [DumpExportReference]");
        return;
    }
    fHasValueBitmask |= kUserRatingStabilitiesBitmask;
    fUserRatingStabilities.push_back(value);
}


const std::vector<DumpExportReferenceUserRatingStabilityRef>
DumpExportReference::UserRatingStabilities() const
{
    return fUserRatingStabilities;
}


int32
DumpExportReference::CountUserRatingStabilities() const
{
    return fUserRatingStabilities.size();
}


const DumpExportReferenceUserRatingStabilityRef&
DumpExportReference::UserRatingStabilitiesItemAt(int32 index) const
{
    return fUserRatingStabilities[index];
}



status_t
DumpExportReference::Archive(BMessage* into, bool deep) const
{
    BString arrayItemKey;
    status_t result = B_OK;

    if (deep && result == B_OK && 0 != (fHasValueBitmask & kCountriesBitmask)) {
        for (int32 i = CountCountries() - 1; result == B_OK && i >= 0; i--) {
            arrayItemKey.SetToFormat("%s_%" B_PRId32, "Countries", i);
            BMessage arrayItemMessage;
            result = CountriesItemAt(i)->Archive(&arrayItemMessage, deep);
            if (result == B_OK)
                result = into->AddMessage(arrayItemKey, &arrayItemMessage);
        }
        if (result == B_OK)
            result = into->AddBool("Countries_isSet", true);
    }

    if (deep && result == B_OK && 0 != (fHasValueBitmask & kNaturalLanguagesBitmask)) {
        for (int32 i = CountNaturalLanguages() - 1; result == B_OK && i >= 0; i--) {
            arrayItemKey.SetToFormat("%s_%" B_PRId32, "NaturalLanguages", i);
            BMessage arrayItemMessage;
            result = NaturalLanguagesItemAt(i)->Archive(&arrayItemMessage, deep);
            if (result == B_OK)
                result = into->AddMessage(arrayItemKey, &arrayItemMessage);
        }
        if (result == B_OK)
            result = into->AddBool("NaturalLanguages_isSet", true);
    }

    if (deep && result == B_OK && 0 != (fHasValueBitmask & kPkgCategoriesBitmask)) {
        for (int32 i = CountPkgCategories() - 1; result == B_OK && i >= 0; i--) {
            arrayItemKey.SetToFormat("%s_%" B_PRId32, "PkgCategories", i);
            BMessage arrayItemMessage;
            result = PkgCategoriesItemAt(i)->Archive(&arrayItemMessage, deep);
            if (result == B_OK)
                result = into->AddMessage(arrayItemKey, &arrayItemMessage);
        }
        if (result == B_OK)
            result = into->AddBool("PkgCategories_isSet", true);
    }

    if (deep && result == B_OK && 0 != (fHasValueBitmask & kUserRatingStabilitiesBitmask)) {
        for (int32 i = CountUserRatingStabilities() - 1; result == B_OK && i >= 0; i--) {
            arrayItemKey.SetToFormat("%s_%" B_PRId32, "UserRatingStabilities", i);
            BMessage arrayItemMessage;
            result = UserRatingStabilitiesItemAt(i)->Archive(&arrayItemMessage, deep);
            if (result == B_OK)
                result = into->AddMessage(arrayItemKey, &arrayItemMessage);
        }
        if (result == B_OK)
            result = into->AddBool("UserRatingStabilities_isSet", true);
    }

    return result;
}


DumpExportReferenceBuilder::DumpExportReferenceBuilder()
    :
    fHasValueBitmask(0),
    fSourceRef(),
    fCountries(std::vector<DumpExportReferenceCountryRef>()),
    fNaturalLanguages(std::vector<DumpExportReferenceNaturalLanguageRef>()),
    fPkgCategories(std::vector<DumpExportReferencePkgCategoryRef>()),
    fUserRatingStabilities(std::vector<DumpExportReferenceUserRatingStabilityRef>())
{
}


DumpExportReferenceBuilder::DumpExportReferenceBuilder(const DumpExportReferenceRef& source)
    :
    fHasValueBitmask(0),
    fSourceRef(source),
    fCountries(std::vector<DumpExportReferenceCountryRef>()),
    fNaturalLanguages(std::vector<DumpExportReferenceNaturalLanguageRef>()),
    fPkgCategories(std::vector<DumpExportReferencePkgCategoryRef>()),
    fUserRatingStabilities(std::vector<DumpExportReferenceUserRatingStabilityRef>())
{
}


DumpExportReferenceBuilder::~DumpExportReferenceBuilder()
{
}


void
DumpExportReferenceBuilder::_InitFromSource()
{
    if (fSourceRef.IsSet()) {
        _Init(fSourceRef.Get());
        fSourceRef.Unset();
    }
}


void
DumpExportReferenceBuilder::_Init(const DumpExportReference* source)
{
    if (source->IsSetCountries()) {
        fHasValueBitmask |= DumpExportReference::kCountriesBitmask;
        fCountries = source->Countries();
    }
    if (source->IsSetNaturalLanguages()) {
        fHasValueBitmask |= DumpExportReference::kNaturalLanguagesBitmask;
        fNaturalLanguages = source->NaturalLanguages();
    }
    if (source->IsSetPkgCategories()) {
        fHasValueBitmask |= DumpExportReference::kPkgCategoriesBitmask;
        fPkgCategories = source->PkgCategories();
    }
    if (source->IsSetUserRatingStabilities()) {
        fHasValueBitmask |= DumpExportReference::kUserRatingStabilitiesBitmask;
        fUserRatingStabilities = source->UserRatingStabilities();
    }

}


DumpExportReferenceBuilder&
DumpExportReferenceBuilder::AddToCountries(DumpExportReferenceCountryRef value)
{
    if (!value.IsSet()) {
        debugger("value for [Countries] in class [DumpExportReferenceBuilder}}] is unset");
    } else {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReference::kCountriesBitmask;
        fCountries.push_back(value);
    }

    return *this;
}


DumpExportReferenceBuilder&
DumpExportReferenceBuilder::WithCountries(std::vector<DumpExportReferenceCountryRef> value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetCountries() || fSourceRef->Countries() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReference::kCountriesBitmask;
        fCountries = value;
    }
    return *this;
}


DumpExportReferenceBuilder&
DumpExportReferenceBuilder::WithoutCountries()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetCountries()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportReference::kCountriesBitmask;
        fCountries = std::vector<DumpExportReferenceCountryRef>();
    }
    return *this;
}
DumpExportReferenceBuilder&
DumpExportReferenceBuilder::AddToNaturalLanguages(DumpExportReferenceNaturalLanguageRef value)
{
    if (!value.IsSet()) {
        debugger("value for [NaturalLanguages] in class [DumpExportReferenceBuilder}}] is unset");
    } else {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReference::kNaturalLanguagesBitmask;
        fNaturalLanguages.push_back(value);
    }

    return *this;
}


DumpExportReferenceBuilder&
DumpExportReferenceBuilder::WithNaturalLanguages(std::vector<DumpExportReferenceNaturalLanguageRef> value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetNaturalLanguages() || fSourceRef->NaturalLanguages() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReference::kNaturalLanguagesBitmask;
        fNaturalLanguages = value;
    }
    return *this;
}


DumpExportReferenceBuilder&
DumpExportReferenceBuilder::WithoutNaturalLanguages()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetNaturalLanguages()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportReference::kNaturalLanguagesBitmask;
        fNaturalLanguages = std::vector<DumpExportReferenceNaturalLanguageRef>();
    }
    return *this;
}
DumpExportReferenceBuilder&
DumpExportReferenceBuilder::AddToPkgCategories(DumpExportReferencePkgCategoryRef value)
{
    if (!value.IsSet()) {
        debugger("value for [PkgCategories] in class [DumpExportReferenceBuilder}}] is unset");
    } else {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReference::kPkgCategoriesBitmask;
        fPkgCategories.push_back(value);
    }

    return *this;
}


DumpExportReferenceBuilder&
DumpExportReferenceBuilder::WithPkgCategories(std::vector<DumpExportReferencePkgCategoryRef> value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetPkgCategories() || fSourceRef->PkgCategories() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReference::kPkgCategoriesBitmask;
        fPkgCategories = value;
    }
    return *this;
}


DumpExportReferenceBuilder&
DumpExportReferenceBuilder::WithoutPkgCategories()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetPkgCategories()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportReference::kPkgCategoriesBitmask;
        fPkgCategories = std::vector<DumpExportReferencePkgCategoryRef>();
    }
    return *this;
}
DumpExportReferenceBuilder&
DumpExportReferenceBuilder::AddToUserRatingStabilities(DumpExportReferenceUserRatingStabilityRef value)
{
    if (!value.IsSet()) {
        debugger("value for [UserRatingStabilities] in class [DumpExportReferenceBuilder}}] is unset");
    } else {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReference::kUserRatingStabilitiesBitmask;
        fUserRatingStabilities.push_back(value);
    }

    return *this;
}


DumpExportReferenceBuilder&
DumpExportReferenceBuilder::WithUserRatingStabilities(std::vector<DumpExportReferenceUserRatingStabilityRef> value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetUserRatingStabilities() || fSourceRef->UserRatingStabilities() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportReference::kUserRatingStabilitiesBitmask;
        fUserRatingStabilities = value;
    }
    return *this;
}


DumpExportReferenceBuilder&
DumpExportReferenceBuilder::WithoutUserRatingStabilities()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetUserRatingStabilities()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportReference::kUserRatingStabilitiesBitmask;
        fUserRatingStabilities = std::vector<DumpExportReferenceUserRatingStabilityRef>();
    }
    return *this;
}


DumpExportReferenceRef
DumpExportReferenceBuilder::BuildRef()
{
    if (fSourceRef.IsSet())
        return fSourceRef;

    DumpExportReference* result = new DumpExportReference();

    if (0 != (fHasValueBitmask & DumpExportReference::kCountriesBitmask))
        result->_SetCountries(fCountries);
    if (0 != (fHasValueBitmask & DumpExportReference::kNaturalLanguagesBitmask))
        result->_SetNaturalLanguages(fNaturalLanguages);
    if (0 != (fHasValueBitmask & DumpExportReference::kPkgCategoriesBitmask))
        result->_SetPkgCategories(fPkgCategories);
    if (0 != (fHasValueBitmask & DumpExportReference::kUserRatingStabilitiesBitmask))
        result->_SetUserRatingStabilities(fUserRatingStabilities);

    return DumpExportReferenceRef(result, true);
}


/*! Sets the builder as if it had no values set. Even if it was initialized
    with an existing object, it will be reset with no values.
*/
DumpExportReferenceBuilder&
DumpExportReferenceBuilder::Clear()
{
    fHasValueBitmask = 0;
    fSourceRef.Unset();
    return *this;
}