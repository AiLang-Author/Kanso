/*
 * Generated Model Object for DumpExportRepositoryModel.cpp
 */

#include "DumpExportRepositoryModel.h"

#include <Catalog.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "DumpExportRepositorySourceMirror"


/*static*/ const uint16 DumpExportRepositorySourceMirror::kBaseUrlBitmask = (1 << 0);
/*static*/ const uint16 DumpExportRepositorySourceMirror::kCountryCodeBitmask = (1 << 1);
/*static*/ const uint16 DumpExportRepositorySourceMirror::kDescriptionBitmask = (1 << 2);
/*static*/ const uint16 DumpExportRepositorySourceMirror::kIsPrimaryBitmask = (1 << 3);


/*static*/ const char* DumpExportRepositorySourceMirror::kBaseUrlPropertyName = "BaseUrl";
/*static*/ const char* DumpExportRepositorySourceMirror::kCountryCodePropertyName = "CountryCode";
/*static*/ const char* DumpExportRepositorySourceMirror::kDescriptionPropertyName = "Description";
/*static*/ const char* DumpExportRepositorySourceMirror::kIsPrimaryPropertyName = "IsPrimary";


DumpExportRepositorySourceMirror::DumpExportRepositorySourceMirror()
    :
    fHasValueBitmask(0),
    fBaseUrl(""),
    fCountryCode(""),
    fDescription(""),
    fIsPrimary(false)
{
}


DumpExportRepositorySourceMirror::DumpExportRepositorySourceMirror(const BMessage* from)
    :
    fHasValueBitmask(0)
{

    if (from->FindString("BaseUrl", &fBaseUrl) == B_OK)
        fHasValueBitmask |= kBaseUrlBitmask;
    if (from->FindString("CountryCode", &fCountryCode) == B_OK)
        fHasValueBitmask |= kCountryCodeBitmask;
    if (from->FindString("Description", &fDescription) == B_OK)
        fHasValueBitmask |= kDescriptionBitmask;
    if (from->FindBool("IsPrimary", &fIsPrimary) == B_OK)
         fHasValueBitmask |= kIsPrimaryBitmask;

}


DumpExportRepositorySourceMirror::~DumpExportRepositorySourceMirror()
{
}


bool
DumpExportRepositorySourceMirror::operator==(const DumpExportRepositorySourceMirror& other) const
{
    if (fHasValueBitmask != other.fHasValueBitmask)
        return false;
    if (0 != (fHasValueBitmask & kIsPrimaryBitmask) && fIsPrimary != other.fIsPrimary)
        return false;
    if (0 != (fHasValueBitmask & kBaseUrlBitmask) && fBaseUrl != other.fBaseUrl)
        return false;
    if (0 != (fHasValueBitmask & kCountryCodeBitmask) && fCountryCode != other.fCountryCode)
        return false;
    if (0 != (fHasValueBitmask & kDescriptionBitmask) && fDescription != other.fDescription)
        return false;

    return true;
}


bool
DumpExportRepositorySourceMirror::operator!=(const DumpExportRepositorySourceMirror& other) const
{
	return !(*this == other);
}


status_t
DumpExportRepositorySourceMirror::IsValid() const
{
    return IsValid(NULL);
}


status_t
DumpExportRepositorySourceMirror::IsValid(ValidationFailures* failures) const
{
    status_t result = B_OK;

    {
        status_t propResult = IsValidBaseUrl(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidCountryCode(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidDescription(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidIsPrimary(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }

    return result;
}


void
DumpExportRepositorySourceMirror::_SetBaseUrl(const BString& value)
{
    fHasValueBitmask |= kBaseUrlBitmask;
    fBaseUrl = value;
}


void
DumpExportRepositorySourceMirror::_UnsetBaseUrl()
{
    fHasValueBitmask &= ~kBaseUrlBitmask;
    fBaseUrl = "";
}


bool
DumpExportRepositorySourceMirror::IsSetBaseUrl() const
{
    return 0 != (fHasValueBitmask & kBaseUrlBitmask);
}


status_t
DumpExportRepositorySourceMirror::IsValidBaseUrl() const
{
    return IsValidBaseUrl(NULL);
}


status_t
DumpExportRepositorySourceMirror::IsValidBaseUrl(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportRepositorySourceMirror::BaseUrl() const
{
    return fBaseUrl;
}


void
DumpExportRepositorySourceMirror::_SetCountryCode(const BString& value)
{
    fHasValueBitmask |= kCountryCodeBitmask;
    fCountryCode = value;
}


void
DumpExportRepositorySourceMirror::_UnsetCountryCode()
{
    fHasValueBitmask &= ~kCountryCodeBitmask;
    fCountryCode = "";
}


bool
DumpExportRepositorySourceMirror::IsSetCountryCode() const
{
    return 0 != (fHasValueBitmask & kCountryCodeBitmask);
}


status_t
DumpExportRepositorySourceMirror::IsValidCountryCode() const
{
    return IsValidCountryCode(NULL);
}


status_t
DumpExportRepositorySourceMirror::IsValidCountryCode(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportRepositorySourceMirror::CountryCode() const
{
    return fCountryCode;
}


void
DumpExportRepositorySourceMirror::_SetDescription(const BString& value)
{
    fHasValueBitmask |= kDescriptionBitmask;
    fDescription = value;
}


void
DumpExportRepositorySourceMirror::_UnsetDescription()
{
    fHasValueBitmask &= ~kDescriptionBitmask;
    fDescription = "";
}


bool
DumpExportRepositorySourceMirror::IsSetDescription() const
{
    return 0 != (fHasValueBitmask & kDescriptionBitmask);
}


status_t
DumpExportRepositorySourceMirror::IsValidDescription() const
{
    return IsValidDescription(NULL);
}


status_t
DumpExportRepositorySourceMirror::IsValidDescription(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportRepositorySourceMirror::Description() const
{
    return fDescription;
}


void
DumpExportRepositorySourceMirror::_SetIsPrimary(bool value)
{
    fHasValueBitmask |= kIsPrimaryBitmask;
    fIsPrimary = value;
}


void
DumpExportRepositorySourceMirror::_UnsetIsPrimary()
{
    fHasValueBitmask &= ~kIsPrimaryBitmask;
    fIsPrimary = false;
}


bool
DumpExportRepositorySourceMirror::IsSetIsPrimary() const
{
    return 0 != (fHasValueBitmask & kIsPrimaryBitmask);
}


status_t
DumpExportRepositorySourceMirror::IsValidIsPrimary() const
{
    return IsValidIsPrimary(NULL);
}


status_t
DumpExportRepositorySourceMirror::IsValidIsPrimary(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


bool
DumpExportRepositorySourceMirror::IsPrimary() const
{
    return fIsPrimary;
}



status_t
DumpExportRepositorySourceMirror::Archive(BMessage* into, bool deep) const
{

    status_t result = B_OK;

    if (result == B_OK && 0 != (fHasValueBitmask & kBaseUrlBitmask))
        result = into->AddString("BaseUrl", fBaseUrl);

    if (result == B_OK && 0 != (fHasValueBitmask & kCountryCodeBitmask))
        result = into->AddString("CountryCode", fCountryCode);

    if (result == B_OK && 0 != (fHasValueBitmask & kDescriptionBitmask))
        result = into->AddString("Description", fDescription);

    if (result == B_OK && 0 != (fHasValueBitmask & kIsPrimaryBitmask))
        result = into->AddBool("IsPrimary", fIsPrimary);

    return result;
}


DumpExportRepositorySourceMirrorBuilder::DumpExportRepositorySourceMirrorBuilder()
    :
    fHasValueBitmask(0),
    fSourceRef(),
    fBaseUrl(""),
    fCountryCode(""),
    fDescription(""),
    fIsPrimary(false)
{
}


DumpExportRepositorySourceMirrorBuilder::DumpExportRepositorySourceMirrorBuilder(const DumpExportRepositorySourceMirrorRef& source)
    :
    fHasValueBitmask(0),
    fSourceRef(source),
    fBaseUrl(""),
    fCountryCode(""),
    fDescription(""),
    fIsPrimary(false)
{
}


DumpExportRepositorySourceMirrorBuilder::~DumpExportRepositorySourceMirrorBuilder()
{
}


void
DumpExportRepositorySourceMirrorBuilder::_InitFromSource()
{
    if (fSourceRef.IsSet()) {
        _Init(fSourceRef.Get());
        fSourceRef.Unset();
    }
}


void
DumpExportRepositorySourceMirrorBuilder::_Init(const DumpExportRepositorySourceMirror* source)
{
    if (source->IsSetBaseUrl()) {
        fHasValueBitmask |= DumpExportRepositorySourceMirror::kBaseUrlBitmask;
        fBaseUrl = source->BaseUrl();
    }
    if (source->IsSetCountryCode()) {
        fHasValueBitmask |= DumpExportRepositorySourceMirror::kCountryCodeBitmask;
        fCountryCode = source->CountryCode();
    }
    if (source->IsSetDescription()) {
        fHasValueBitmask |= DumpExportRepositorySourceMirror::kDescriptionBitmask;
        fDescription = source->Description();
    }
    if (source->IsSetIsPrimary()) {
        fHasValueBitmask |= DumpExportRepositorySourceMirror::kIsPrimaryBitmask;
        fIsPrimary = source->IsPrimary();
    }

}




DumpExportRepositorySourceMirrorBuilder&
DumpExportRepositorySourceMirrorBuilder::WithBaseUrl(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetBaseUrl() || fSourceRef->BaseUrl() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportRepositorySourceMirror::kBaseUrlBitmask;
        fBaseUrl = value;
    }
    return *this;
}


DumpExportRepositorySourceMirrorBuilder&
DumpExportRepositorySourceMirrorBuilder::WithoutBaseUrl()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetBaseUrl()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportRepositorySourceMirror::kBaseUrlBitmask;
        fBaseUrl = "";
    }
    return *this;
}


DumpExportRepositorySourceMirrorBuilder&
DumpExportRepositorySourceMirrorBuilder::WithCountryCode(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetCountryCode() || fSourceRef->CountryCode() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportRepositorySourceMirror::kCountryCodeBitmask;
        fCountryCode = value;
    }
    return *this;
}


DumpExportRepositorySourceMirrorBuilder&
DumpExportRepositorySourceMirrorBuilder::WithoutCountryCode()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetCountryCode()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportRepositorySourceMirror::kCountryCodeBitmask;
        fCountryCode = "";
    }
    return *this;
}


DumpExportRepositorySourceMirrorBuilder&
DumpExportRepositorySourceMirrorBuilder::WithDescription(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetDescription() || fSourceRef->Description() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportRepositorySourceMirror::kDescriptionBitmask;
        fDescription = value;
    }
    return *this;
}


DumpExportRepositorySourceMirrorBuilder&
DumpExportRepositorySourceMirrorBuilder::WithoutDescription()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetDescription()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportRepositorySourceMirror::kDescriptionBitmask;
        fDescription = "";
    }
    return *this;
}


DumpExportRepositorySourceMirrorBuilder&
DumpExportRepositorySourceMirrorBuilder::WithIsPrimary(bool value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetIsPrimary() || fSourceRef->IsPrimary() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportRepositorySourceMirror::kIsPrimaryBitmask;
        fIsPrimary = value;
    }
    return *this;
}


DumpExportRepositorySourceMirrorBuilder&
DumpExportRepositorySourceMirrorBuilder::WithoutIsPrimary()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetIsPrimary()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportRepositorySourceMirror::kIsPrimaryBitmask;
        fIsPrimary = false;
    }
    return *this;
}


DumpExportRepositorySourceMirrorRef
DumpExportRepositorySourceMirrorBuilder::BuildRef()
{
    if (fSourceRef.IsSet())
        return fSourceRef;

    DumpExportRepositorySourceMirror* result = new DumpExportRepositorySourceMirror();

    if (0 != (fHasValueBitmask & DumpExportRepositorySourceMirror::kBaseUrlBitmask))
        result->_SetBaseUrl(fBaseUrl);
    if (0 != (fHasValueBitmask & DumpExportRepositorySourceMirror::kCountryCodeBitmask))
        result->_SetCountryCode(fCountryCode);
    if (0 != (fHasValueBitmask & DumpExportRepositorySourceMirror::kDescriptionBitmask))
        result->_SetDescription(fDescription);
    if (0 != (fHasValueBitmask & DumpExportRepositorySourceMirror::kIsPrimaryBitmask))
        result->_SetIsPrimary(fIsPrimary);

    return DumpExportRepositorySourceMirrorRef(result, true);
}


/*! Sets the builder as if it had no values set. Even if it was initialized
    with an existing object, it will be reset with no values.
*/
DumpExportRepositorySourceMirrorBuilder&
DumpExportRepositorySourceMirrorBuilder::Clear()
{
    fHasValueBitmask = 0;
    fSourceRef.Unset();
    return *this;
}

#include <Catalog.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "DumpExportRepositorySource"


/*static*/ const uint16 DumpExportRepositorySource::kArchitectureCodeBitmask = (1 << 0);
/*static*/ const uint16 DumpExportRepositorySource::kCodeBitmask = (1 << 1);
/*static*/ const uint16 DumpExportRepositorySource::kExtraIdentifiersBitmask = (1 << 2);
/*static*/ const uint16 DumpExportRepositorySource::kIdentifierBitmask = (1 << 3);
/*static*/ const uint16 DumpExportRepositorySource::kRepoInfoUrlBitmask = (1 << 4);
/*static*/ const uint16 DumpExportRepositorySource::kRepositorySourceMirrorsBitmask = (1 << 5);


/*static*/ const char* DumpExportRepositorySource::kArchitectureCodePropertyName = "ArchitectureCode";
/*static*/ const char* DumpExportRepositorySource::kCodePropertyName = "Code";
/*static*/ const char* DumpExportRepositorySource::kExtraIdentifiersPropertyName = "ExtraIdentifiers";
/*static*/ const char* DumpExportRepositorySource::kIdentifierPropertyName = "Identifier";
/*static*/ const char* DumpExportRepositorySource::kRepoInfoUrlPropertyName = "RepoInfoUrl";
/*static*/ const char* DumpExportRepositorySource::kRepositorySourceMirrorsPropertyName = "RepositorySourceMirrors";


DumpExportRepositorySource::DumpExportRepositorySource()
    :
    fHasValueBitmask(0),
    fArchitectureCode(""),
    fCode(""),
    fExtraIdentifiers(std::vector<BString>()),
    fIdentifier(""),
    fRepoInfoUrl(""),
    fRepositorySourceMirrors(std::vector<DumpExportRepositorySourceMirrorRef>())
{
}


DumpExportRepositorySource::DumpExportRepositorySource(const BMessage* from)
    :
    fHasValueBitmask(0)
{
    bool arrayIsSet;
    BString arrayItemKey;

    if (from->FindString("ArchitectureCode", &fArchitectureCode) == B_OK)
        fHasValueBitmask |= kArchitectureCodeBitmask;
    if (from->FindString("Code", &fCode) == B_OK)
        fHasValueBitmask |= kCodeBitmask;
    if (from->FindBool("ExtraIdentifiers_isSet", &arrayIsSet) == B_OK && arrayIsSet) {
        status_t arrayItemFindResult = B_OK;

        for (int32 i = 0; arrayItemFindResult == B_OK; i++) {
            arrayItemKey.SetToFormat("ExtraIdentifiers_%" B_PRId32, i);
            BString arrayItemString;
            arrayItemFindResult = from->FindString(arrayItemKey, &arrayItemString);
            if (arrayItemFindResult == B_OK)
                fExtraIdentifiers.push_back(arrayItemString);
        }
    }
    if (from->FindString("Identifier", &fIdentifier) == B_OK)
        fHasValueBitmask |= kIdentifierBitmask;
    if (from->FindString("RepoInfoUrl", &fRepoInfoUrl) == B_OK)
        fHasValueBitmask |= kRepoInfoUrlBitmask;
    if (from->FindBool("RepositorySourceMirrors_isSet", &arrayIsSet) == B_OK && arrayIsSet) {
        status_t arrayItemFindResult = B_OK;

        for (int32 i = 0; arrayItemFindResult == B_OK; i++) {
            arrayItemKey.SetToFormat("RepositorySourceMirrors_%" B_PRId32, i);
            BMessage arrayItemMessage;
            arrayItemFindResult = from->FindMessage(arrayItemKey, &arrayItemMessage);
            if (arrayItemFindResult == B_OK) {
                DumpExportRepositorySourceMirror* arrayItemObject = new DumpExportRepositorySourceMirror(&arrayItemMessage);
                fRepositorySourceMirrors.push_back(DumpExportRepositorySourceMirrorRef(arrayItemObject, true));
            }
        }
    }

}


DumpExportRepositorySource::~DumpExportRepositorySource()
{
}


bool
DumpExportRepositorySource::operator==(const DumpExportRepositorySource& other) const
{
    if (fHasValueBitmask != other.fHasValueBitmask)
        return false;
    if (0 != (fHasValueBitmask & kArchitectureCodeBitmask) && fArchitectureCode != other.fArchitectureCode)
        return false;
    if (0 != (fHasValueBitmask & kCodeBitmask) && fCode != other.fCode)
        return false;
    if (0 != (fHasValueBitmask & kIdentifierBitmask) && fIdentifier != other.fIdentifier)
        return false;
    if (0 != (fHasValueBitmask & kRepoInfoUrlBitmask) && fRepoInfoUrl != other.fRepoInfoUrl)
        return false;
    if (0 != (fHasValueBitmask & kExtraIdentifiersBitmask)) {
        if (fExtraIdentifiers.size() != other.fExtraIdentifiers.size())
            return false;
        for (int32 i = fExtraIdentifiers.size() - 1; i >= 0; i--) {
            if (fExtraIdentifiers[i] != other.fExtraIdentifiers[i])
                return false;

        }
    }
    if (0 != (fHasValueBitmask & kRepositorySourceMirrorsBitmask)) {
        if (fRepositorySourceMirrors.size() != other.fRepositorySourceMirrors.size())
            return false;
        for (int32 i = fRepositorySourceMirrors.size() - 1; i >= 0; i--) {
            if (*(fRepositorySourceMirrors[i].Get()) != *(other.fRepositorySourceMirrors[i].Get()))
                return false;

        }
    }

    return true;
}


bool
DumpExportRepositorySource::operator!=(const DumpExportRepositorySource& other) const
{
	return !(*this == other);
}


status_t
DumpExportRepositorySource::IsValid() const
{
    return IsValid(NULL);
}


status_t
DumpExportRepositorySource::IsValid(ValidationFailures* failures) const
{
    status_t result = B_OK;

    {
        status_t propResult = IsValidArchitectureCode(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidCode(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidExtraIdentifiers(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidIdentifier(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidRepoInfoUrl(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidRepositorySourceMirrors(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }

    return result;
}


void
DumpExportRepositorySource::_SetArchitectureCode(const BString& value)
{
    fHasValueBitmask |= kArchitectureCodeBitmask;
    fArchitectureCode = value;
}


void
DumpExportRepositorySource::_UnsetArchitectureCode()
{
    fHasValueBitmask &= ~kArchitectureCodeBitmask;
    fArchitectureCode = "";
}


bool
DumpExportRepositorySource::IsSetArchitectureCode() const
{
    return 0 != (fHasValueBitmask & kArchitectureCodeBitmask);
}


status_t
DumpExportRepositorySource::IsValidArchitectureCode() const
{
    return IsValidArchitectureCode(NULL);
}


status_t
DumpExportRepositorySource::IsValidArchitectureCode(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportRepositorySource::ArchitectureCode() const
{
    return fArchitectureCode;
}


void
DumpExportRepositorySource::_SetCode(const BString& value)
{
    fHasValueBitmask |= kCodeBitmask;
    fCode = value;
}


void
DumpExportRepositorySource::_UnsetCode()
{
    fHasValueBitmask &= ~kCodeBitmask;
    fCode = "";
}


bool
DumpExportRepositorySource::IsSetCode() const
{
    return 0 != (fHasValueBitmask & kCodeBitmask);
}


status_t
DumpExportRepositorySource::IsValidCode() const
{
    return IsValidCode(NULL);
}


status_t
DumpExportRepositorySource::IsValidCode(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportRepositorySource::Code() const
{
    return fCode;
}


void
DumpExportRepositorySource::_SetExtraIdentifiers(const std::vector<BString>& value)
{
    fHasValueBitmask |= kExtraIdentifiersBitmask;
    fExtraIdentifiers = value;
}


void
DumpExportRepositorySource::_UnsetExtraIdentifiers()
{
    fHasValueBitmask &= ~kExtraIdentifiersBitmask;
    fExtraIdentifiers = std::vector<BString>();
}


bool
DumpExportRepositorySource::IsSetExtraIdentifiers() const
{
    return 0 != (fHasValueBitmask & kExtraIdentifiersBitmask);
}


status_t
DumpExportRepositorySource::IsValidExtraIdentifiers() const
{
    return IsValidExtraIdentifiers(NULL);
}


status_t
DumpExportRepositorySource::IsValidExtraIdentifiers(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


void
DumpExportRepositorySource::_AddToExtraIdentifiers(const BString& value)
{
    fHasValueBitmask |= kExtraIdentifiersBitmask;
    fExtraIdentifiers.push_back(value);
}


const std::vector<BString>
DumpExportRepositorySource::ExtraIdentifiers() const
{
    return fExtraIdentifiers;
}


int32
DumpExportRepositorySource::CountExtraIdentifiers() const
{
    return fExtraIdentifiers.size();
}


const BString&
DumpExportRepositorySource::ExtraIdentifiersItemAt(int32 index) const
{
    return fExtraIdentifiers[index];
}


void
DumpExportRepositorySource::_SetIdentifier(const BString& value)
{
    fHasValueBitmask |= kIdentifierBitmask;
    fIdentifier = value;
}


void
DumpExportRepositorySource::_UnsetIdentifier()
{
    fHasValueBitmask &= ~kIdentifierBitmask;
    fIdentifier = "";
}


bool
DumpExportRepositorySource::IsSetIdentifier() const
{
    return 0 != (fHasValueBitmask & kIdentifierBitmask);
}


status_t
DumpExportRepositorySource::IsValidIdentifier() const
{
    return IsValidIdentifier(NULL);
}


status_t
DumpExportRepositorySource::IsValidIdentifier(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportRepositorySource::Identifier() const
{
    return fIdentifier;
}


void
DumpExportRepositorySource::_SetRepoInfoUrl(const BString& value)
{
    fHasValueBitmask |= kRepoInfoUrlBitmask;
    fRepoInfoUrl = value;
}


void
DumpExportRepositorySource::_UnsetRepoInfoUrl()
{
    fHasValueBitmask &= ~kRepoInfoUrlBitmask;
    fRepoInfoUrl = "";
}


bool
DumpExportRepositorySource::IsSetRepoInfoUrl() const
{
    return 0 != (fHasValueBitmask & kRepoInfoUrlBitmask);
}


status_t
DumpExportRepositorySource::IsValidRepoInfoUrl() const
{
    return IsValidRepoInfoUrl(NULL);
}


status_t
DumpExportRepositorySource::IsValidRepoInfoUrl(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportRepositorySource::RepoInfoUrl() const
{
    return fRepoInfoUrl;
}


void
DumpExportRepositorySource::_SetRepositorySourceMirrors(const std::vector<DumpExportRepositorySourceMirrorRef>& value)
{
    fHasValueBitmask |= kRepositorySourceMirrorsBitmask;
    fRepositorySourceMirrors = value;
}


void
DumpExportRepositorySource::_UnsetRepositorySourceMirrors()
{
    fHasValueBitmask &= ~kRepositorySourceMirrorsBitmask;
    fRepositorySourceMirrors = std::vector<DumpExportRepositorySourceMirrorRef>();
}


bool
DumpExportRepositorySource::IsSetRepositorySourceMirrors() const
{
    return 0 != (fHasValueBitmask & kRepositorySourceMirrorsBitmask);
}


status_t
DumpExportRepositorySource::IsValidRepositorySourceMirrors() const
{
    return IsValidRepositorySourceMirrors(NULL);
}


status_t
DumpExportRepositorySource::IsValidRepositorySourceMirrors(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


void
DumpExportRepositorySource::_AddToRepositorySourceMirrors(const DumpExportRepositorySourceMirrorRef& value)
{
    if (!value.IsSet()) {
        debugger("attempt to inset an unset object into an array field [fRepositorySourceMirrors] of [DumpExportRepositorySource]");
        return;
    }
    fHasValueBitmask |= kRepositorySourceMirrorsBitmask;
    fRepositorySourceMirrors.push_back(value);
}


const std::vector<DumpExportRepositorySourceMirrorRef>
DumpExportRepositorySource::RepositorySourceMirrors() const
{
    return fRepositorySourceMirrors;
}


int32
DumpExportRepositorySource::CountRepositorySourceMirrors() const
{
    return fRepositorySourceMirrors.size();
}


const DumpExportRepositorySourceMirrorRef&
DumpExportRepositorySource::RepositorySourceMirrorsItemAt(int32 index) const
{
    return fRepositorySourceMirrors[index];
}



status_t
DumpExportRepositorySource::Archive(BMessage* into, bool deep) const
{
    BString arrayItemKey;
    status_t result = B_OK;

    if (result == B_OK && 0 != (fHasValueBitmask & kArchitectureCodeBitmask))
        result = into->AddString("ArchitectureCode", fArchitectureCode);

    if (result == B_OK && 0 != (fHasValueBitmask & kCodeBitmask))
        result = into->AddString("Code", fCode);

    if (deep && result == B_OK && 0 != (fHasValueBitmask & kExtraIdentifiersBitmask)) {
        for (int32 i = CountExtraIdentifiers() - 1; result == B_OK && i >= 0; i--) {
            arrayItemKey.SetToFormat("%s_%" B_PRId32, "ExtraIdentifiers", i);
            result = into->AddString(arrayItemKey, ExtraIdentifiersItemAt(i));
        }
        if (result == B_OK)
            result = into->AddBool("ExtraIdentifiers_isSet", true);
    }

    if (result == B_OK && 0 != (fHasValueBitmask & kIdentifierBitmask))
        result = into->AddString("Identifier", fIdentifier);

    if (result == B_OK && 0 != (fHasValueBitmask & kRepoInfoUrlBitmask))
        result = into->AddString("RepoInfoUrl", fRepoInfoUrl);

    if (deep && result == B_OK && 0 != (fHasValueBitmask & kRepositorySourceMirrorsBitmask)) {
        for (int32 i = CountRepositorySourceMirrors() - 1; result == B_OK && i >= 0; i--) {
            arrayItemKey.SetToFormat("%s_%" B_PRId32, "RepositorySourceMirrors", i);
            BMessage arrayItemMessage;
            result = RepositorySourceMirrorsItemAt(i)->Archive(&arrayItemMessage, deep);
            if (result == B_OK)
                result = into->AddMessage(arrayItemKey, &arrayItemMessage);
        }
        if (result == B_OK)
            result = into->AddBool("RepositorySourceMirrors_isSet", true);
    }

    return result;
}


DumpExportRepositorySourceBuilder::DumpExportRepositorySourceBuilder()
    :
    fHasValueBitmask(0),
    fSourceRef(),
    fArchitectureCode(""),
    fCode(""),
    fExtraIdentifiers(std::vector<BString>()),
    fIdentifier(""),
    fRepoInfoUrl(""),
    fRepositorySourceMirrors(std::vector<DumpExportRepositorySourceMirrorRef>())
{
}


DumpExportRepositorySourceBuilder::DumpExportRepositorySourceBuilder(const DumpExportRepositorySourceRef& source)
    :
    fHasValueBitmask(0),
    fSourceRef(source),
    fArchitectureCode(""),
    fCode(""),
    fExtraIdentifiers(std::vector<BString>()),
    fIdentifier(""),
    fRepoInfoUrl(""),
    fRepositorySourceMirrors(std::vector<DumpExportRepositorySourceMirrorRef>())
{
}


DumpExportRepositorySourceBuilder::~DumpExportRepositorySourceBuilder()
{
}


void
DumpExportRepositorySourceBuilder::_InitFromSource()
{
    if (fSourceRef.IsSet()) {
        _Init(fSourceRef.Get());
        fSourceRef.Unset();
    }
}


void
DumpExportRepositorySourceBuilder::_Init(const DumpExportRepositorySource* source)
{
    if (source->IsSetArchitectureCode()) {
        fHasValueBitmask |= DumpExportRepositorySource::kArchitectureCodeBitmask;
        fArchitectureCode = source->ArchitectureCode();
    }
    if (source->IsSetCode()) {
        fHasValueBitmask |= DumpExportRepositorySource::kCodeBitmask;
        fCode = source->Code();
    }
    if (source->IsSetExtraIdentifiers()) {
        fHasValueBitmask |= DumpExportRepositorySource::kExtraIdentifiersBitmask;
        fExtraIdentifiers = source->ExtraIdentifiers();
    }
    if (source->IsSetIdentifier()) {
        fHasValueBitmask |= DumpExportRepositorySource::kIdentifierBitmask;
        fIdentifier = source->Identifier();
    }
    if (source->IsSetRepoInfoUrl()) {
        fHasValueBitmask |= DumpExportRepositorySource::kRepoInfoUrlBitmask;
        fRepoInfoUrl = source->RepoInfoUrl();
    }
    if (source->IsSetRepositorySourceMirrors()) {
        fHasValueBitmask |= DumpExportRepositorySource::kRepositorySourceMirrorsBitmask;
        fRepositorySourceMirrors = source->RepositorySourceMirrors();
    }

}




DumpExportRepositorySourceBuilder&
DumpExportRepositorySourceBuilder::WithArchitectureCode(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetArchitectureCode() || fSourceRef->ArchitectureCode() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportRepositorySource::kArchitectureCodeBitmask;
        fArchitectureCode = value;
    }
    return *this;
}


DumpExportRepositorySourceBuilder&
DumpExportRepositorySourceBuilder::WithoutArchitectureCode()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetArchitectureCode()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportRepositorySource::kArchitectureCodeBitmask;
        fArchitectureCode = "";
    }
    return *this;
}


DumpExportRepositorySourceBuilder&
DumpExportRepositorySourceBuilder::WithCode(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetCode() || fSourceRef->Code() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportRepositorySource::kCodeBitmask;
        fCode = value;
    }
    return *this;
}


DumpExportRepositorySourceBuilder&
DumpExportRepositorySourceBuilder::WithoutCode()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetCode()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportRepositorySource::kCodeBitmask;
        fCode = "";
    }
    return *this;
}
DumpExportRepositorySourceBuilder&
DumpExportRepositorySourceBuilder::AddToExtraIdentifiers(BString value)
{
    _InitFromSource();
    fHasValueBitmask |= DumpExportRepositorySource::kExtraIdentifiersBitmask;
    fExtraIdentifiers.push_back(value);

    return *this;
}


DumpExportRepositorySourceBuilder&
DumpExportRepositorySourceBuilder::WithExtraIdentifiers(std::vector<BString> value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetExtraIdentifiers() || fSourceRef->ExtraIdentifiers() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportRepositorySource::kExtraIdentifiersBitmask;
        fExtraIdentifiers = value;
    }
    return *this;
}


DumpExportRepositorySourceBuilder&
DumpExportRepositorySourceBuilder::WithoutExtraIdentifiers()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetExtraIdentifiers()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportRepositorySource::kExtraIdentifiersBitmask;
        fExtraIdentifiers = std::vector<BString>();
    }
    return *this;
}


DumpExportRepositorySourceBuilder&
DumpExportRepositorySourceBuilder::WithIdentifier(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetIdentifier() || fSourceRef->Identifier() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportRepositorySource::kIdentifierBitmask;
        fIdentifier = value;
    }
    return *this;
}


DumpExportRepositorySourceBuilder&
DumpExportRepositorySourceBuilder::WithoutIdentifier()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetIdentifier()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportRepositorySource::kIdentifierBitmask;
        fIdentifier = "";
    }
    return *this;
}


DumpExportRepositorySourceBuilder&
DumpExportRepositorySourceBuilder::WithRepoInfoUrl(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetRepoInfoUrl() || fSourceRef->RepoInfoUrl() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportRepositorySource::kRepoInfoUrlBitmask;
        fRepoInfoUrl = value;
    }
    return *this;
}


DumpExportRepositorySourceBuilder&
DumpExportRepositorySourceBuilder::WithoutRepoInfoUrl()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetRepoInfoUrl()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportRepositorySource::kRepoInfoUrlBitmask;
        fRepoInfoUrl = "";
    }
    return *this;
}
DumpExportRepositorySourceBuilder&
DumpExportRepositorySourceBuilder::AddToRepositorySourceMirrors(DumpExportRepositorySourceMirrorRef value)
{
    if (!value.IsSet()) {
        debugger("value for [RepositorySourceMirrors] in class [DumpExportRepositorySourceBuilder}}] is unset");
    } else {
        _InitFromSource();
        fHasValueBitmask |= DumpExportRepositorySource::kRepositorySourceMirrorsBitmask;
        fRepositorySourceMirrors.push_back(value);
    }

    return *this;
}


DumpExportRepositorySourceBuilder&
DumpExportRepositorySourceBuilder::WithRepositorySourceMirrors(std::vector<DumpExportRepositorySourceMirrorRef> value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetRepositorySourceMirrors() || fSourceRef->RepositorySourceMirrors() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportRepositorySource::kRepositorySourceMirrorsBitmask;
        fRepositorySourceMirrors = value;
    }
    return *this;
}


DumpExportRepositorySourceBuilder&
DumpExportRepositorySourceBuilder::WithoutRepositorySourceMirrors()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetRepositorySourceMirrors()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportRepositorySource::kRepositorySourceMirrorsBitmask;
        fRepositorySourceMirrors = std::vector<DumpExportRepositorySourceMirrorRef>();
    }
    return *this;
}


DumpExportRepositorySourceRef
DumpExportRepositorySourceBuilder::BuildRef()
{
    if (fSourceRef.IsSet())
        return fSourceRef;

    DumpExportRepositorySource* result = new DumpExportRepositorySource();

    if (0 != (fHasValueBitmask & DumpExportRepositorySource::kArchitectureCodeBitmask))
        result->_SetArchitectureCode(fArchitectureCode);
    if (0 != (fHasValueBitmask & DumpExportRepositorySource::kCodeBitmask))
        result->_SetCode(fCode);
    if (0 != (fHasValueBitmask & DumpExportRepositorySource::kExtraIdentifiersBitmask))
        result->_SetExtraIdentifiers(fExtraIdentifiers);
    if (0 != (fHasValueBitmask & DumpExportRepositorySource::kIdentifierBitmask))
        result->_SetIdentifier(fIdentifier);
    if (0 != (fHasValueBitmask & DumpExportRepositorySource::kRepoInfoUrlBitmask))
        result->_SetRepoInfoUrl(fRepoInfoUrl);
    if (0 != (fHasValueBitmask & DumpExportRepositorySource::kRepositorySourceMirrorsBitmask))
        result->_SetRepositorySourceMirrors(fRepositorySourceMirrors);

    return DumpExportRepositorySourceRef(result, true);
}


/*! Sets the builder as if it had no values set. Even if it was initialized
    with an existing object, it will be reset with no values.
*/
DumpExportRepositorySourceBuilder&
DumpExportRepositorySourceBuilder::Clear()
{
    fHasValueBitmask = 0;
    fSourceRef.Unset();
    return *this;
}

#include <Catalog.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "DumpExportRepository"


/*static*/ const uint16 DumpExportRepository::kCodeBitmask = (1 << 0);
/*static*/ const uint16 DumpExportRepository::kDescriptionBitmask = (1 << 1);
/*static*/ const uint16 DumpExportRepository::kInformationUrlBitmask = (1 << 2);
/*static*/ const uint16 DumpExportRepository::kNameBitmask = (1 << 3);
/*static*/ const uint16 DumpExportRepository::kRepositorySourcesBitmask = (1 << 4);


/*static*/ const char* DumpExportRepository::kCodePropertyName = "Code";
/*static*/ const char* DumpExportRepository::kDescriptionPropertyName = "Description";
/*static*/ const char* DumpExportRepository::kInformationUrlPropertyName = "InformationUrl";
/*static*/ const char* DumpExportRepository::kNamePropertyName = "Name";
/*static*/ const char* DumpExportRepository::kRepositorySourcesPropertyName = "RepositorySources";


DumpExportRepository::DumpExportRepository()
    :
    fHasValueBitmask(0),
    fCode(""),
    fDescription(""),
    fInformationUrl(""),
    fName(""),
    fRepositorySources(std::vector<DumpExportRepositorySourceRef>())
{
}


DumpExportRepository::DumpExportRepository(const BMessage* from)
    :
    fHasValueBitmask(0)
{
    bool arrayIsSet;
    BString arrayItemKey;

    if (from->FindString("Code", &fCode) == B_OK)
        fHasValueBitmask |= kCodeBitmask;
    if (from->FindString("Description", &fDescription) == B_OK)
        fHasValueBitmask |= kDescriptionBitmask;
    if (from->FindString("InformationUrl", &fInformationUrl) == B_OK)
        fHasValueBitmask |= kInformationUrlBitmask;
    if (from->FindString("Name", &fName) == B_OK)
        fHasValueBitmask |= kNameBitmask;
    if (from->FindBool("RepositorySources_isSet", &arrayIsSet) == B_OK && arrayIsSet) {
        status_t arrayItemFindResult = B_OK;

        for (int32 i = 0; arrayItemFindResult == B_OK; i++) {
            arrayItemKey.SetToFormat("RepositorySources_%" B_PRId32, i);
            BMessage arrayItemMessage;
            arrayItemFindResult = from->FindMessage(arrayItemKey, &arrayItemMessage);
            if (arrayItemFindResult == B_OK) {
                DumpExportRepositorySource* arrayItemObject = new DumpExportRepositorySource(&arrayItemMessage);
                fRepositorySources.push_back(DumpExportRepositorySourceRef(arrayItemObject, true));
            }
        }
    }

}


DumpExportRepository::~DumpExportRepository()
{
}


bool
DumpExportRepository::operator==(const DumpExportRepository& other) const
{
    if (fHasValueBitmask != other.fHasValueBitmask)
        return false;
    if (0 != (fHasValueBitmask & kCodeBitmask) && fCode != other.fCode)
        return false;
    if (0 != (fHasValueBitmask & kDescriptionBitmask) && fDescription != other.fDescription)
        return false;
    if (0 != (fHasValueBitmask & kInformationUrlBitmask) && fInformationUrl != other.fInformationUrl)
        return false;
    if (0 != (fHasValueBitmask & kNameBitmask) && fName != other.fName)
        return false;
    if (0 != (fHasValueBitmask & kRepositorySourcesBitmask)) {
        if (fRepositorySources.size() != other.fRepositorySources.size())
            return false;
        for (int32 i = fRepositorySources.size() - 1; i >= 0; i--) {
            if (*(fRepositorySources[i].Get()) != *(other.fRepositorySources[i].Get()))
                return false;

        }
    }

    return true;
}


bool
DumpExportRepository::operator!=(const DumpExportRepository& other) const
{
	return !(*this == other);
}


status_t
DumpExportRepository::IsValid() const
{
    return IsValid(NULL);
}


status_t
DumpExportRepository::IsValid(ValidationFailures* failures) const
{
    status_t result = B_OK;

    {
        status_t propResult = IsValidCode(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidDescription(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidInformationUrl(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidName(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidRepositorySources(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }

    return result;
}


void
DumpExportRepository::_SetCode(const BString& value)
{
    fHasValueBitmask |= kCodeBitmask;
    fCode = value;
}


void
DumpExportRepository::_UnsetCode()
{
    fHasValueBitmask &= ~kCodeBitmask;
    fCode = "";
}


bool
DumpExportRepository::IsSetCode() const
{
    return 0 != (fHasValueBitmask & kCodeBitmask);
}


status_t
DumpExportRepository::IsValidCode() const
{
    return IsValidCode(NULL);
}


status_t
DumpExportRepository::IsValidCode(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportRepository::Code() const
{
    return fCode;
}


void
DumpExportRepository::_SetDescription(const BString& value)
{
    fHasValueBitmask |= kDescriptionBitmask;
    fDescription = value;
}


void
DumpExportRepository::_UnsetDescription()
{
    fHasValueBitmask &= ~kDescriptionBitmask;
    fDescription = "";
}


bool
DumpExportRepository::IsSetDescription() const
{
    return 0 != (fHasValueBitmask & kDescriptionBitmask);
}


status_t
DumpExportRepository::IsValidDescription() const
{
    return IsValidDescription(NULL);
}


status_t
DumpExportRepository::IsValidDescription(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportRepository::Description() const
{
    return fDescription;
}


void
DumpExportRepository::_SetInformationUrl(const BString& value)
{
    fHasValueBitmask |= kInformationUrlBitmask;
    fInformationUrl = value;
}


void
DumpExportRepository::_UnsetInformationUrl()
{
    fHasValueBitmask &= ~kInformationUrlBitmask;
    fInformationUrl = "";
}


bool
DumpExportRepository::IsSetInformationUrl() const
{
    return 0 != (fHasValueBitmask & kInformationUrlBitmask);
}


status_t
DumpExportRepository::IsValidInformationUrl() const
{
    return IsValidInformationUrl(NULL);
}


status_t
DumpExportRepository::IsValidInformationUrl(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportRepository::InformationUrl() const
{
    return fInformationUrl;
}


void
DumpExportRepository::_SetName(const BString& value)
{
    fHasValueBitmask |= kNameBitmask;
    fName = value;
}


void
DumpExportRepository::_UnsetName()
{
    fHasValueBitmask &= ~kNameBitmask;
    fName = "";
}


bool
DumpExportRepository::IsSetName() const
{
    return 0 != (fHasValueBitmask & kNameBitmask);
}


status_t
DumpExportRepository::IsValidName() const
{
    return IsValidName(NULL);
}


status_t
DumpExportRepository::IsValidName(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportRepository::Name() const
{
    return fName;
}


void
DumpExportRepository::_SetRepositorySources(const std::vector<DumpExportRepositorySourceRef>& value)
{
    fHasValueBitmask |= kRepositorySourcesBitmask;
    fRepositorySources = value;
}


void
DumpExportRepository::_UnsetRepositorySources()
{
    fHasValueBitmask &= ~kRepositorySourcesBitmask;
    fRepositorySources = std::vector<DumpExportRepositorySourceRef>();
}


bool
DumpExportRepository::IsSetRepositorySources() const
{
    return 0 != (fHasValueBitmask & kRepositorySourcesBitmask);
}


status_t
DumpExportRepository::IsValidRepositorySources() const
{
    return IsValidRepositorySources(NULL);
}


status_t
DumpExportRepository::IsValidRepositorySources(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


void
DumpExportRepository::_AddToRepositorySources(const DumpExportRepositorySourceRef& value)
{
    if (!value.IsSet()) {
        debugger("attempt to inset an unset object into an array field [fRepositorySources] of [DumpExportRepository]");
        return;
    }
    fHasValueBitmask |= kRepositorySourcesBitmask;
    fRepositorySources.push_back(value);
}


const std::vector<DumpExportRepositorySourceRef>
DumpExportRepository::RepositorySources() const
{
    return fRepositorySources;
}


int32
DumpExportRepository::CountRepositorySources() const
{
    return fRepositorySources.size();
}


const DumpExportRepositorySourceRef&
DumpExportRepository::RepositorySourcesItemAt(int32 index) const
{
    return fRepositorySources[index];
}



status_t
DumpExportRepository::Archive(BMessage* into, bool deep) const
{
    BString arrayItemKey;
    status_t result = B_OK;

    if (result == B_OK && 0 != (fHasValueBitmask & kCodeBitmask))
        result = into->AddString("Code", fCode);

    if (result == B_OK && 0 != (fHasValueBitmask & kDescriptionBitmask))
        result = into->AddString("Description", fDescription);

    if (result == B_OK && 0 != (fHasValueBitmask & kInformationUrlBitmask))
        result = into->AddString("InformationUrl", fInformationUrl);

    if (result == B_OK && 0 != (fHasValueBitmask & kNameBitmask))
        result = into->AddString("Name", fName);

    if (deep && result == B_OK && 0 != (fHasValueBitmask & kRepositorySourcesBitmask)) {
        for (int32 i = CountRepositorySources() - 1; result == B_OK && i >= 0; i--) {
            arrayItemKey.SetToFormat("%s_%" B_PRId32, "RepositorySources", i);
            BMessage arrayItemMessage;
            result = RepositorySourcesItemAt(i)->Archive(&arrayItemMessage, deep);
            if (result == B_OK)
                result = into->AddMessage(arrayItemKey, &arrayItemMessage);
        }
        if (result == B_OK)
            result = into->AddBool("RepositorySources_isSet", true);
    }

    return result;
}


DumpExportRepositoryBuilder::DumpExportRepositoryBuilder()
    :
    fHasValueBitmask(0),
    fSourceRef(),
    fCode(""),
    fDescription(""),
    fInformationUrl(""),
    fName(""),
    fRepositorySources(std::vector<DumpExportRepositorySourceRef>())
{
}


DumpExportRepositoryBuilder::DumpExportRepositoryBuilder(const DumpExportRepositoryRef& source)
    :
    fHasValueBitmask(0),
    fSourceRef(source),
    fCode(""),
    fDescription(""),
    fInformationUrl(""),
    fName(""),
    fRepositorySources(std::vector<DumpExportRepositorySourceRef>())
{
}


DumpExportRepositoryBuilder::~DumpExportRepositoryBuilder()
{
}


void
DumpExportRepositoryBuilder::_InitFromSource()
{
    if (fSourceRef.IsSet()) {
        _Init(fSourceRef.Get());
        fSourceRef.Unset();
    }
}


void
DumpExportRepositoryBuilder::_Init(const DumpExportRepository* source)
{
    if (source->IsSetCode()) {
        fHasValueBitmask |= DumpExportRepository::kCodeBitmask;
        fCode = source->Code();
    }
    if (source->IsSetDescription()) {
        fHasValueBitmask |= DumpExportRepository::kDescriptionBitmask;
        fDescription = source->Description();
    }
    if (source->IsSetInformationUrl()) {
        fHasValueBitmask |= DumpExportRepository::kInformationUrlBitmask;
        fInformationUrl = source->InformationUrl();
    }
    if (source->IsSetName()) {
        fHasValueBitmask |= DumpExportRepository::kNameBitmask;
        fName = source->Name();
    }
    if (source->IsSetRepositorySources()) {
        fHasValueBitmask |= DumpExportRepository::kRepositorySourcesBitmask;
        fRepositorySources = source->RepositorySources();
    }

}




DumpExportRepositoryBuilder&
DumpExportRepositoryBuilder::WithCode(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetCode() || fSourceRef->Code() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportRepository::kCodeBitmask;
        fCode = value;
    }
    return *this;
}


DumpExportRepositoryBuilder&
DumpExportRepositoryBuilder::WithoutCode()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetCode()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportRepository::kCodeBitmask;
        fCode = "";
    }
    return *this;
}


DumpExportRepositoryBuilder&
DumpExportRepositoryBuilder::WithDescription(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetDescription() || fSourceRef->Description() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportRepository::kDescriptionBitmask;
        fDescription = value;
    }
    return *this;
}


DumpExportRepositoryBuilder&
DumpExportRepositoryBuilder::WithoutDescription()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetDescription()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportRepository::kDescriptionBitmask;
        fDescription = "";
    }
    return *this;
}


DumpExportRepositoryBuilder&
DumpExportRepositoryBuilder::WithInformationUrl(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetInformationUrl() || fSourceRef->InformationUrl() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportRepository::kInformationUrlBitmask;
        fInformationUrl = value;
    }
    return *this;
}


DumpExportRepositoryBuilder&
DumpExportRepositoryBuilder::WithoutInformationUrl()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetInformationUrl()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportRepository::kInformationUrlBitmask;
        fInformationUrl = "";
    }
    return *this;
}


DumpExportRepositoryBuilder&
DumpExportRepositoryBuilder::WithName(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetName() || fSourceRef->Name() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportRepository::kNameBitmask;
        fName = value;
    }
    return *this;
}


DumpExportRepositoryBuilder&
DumpExportRepositoryBuilder::WithoutName()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetName()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportRepository::kNameBitmask;
        fName = "";
    }
    return *this;
}
DumpExportRepositoryBuilder&
DumpExportRepositoryBuilder::AddToRepositorySources(DumpExportRepositorySourceRef value)
{
    if (!value.IsSet()) {
        debugger("value for [RepositorySources] in class [DumpExportRepositoryBuilder}}] is unset");
    } else {
        _InitFromSource();
        fHasValueBitmask |= DumpExportRepository::kRepositorySourcesBitmask;
        fRepositorySources.push_back(value);
    }

    return *this;
}


DumpExportRepositoryBuilder&
DumpExportRepositoryBuilder::WithRepositorySources(std::vector<DumpExportRepositorySourceRef> value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetRepositorySources() || fSourceRef->RepositorySources() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportRepository::kRepositorySourcesBitmask;
        fRepositorySources = value;
    }
    return *this;
}


DumpExportRepositoryBuilder&
DumpExportRepositoryBuilder::WithoutRepositorySources()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetRepositorySources()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportRepository::kRepositorySourcesBitmask;
        fRepositorySources = std::vector<DumpExportRepositorySourceRef>();
    }
    return *this;
}


DumpExportRepositoryRef
DumpExportRepositoryBuilder::BuildRef()
{
    if (fSourceRef.IsSet())
        return fSourceRef;

    DumpExportRepository* result = new DumpExportRepository();

    if (0 != (fHasValueBitmask & DumpExportRepository::kCodeBitmask))
        result->_SetCode(fCode);
    if (0 != (fHasValueBitmask & DumpExportRepository::kDescriptionBitmask))
        result->_SetDescription(fDescription);
    if (0 != (fHasValueBitmask & DumpExportRepository::kInformationUrlBitmask))
        result->_SetInformationUrl(fInformationUrl);
    if (0 != (fHasValueBitmask & DumpExportRepository::kNameBitmask))
        result->_SetName(fName);
    if (0 != (fHasValueBitmask & DumpExportRepository::kRepositorySourcesBitmask))
        result->_SetRepositorySources(fRepositorySources);

    return DumpExportRepositoryRef(result, true);
}


/*! Sets the builder as if it had no values set. Even if it was initialized
    with an existing object, it will be reset with no values.
*/
DumpExportRepositoryBuilder&
DumpExportRepositoryBuilder::Clear()
{
    fHasValueBitmask = 0;
    fSourceRef.Unset();
    return *this;
}