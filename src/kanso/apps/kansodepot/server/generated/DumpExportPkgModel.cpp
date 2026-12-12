/*
 * Generated Model Object for DumpExportPkgModel.cpp
 */

#include "DumpExportPkgModel.h"

#include <Catalog.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "DumpExportPkgCategory"


/*static*/ const uint16 DumpExportPkgCategory::kCodeBitmask = (1 << 0);


/*static*/ const char* DumpExportPkgCategory::kCodePropertyName = "Code";


DumpExportPkgCategory::DumpExportPkgCategory()
    :
    fHasValueBitmask(0),
    fCode("")
{
}


DumpExportPkgCategory::DumpExportPkgCategory(const BMessage* from)
    :
    fHasValueBitmask(0)
{

    if (from->FindString("Code", &fCode) == B_OK)
        fHasValueBitmask |= kCodeBitmask;

}


DumpExportPkgCategory::~DumpExportPkgCategory()
{
}


bool
DumpExportPkgCategory::operator==(const DumpExportPkgCategory& other) const
{
    if (fHasValueBitmask != other.fHasValueBitmask)
        return false;
    if (0 != (fHasValueBitmask & kCodeBitmask) && fCode != other.fCode)
        return false;

    return true;
}


bool
DumpExportPkgCategory::operator!=(const DumpExportPkgCategory& other) const
{
	return !(*this == other);
}


status_t
DumpExportPkgCategory::IsValid() const
{
    return IsValid(NULL);
}


status_t
DumpExportPkgCategory::IsValid(ValidationFailures* failures) const
{
    status_t result = B_OK;

    {
        status_t propResult = IsValidCode(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }

    return result;
}


void
DumpExportPkgCategory::_SetCode(const BString& value)
{
    fHasValueBitmask |= kCodeBitmask;
    fCode = value;
}


void
DumpExportPkgCategory::_UnsetCode()
{
    fHasValueBitmask &= ~kCodeBitmask;
    fCode = "";
}


bool
DumpExportPkgCategory::IsSetCode() const
{
    return 0 != (fHasValueBitmask & kCodeBitmask);
}


status_t
DumpExportPkgCategory::IsValidCode() const
{
    return IsValidCode(NULL);
}


status_t
DumpExportPkgCategory::IsValidCode(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportPkgCategory::Code() const
{
    return fCode;
}



status_t
DumpExportPkgCategory::Archive(BMessage* into, bool deep) const
{

    status_t result = B_OK;

    if (result == B_OK && 0 != (fHasValueBitmask & kCodeBitmask))
        result = into->AddString("Code", fCode);

    return result;
}


DumpExportPkgCategoryBuilder::DumpExportPkgCategoryBuilder()
    :
    fHasValueBitmask(0),
    fSourceRef(),
    fCode("")
{
}


DumpExportPkgCategoryBuilder::DumpExportPkgCategoryBuilder(const DumpExportPkgCategoryRef& source)
    :
    fHasValueBitmask(0),
    fSourceRef(source),
    fCode("")
{
}


DumpExportPkgCategoryBuilder::~DumpExportPkgCategoryBuilder()
{
}


void
DumpExportPkgCategoryBuilder::_InitFromSource()
{
    if (fSourceRef.IsSet()) {
        _Init(fSourceRef.Get());
        fSourceRef.Unset();
    }
}


void
DumpExportPkgCategoryBuilder::_Init(const DumpExportPkgCategory* source)
{
    if (source->IsSetCode()) {
        fHasValueBitmask |= DumpExportPkgCategory::kCodeBitmask;
        fCode = source->Code();
    }

}




DumpExportPkgCategoryBuilder&
DumpExportPkgCategoryBuilder::WithCode(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetCode() || fSourceRef->Code() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkgCategory::kCodeBitmask;
        fCode = value;
    }
    return *this;
}


DumpExportPkgCategoryBuilder&
DumpExportPkgCategoryBuilder::WithoutCode()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetCode()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkgCategory::kCodeBitmask;
        fCode = "";
    }
    return *this;
}


DumpExportPkgCategoryRef
DumpExportPkgCategoryBuilder::BuildRef()
{
    if (fSourceRef.IsSet())
        return fSourceRef;

    DumpExportPkgCategory* result = new DumpExportPkgCategory();

    if (0 != (fHasValueBitmask & DumpExportPkgCategory::kCodeBitmask))
        result->_SetCode(fCode);

    return DumpExportPkgCategoryRef(result, true);
}


/*! Sets the builder as if it had no values set. Even if it was initialized
    with an existing object, it will be reset with no values.
*/
DumpExportPkgCategoryBuilder&
DumpExportPkgCategoryBuilder::Clear()
{
    fHasValueBitmask = 0;
    fSourceRef.Unset();
    return *this;
}

#include <Catalog.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "DumpExportPkgScreenshot"


/*static*/ const uint16 DumpExportPkgScreenshot::kCodeBitmask = (1 << 0);
/*static*/ const uint16 DumpExportPkgScreenshot::kHeightBitmask = (1 << 1);
/*static*/ const uint16 DumpExportPkgScreenshot::kLengthBitmask = (1 << 2);
/*static*/ const uint16 DumpExportPkgScreenshot::kOrderingBitmask = (1 << 3);
/*static*/ const uint16 DumpExportPkgScreenshot::kWidthBitmask = (1 << 4);


/*static*/ const char* DumpExportPkgScreenshot::kCodePropertyName = "Code";
/*static*/ const char* DumpExportPkgScreenshot::kHeightPropertyName = "Height";
/*static*/ const char* DumpExportPkgScreenshot::kLengthPropertyName = "Length";
/*static*/ const char* DumpExportPkgScreenshot::kOrderingPropertyName = "Ordering";
/*static*/ const char* DumpExportPkgScreenshot::kWidthPropertyName = "Width";


DumpExportPkgScreenshot::DumpExportPkgScreenshot()
    :
    fHasValueBitmask(0),
    fCode(""),
    fHeight(0),
    fLength(0),
    fOrdering(0),
    fWidth(0)
{
}


DumpExportPkgScreenshot::DumpExportPkgScreenshot(const BMessage* from)
    :
    fHasValueBitmask(0)
{

    if (from->FindString("Code", &fCode) == B_OK)
        fHasValueBitmask |= kCodeBitmask;
    if (from->FindInt64("Height", &fHeight) == B_OK)
         fHasValueBitmask |= kHeightBitmask;
    if (from->FindInt64("Length", &fLength) == B_OK)
         fHasValueBitmask |= kLengthBitmask;
    if (from->FindInt64("Ordering", &fOrdering) == B_OK)
         fHasValueBitmask |= kOrderingBitmask;
    if (from->FindInt64("Width", &fWidth) == B_OK)
         fHasValueBitmask |= kWidthBitmask;

}


DumpExportPkgScreenshot::~DumpExportPkgScreenshot()
{
}


bool
DumpExportPkgScreenshot::operator==(const DumpExportPkgScreenshot& other) const
{
    if (fHasValueBitmask != other.fHasValueBitmask)
        return false;
    if (0 != (fHasValueBitmask & kHeightBitmask) && fHeight != other.fHeight)
        return false;
    if (0 != (fHasValueBitmask & kLengthBitmask) && fLength != other.fLength)
        return false;
    if (0 != (fHasValueBitmask & kOrderingBitmask) && fOrdering != other.fOrdering)
        return false;
    if (0 != (fHasValueBitmask & kWidthBitmask) && fWidth != other.fWidth)
        return false;
    if (0 != (fHasValueBitmask & kCodeBitmask) && fCode != other.fCode)
        return false;

    return true;
}


bool
DumpExportPkgScreenshot::operator!=(const DumpExportPkgScreenshot& other) const
{
	return !(*this == other);
}


status_t
DumpExportPkgScreenshot::IsValid() const
{
    return IsValid(NULL);
}


status_t
DumpExportPkgScreenshot::IsValid(ValidationFailures* failures) const
{
    status_t result = B_OK;

    {
        status_t propResult = IsValidCode(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidHeight(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidLength(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidOrdering(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidWidth(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }

    return result;
}


void
DumpExportPkgScreenshot::_SetCode(const BString& value)
{
    fHasValueBitmask |= kCodeBitmask;
    fCode = value;
}


void
DumpExportPkgScreenshot::_UnsetCode()
{
    fHasValueBitmask &= ~kCodeBitmask;
    fCode = "";
}


bool
DumpExportPkgScreenshot::IsSetCode() const
{
    return 0 != (fHasValueBitmask & kCodeBitmask);
}


status_t
DumpExportPkgScreenshot::IsValidCode() const
{
    return IsValidCode(NULL);
}


status_t
DumpExportPkgScreenshot::IsValidCode(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportPkgScreenshot::Code() const
{
    return fCode;
}


void
DumpExportPkgScreenshot::_SetHeight(int64 value)
{
    fHasValueBitmask |= kHeightBitmask;
    fHeight = value;
}


void
DumpExportPkgScreenshot::_UnsetHeight()
{
    fHasValueBitmask &= ~kHeightBitmask;
    fHeight = 0;
}


bool
DumpExportPkgScreenshot::IsSetHeight() const
{
    return 0 != (fHasValueBitmask & kHeightBitmask);
}


status_t
DumpExportPkgScreenshot::IsValidHeight() const
{
    return IsValidHeight(NULL);
}


status_t
DumpExportPkgScreenshot::IsValidHeight(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


int64
DumpExportPkgScreenshot::Height() const
{
    return fHeight;
}


void
DumpExportPkgScreenshot::_SetLength(int64 value)
{
    fHasValueBitmask |= kLengthBitmask;
    fLength = value;
}


void
DumpExportPkgScreenshot::_UnsetLength()
{
    fHasValueBitmask &= ~kLengthBitmask;
    fLength = 0;
}


bool
DumpExportPkgScreenshot::IsSetLength() const
{
    return 0 != (fHasValueBitmask & kLengthBitmask);
}


status_t
DumpExportPkgScreenshot::IsValidLength() const
{
    return IsValidLength(NULL);
}


status_t
DumpExportPkgScreenshot::IsValidLength(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


int64
DumpExportPkgScreenshot::Length() const
{
    return fLength;
}


void
DumpExportPkgScreenshot::_SetOrdering(int64 value)
{
    fHasValueBitmask |= kOrderingBitmask;
    fOrdering = value;
}


void
DumpExportPkgScreenshot::_UnsetOrdering()
{
    fHasValueBitmask &= ~kOrderingBitmask;
    fOrdering = 0;
}


bool
DumpExportPkgScreenshot::IsSetOrdering() const
{
    return 0 != (fHasValueBitmask & kOrderingBitmask);
}


status_t
DumpExportPkgScreenshot::IsValidOrdering() const
{
    return IsValidOrdering(NULL);
}


status_t
DumpExportPkgScreenshot::IsValidOrdering(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


int64
DumpExportPkgScreenshot::Ordering() const
{
    return fOrdering;
}


void
DumpExportPkgScreenshot::_SetWidth(int64 value)
{
    fHasValueBitmask |= kWidthBitmask;
    fWidth = value;
}


void
DumpExportPkgScreenshot::_UnsetWidth()
{
    fHasValueBitmask &= ~kWidthBitmask;
    fWidth = 0;
}


bool
DumpExportPkgScreenshot::IsSetWidth() const
{
    return 0 != (fHasValueBitmask & kWidthBitmask);
}


status_t
DumpExportPkgScreenshot::IsValidWidth() const
{
    return IsValidWidth(NULL);
}


status_t
DumpExportPkgScreenshot::IsValidWidth(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


int64
DumpExportPkgScreenshot::Width() const
{
    return fWidth;
}



status_t
DumpExportPkgScreenshot::Archive(BMessage* into, bool deep) const
{

    status_t result = B_OK;

    if (result == B_OK && 0 != (fHasValueBitmask & kCodeBitmask))
        result = into->AddString("Code", fCode);

    if (result == B_OK && 0 != (fHasValueBitmask & kHeightBitmask))
        result = into->AddInt64("Height", fHeight);

    if (result == B_OK && 0 != (fHasValueBitmask & kLengthBitmask))
        result = into->AddInt64("Length", fLength);

    if (result == B_OK && 0 != (fHasValueBitmask & kOrderingBitmask))
        result = into->AddInt64("Ordering", fOrdering);

    if (result == B_OK && 0 != (fHasValueBitmask & kWidthBitmask))
        result = into->AddInt64("Width", fWidth);

    return result;
}


DumpExportPkgScreenshotBuilder::DumpExportPkgScreenshotBuilder()
    :
    fHasValueBitmask(0),
    fSourceRef(),
    fCode(""),
    fHeight(0),
    fLength(0),
    fOrdering(0),
    fWidth(0)
{
}


DumpExportPkgScreenshotBuilder::DumpExportPkgScreenshotBuilder(const DumpExportPkgScreenshotRef& source)
    :
    fHasValueBitmask(0),
    fSourceRef(source),
    fCode(""),
    fHeight(0),
    fLength(0),
    fOrdering(0),
    fWidth(0)
{
}


DumpExportPkgScreenshotBuilder::~DumpExportPkgScreenshotBuilder()
{
}


void
DumpExportPkgScreenshotBuilder::_InitFromSource()
{
    if (fSourceRef.IsSet()) {
        _Init(fSourceRef.Get());
        fSourceRef.Unset();
    }
}


void
DumpExportPkgScreenshotBuilder::_Init(const DumpExportPkgScreenshot* source)
{
    if (source->IsSetCode()) {
        fHasValueBitmask |= DumpExportPkgScreenshot::kCodeBitmask;
        fCode = source->Code();
    }
    if (source->IsSetHeight()) {
        fHasValueBitmask |= DumpExportPkgScreenshot::kHeightBitmask;
        fHeight = source->Height();
    }
    if (source->IsSetLength()) {
        fHasValueBitmask |= DumpExportPkgScreenshot::kLengthBitmask;
        fLength = source->Length();
    }
    if (source->IsSetOrdering()) {
        fHasValueBitmask |= DumpExportPkgScreenshot::kOrderingBitmask;
        fOrdering = source->Ordering();
    }
    if (source->IsSetWidth()) {
        fHasValueBitmask |= DumpExportPkgScreenshot::kWidthBitmask;
        fWidth = source->Width();
    }

}




DumpExportPkgScreenshotBuilder&
DumpExportPkgScreenshotBuilder::WithCode(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetCode() || fSourceRef->Code() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkgScreenshot::kCodeBitmask;
        fCode = value;
    }
    return *this;
}


DumpExportPkgScreenshotBuilder&
DumpExportPkgScreenshotBuilder::WithoutCode()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetCode()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkgScreenshot::kCodeBitmask;
        fCode = "";
    }
    return *this;
}


DumpExportPkgScreenshotBuilder&
DumpExportPkgScreenshotBuilder::WithHeight(int64 value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetHeight() || fSourceRef->Height() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkgScreenshot::kHeightBitmask;
        fHeight = value;
    }
    return *this;
}


DumpExportPkgScreenshotBuilder&
DumpExportPkgScreenshotBuilder::WithoutHeight()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetHeight()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkgScreenshot::kHeightBitmask;
        fHeight = 0;
    }
    return *this;
}


DumpExportPkgScreenshotBuilder&
DumpExportPkgScreenshotBuilder::WithLength(int64 value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetLength() || fSourceRef->Length() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkgScreenshot::kLengthBitmask;
        fLength = value;
    }
    return *this;
}


DumpExportPkgScreenshotBuilder&
DumpExportPkgScreenshotBuilder::WithoutLength()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetLength()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkgScreenshot::kLengthBitmask;
        fLength = 0;
    }
    return *this;
}


DumpExportPkgScreenshotBuilder&
DumpExportPkgScreenshotBuilder::WithOrdering(int64 value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetOrdering() || fSourceRef->Ordering() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkgScreenshot::kOrderingBitmask;
        fOrdering = value;
    }
    return *this;
}


DumpExportPkgScreenshotBuilder&
DumpExportPkgScreenshotBuilder::WithoutOrdering()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetOrdering()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkgScreenshot::kOrderingBitmask;
        fOrdering = 0;
    }
    return *this;
}


DumpExportPkgScreenshotBuilder&
DumpExportPkgScreenshotBuilder::WithWidth(int64 value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetWidth() || fSourceRef->Width() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkgScreenshot::kWidthBitmask;
        fWidth = value;
    }
    return *this;
}


DumpExportPkgScreenshotBuilder&
DumpExportPkgScreenshotBuilder::WithoutWidth()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetWidth()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkgScreenshot::kWidthBitmask;
        fWidth = 0;
    }
    return *this;
}


DumpExportPkgScreenshotRef
DumpExportPkgScreenshotBuilder::BuildRef()
{
    if (fSourceRef.IsSet())
        return fSourceRef;

    DumpExportPkgScreenshot* result = new DumpExportPkgScreenshot();

    if (0 != (fHasValueBitmask & DumpExportPkgScreenshot::kCodeBitmask))
        result->_SetCode(fCode);
    if (0 != (fHasValueBitmask & DumpExportPkgScreenshot::kHeightBitmask))
        result->_SetHeight(fHeight);
    if (0 != (fHasValueBitmask & DumpExportPkgScreenshot::kLengthBitmask))
        result->_SetLength(fLength);
    if (0 != (fHasValueBitmask & DumpExportPkgScreenshot::kOrderingBitmask))
        result->_SetOrdering(fOrdering);
    if (0 != (fHasValueBitmask & DumpExportPkgScreenshot::kWidthBitmask))
        result->_SetWidth(fWidth);

    return DumpExportPkgScreenshotRef(result, true);
}


/*! Sets the builder as if it had no values set. Even if it was initialized
    with an existing object, it will be reset with no values.
*/
DumpExportPkgScreenshotBuilder&
DumpExportPkgScreenshotBuilder::Clear()
{
    fHasValueBitmask = 0;
    fSourceRef.Unset();
    return *this;
}

#include <Catalog.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "DumpExportPkgVersion"


/*static*/ const uint16 DumpExportPkgVersion::kArchitectureCodeBitmask = (1 << 0);
/*static*/ const uint16 DumpExportPkgVersion::kCreateTimestampBitmask = (1 << 1);
/*static*/ const uint16 DumpExportPkgVersion::kDescriptionBitmask = (1 << 2);
/*static*/ const uint16 DumpExportPkgVersion::kMajorBitmask = (1 << 3);
/*static*/ const uint16 DumpExportPkgVersion::kMicroBitmask = (1 << 4);
/*static*/ const uint16 DumpExportPkgVersion::kMinorBitmask = (1 << 5);
/*static*/ const uint16 DumpExportPkgVersion::kModifyTimestampBitmask = (1 << 6);
/*static*/ const uint16 DumpExportPkgVersion::kPayloadLengthBitmask = (1 << 7);
/*static*/ const uint16 DumpExportPkgVersion::kPreReleaseBitmask = (1 << 8);
/*static*/ const uint16 DumpExportPkgVersion::kRevisionBitmask = (1 << 9);
/*static*/ const uint16 DumpExportPkgVersion::kSummaryBitmask = (1 << 10);
/*static*/ const uint16 DumpExportPkgVersion::kTitleBitmask = (1 << 11);


/*static*/ const char* DumpExportPkgVersion::kArchitectureCodePropertyName = "ArchitectureCode";
/*static*/ const char* DumpExportPkgVersion::kCreateTimestampPropertyName = "CreateTimestamp";
/*static*/ const char* DumpExportPkgVersion::kDescriptionPropertyName = "Description";
/*static*/ const char* DumpExportPkgVersion::kMajorPropertyName = "Major";
/*static*/ const char* DumpExportPkgVersion::kMicroPropertyName = "Micro";
/*static*/ const char* DumpExportPkgVersion::kMinorPropertyName = "Minor";
/*static*/ const char* DumpExportPkgVersion::kModifyTimestampPropertyName = "ModifyTimestamp";
/*static*/ const char* DumpExportPkgVersion::kPayloadLengthPropertyName = "PayloadLength";
/*static*/ const char* DumpExportPkgVersion::kPreReleasePropertyName = "PreRelease";
/*static*/ const char* DumpExportPkgVersion::kRevisionPropertyName = "Revision";
/*static*/ const char* DumpExportPkgVersion::kSummaryPropertyName = "Summary";
/*static*/ const char* DumpExportPkgVersion::kTitlePropertyName = "Title";


DumpExportPkgVersion::DumpExportPkgVersion()
    :
    fHasValueBitmask(0),
    fArchitectureCode(""),
    fCreateTimestamp(0),
    fDescription(""),
    fMajor(""),
    fMicro(""),
    fMinor(""),
    fModifyTimestamp(0),
    fPayloadLength(0),
    fPreRelease(""),
    fRevision(0),
    fSummary(""),
    fTitle("")
{
}


DumpExportPkgVersion::DumpExportPkgVersion(const BMessage* from)
    :
    fHasValueBitmask(0)
{

    if (from->FindString("ArchitectureCode", &fArchitectureCode) == B_OK)
        fHasValueBitmask |= kArchitectureCodeBitmask;
    if (from->FindInt64("CreateTimestamp", &fCreateTimestamp) == B_OK)
         fHasValueBitmask |= kCreateTimestampBitmask;
    if (from->FindString("Description", &fDescription) == B_OK)
        fHasValueBitmask |= kDescriptionBitmask;
    if (from->FindString("Major", &fMajor) == B_OK)
        fHasValueBitmask |= kMajorBitmask;
    if (from->FindString("Micro", &fMicro) == B_OK)
        fHasValueBitmask |= kMicroBitmask;
    if (from->FindString("Minor", &fMinor) == B_OK)
        fHasValueBitmask |= kMinorBitmask;
    if (from->FindInt64("ModifyTimestamp", &fModifyTimestamp) == B_OK)
         fHasValueBitmask |= kModifyTimestampBitmask;
    if (from->FindInt64("PayloadLength", &fPayloadLength) == B_OK)
         fHasValueBitmask |= kPayloadLengthBitmask;
    if (from->FindString("PreRelease", &fPreRelease) == B_OK)
        fHasValueBitmask |= kPreReleaseBitmask;
    if (from->FindInt64("Revision", &fRevision) == B_OK)
         fHasValueBitmask |= kRevisionBitmask;
    if (from->FindString("Summary", &fSummary) == B_OK)
        fHasValueBitmask |= kSummaryBitmask;
    if (from->FindString("Title", &fTitle) == B_OK)
        fHasValueBitmask |= kTitleBitmask;

}


DumpExportPkgVersion::~DumpExportPkgVersion()
{
}


bool
DumpExportPkgVersion::operator==(const DumpExportPkgVersion& other) const
{
    if (fHasValueBitmask != other.fHasValueBitmask)
        return false;
    if (0 != (fHasValueBitmask & kCreateTimestampBitmask) && fCreateTimestamp != other.fCreateTimestamp)
        return false;
    if (0 != (fHasValueBitmask & kModifyTimestampBitmask) && fModifyTimestamp != other.fModifyTimestamp)
        return false;
    if (0 != (fHasValueBitmask & kPayloadLengthBitmask) && fPayloadLength != other.fPayloadLength)
        return false;
    if (0 != (fHasValueBitmask & kRevisionBitmask) && fRevision != other.fRevision)
        return false;
    if (0 != (fHasValueBitmask & kArchitectureCodeBitmask) && fArchitectureCode != other.fArchitectureCode)
        return false;
    if (0 != (fHasValueBitmask & kDescriptionBitmask) && fDescription != other.fDescription)
        return false;
    if (0 != (fHasValueBitmask & kMajorBitmask) && fMajor != other.fMajor)
        return false;
    if (0 != (fHasValueBitmask & kMicroBitmask) && fMicro != other.fMicro)
        return false;
    if (0 != (fHasValueBitmask & kMinorBitmask) && fMinor != other.fMinor)
        return false;
    if (0 != (fHasValueBitmask & kPreReleaseBitmask) && fPreRelease != other.fPreRelease)
        return false;
    if (0 != (fHasValueBitmask & kSummaryBitmask) && fSummary != other.fSummary)
        return false;
    if (0 != (fHasValueBitmask & kTitleBitmask) && fTitle != other.fTitle)
        return false;

    return true;
}


bool
DumpExportPkgVersion::operator!=(const DumpExportPkgVersion& other) const
{
	return !(*this == other);
}


status_t
DumpExportPkgVersion::IsValid() const
{
    return IsValid(NULL);
}


status_t
DumpExportPkgVersion::IsValid(ValidationFailures* failures) const
{
    status_t result = B_OK;

    {
        status_t propResult = IsValidArchitectureCode(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidCreateTimestamp(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidDescription(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidMajor(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidMicro(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidMinor(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidModifyTimestamp(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidPayloadLength(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidPreRelease(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidRevision(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidSummary(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidTitle(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }

    return result;
}


void
DumpExportPkgVersion::_SetArchitectureCode(const BString& value)
{
    fHasValueBitmask |= kArchitectureCodeBitmask;
    fArchitectureCode = value;
}


void
DumpExportPkgVersion::_UnsetArchitectureCode()
{
    fHasValueBitmask &= ~kArchitectureCodeBitmask;
    fArchitectureCode = "";
}


bool
DumpExportPkgVersion::IsSetArchitectureCode() const
{
    return 0 != (fHasValueBitmask & kArchitectureCodeBitmask);
}


status_t
DumpExportPkgVersion::IsValidArchitectureCode() const
{
    return IsValidArchitectureCode(NULL);
}


status_t
DumpExportPkgVersion::IsValidArchitectureCode(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportPkgVersion::ArchitectureCode() const
{
    return fArchitectureCode;
}


void
DumpExportPkgVersion::_SetCreateTimestamp(int64 value)
{
    fHasValueBitmask |= kCreateTimestampBitmask;
    fCreateTimestamp = value;
}


void
DumpExportPkgVersion::_UnsetCreateTimestamp()
{
    fHasValueBitmask &= ~kCreateTimestampBitmask;
    fCreateTimestamp = 0;
}


bool
DumpExportPkgVersion::IsSetCreateTimestamp() const
{
    return 0 != (fHasValueBitmask & kCreateTimestampBitmask);
}


status_t
DumpExportPkgVersion::IsValidCreateTimestamp() const
{
    return IsValidCreateTimestamp(NULL);
}


status_t
DumpExportPkgVersion::IsValidCreateTimestamp(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


int64
DumpExportPkgVersion::CreateTimestamp() const
{
    return fCreateTimestamp;
}


void
DumpExportPkgVersion::_SetDescription(const BString& value)
{
    fHasValueBitmask |= kDescriptionBitmask;
    fDescription = value;
}


void
DumpExportPkgVersion::_UnsetDescription()
{
    fHasValueBitmask &= ~kDescriptionBitmask;
    fDescription = "";
}


bool
DumpExportPkgVersion::IsSetDescription() const
{
    return 0 != (fHasValueBitmask & kDescriptionBitmask);
}


status_t
DumpExportPkgVersion::IsValidDescription() const
{
    return IsValidDescription(NULL);
}


status_t
DumpExportPkgVersion::IsValidDescription(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportPkgVersion::Description() const
{
    return fDescription;
}


void
DumpExportPkgVersion::_SetMajor(const BString& value)
{
    fHasValueBitmask |= kMajorBitmask;
    fMajor = value;
}


void
DumpExportPkgVersion::_UnsetMajor()
{
    fHasValueBitmask &= ~kMajorBitmask;
    fMajor = "";
}


bool
DumpExportPkgVersion::IsSetMajor() const
{
    return 0 != (fHasValueBitmask & kMajorBitmask);
}


status_t
DumpExportPkgVersion::IsValidMajor() const
{
    return IsValidMajor(NULL);
}


status_t
DumpExportPkgVersion::IsValidMajor(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportPkgVersion::Major() const
{
    return fMajor;
}


void
DumpExportPkgVersion::_SetMicro(const BString& value)
{
    fHasValueBitmask |= kMicroBitmask;
    fMicro = value;
}


void
DumpExportPkgVersion::_UnsetMicro()
{
    fHasValueBitmask &= ~kMicroBitmask;
    fMicro = "";
}


bool
DumpExportPkgVersion::IsSetMicro() const
{
    return 0 != (fHasValueBitmask & kMicroBitmask);
}


status_t
DumpExportPkgVersion::IsValidMicro() const
{
    return IsValidMicro(NULL);
}


status_t
DumpExportPkgVersion::IsValidMicro(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportPkgVersion::Micro() const
{
    return fMicro;
}


void
DumpExportPkgVersion::_SetMinor(const BString& value)
{
    fHasValueBitmask |= kMinorBitmask;
    fMinor = value;
}


void
DumpExportPkgVersion::_UnsetMinor()
{
    fHasValueBitmask &= ~kMinorBitmask;
    fMinor = "";
}


bool
DumpExportPkgVersion::IsSetMinor() const
{
    return 0 != (fHasValueBitmask & kMinorBitmask);
}


status_t
DumpExportPkgVersion::IsValidMinor() const
{
    return IsValidMinor(NULL);
}


status_t
DumpExportPkgVersion::IsValidMinor(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportPkgVersion::Minor() const
{
    return fMinor;
}


void
DumpExportPkgVersion::_SetModifyTimestamp(int64 value)
{
    fHasValueBitmask |= kModifyTimestampBitmask;
    fModifyTimestamp = value;
}


void
DumpExportPkgVersion::_UnsetModifyTimestamp()
{
    fHasValueBitmask &= ~kModifyTimestampBitmask;
    fModifyTimestamp = 0;
}


bool
DumpExportPkgVersion::IsSetModifyTimestamp() const
{
    return 0 != (fHasValueBitmask & kModifyTimestampBitmask);
}


status_t
DumpExportPkgVersion::IsValidModifyTimestamp() const
{
    return IsValidModifyTimestamp(NULL);
}


status_t
DumpExportPkgVersion::IsValidModifyTimestamp(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


int64
DumpExportPkgVersion::ModifyTimestamp() const
{
    return fModifyTimestamp;
}


void
DumpExportPkgVersion::_SetPayloadLength(int64 value)
{
    fHasValueBitmask |= kPayloadLengthBitmask;
    fPayloadLength = value;
}


void
DumpExportPkgVersion::_UnsetPayloadLength()
{
    fHasValueBitmask &= ~kPayloadLengthBitmask;
    fPayloadLength = 0;
}


bool
DumpExportPkgVersion::IsSetPayloadLength() const
{
    return 0 != (fHasValueBitmask & kPayloadLengthBitmask);
}


status_t
DumpExportPkgVersion::IsValidPayloadLength() const
{
    return IsValidPayloadLength(NULL);
}


status_t
DumpExportPkgVersion::IsValidPayloadLength(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


int64
DumpExportPkgVersion::PayloadLength() const
{
    return fPayloadLength;
}


void
DumpExportPkgVersion::_SetPreRelease(const BString& value)
{
    fHasValueBitmask |= kPreReleaseBitmask;
    fPreRelease = value;
}


void
DumpExportPkgVersion::_UnsetPreRelease()
{
    fHasValueBitmask &= ~kPreReleaseBitmask;
    fPreRelease = "";
}


bool
DumpExportPkgVersion::IsSetPreRelease() const
{
    return 0 != (fHasValueBitmask & kPreReleaseBitmask);
}


status_t
DumpExportPkgVersion::IsValidPreRelease() const
{
    return IsValidPreRelease(NULL);
}


status_t
DumpExportPkgVersion::IsValidPreRelease(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportPkgVersion::PreRelease() const
{
    return fPreRelease;
}


void
DumpExportPkgVersion::_SetRevision(int64 value)
{
    fHasValueBitmask |= kRevisionBitmask;
    fRevision = value;
}


void
DumpExportPkgVersion::_UnsetRevision()
{
    fHasValueBitmask &= ~kRevisionBitmask;
    fRevision = 0;
}


bool
DumpExportPkgVersion::IsSetRevision() const
{
    return 0 != (fHasValueBitmask & kRevisionBitmask);
}


status_t
DumpExportPkgVersion::IsValidRevision() const
{
    return IsValidRevision(NULL);
}


status_t
DumpExportPkgVersion::IsValidRevision(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


int64
DumpExportPkgVersion::Revision() const
{
    return fRevision;
}


void
DumpExportPkgVersion::_SetSummary(const BString& value)
{
    fHasValueBitmask |= kSummaryBitmask;
    fSummary = value;
}


void
DumpExportPkgVersion::_UnsetSummary()
{
    fHasValueBitmask &= ~kSummaryBitmask;
    fSummary = "";
}


bool
DumpExportPkgVersion::IsSetSummary() const
{
    return 0 != (fHasValueBitmask & kSummaryBitmask);
}


status_t
DumpExportPkgVersion::IsValidSummary() const
{
    return IsValidSummary(NULL);
}


status_t
DumpExportPkgVersion::IsValidSummary(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportPkgVersion::Summary() const
{
    return fSummary;
}


void
DumpExportPkgVersion::_SetTitle(const BString& value)
{
    fHasValueBitmask |= kTitleBitmask;
    fTitle = value;
}


void
DumpExportPkgVersion::_UnsetTitle()
{
    fHasValueBitmask &= ~kTitleBitmask;
    fTitle = "";
}


bool
DumpExportPkgVersion::IsSetTitle() const
{
    return 0 != (fHasValueBitmask & kTitleBitmask);
}


status_t
DumpExportPkgVersion::IsValidTitle() const
{
    return IsValidTitle(NULL);
}


status_t
DumpExportPkgVersion::IsValidTitle(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportPkgVersion::Title() const
{
    return fTitle;
}



status_t
DumpExportPkgVersion::Archive(BMessage* into, bool deep) const
{

    status_t result = B_OK;

    if (result == B_OK && 0 != (fHasValueBitmask & kArchitectureCodeBitmask))
        result = into->AddString("ArchitectureCode", fArchitectureCode);

    if (result == B_OK && 0 != (fHasValueBitmask & kCreateTimestampBitmask))
        result = into->AddInt64("CreateTimestamp", fCreateTimestamp);

    if (result == B_OK && 0 != (fHasValueBitmask & kDescriptionBitmask))
        result = into->AddString("Description", fDescription);

    if (result == B_OK && 0 != (fHasValueBitmask & kMajorBitmask))
        result = into->AddString("Major", fMajor);

    if (result == B_OK && 0 != (fHasValueBitmask & kMicroBitmask))
        result = into->AddString("Micro", fMicro);

    if (result == B_OK && 0 != (fHasValueBitmask & kMinorBitmask))
        result = into->AddString("Minor", fMinor);

    if (result == B_OK && 0 != (fHasValueBitmask & kModifyTimestampBitmask))
        result = into->AddInt64("ModifyTimestamp", fModifyTimestamp);

    if (result == B_OK && 0 != (fHasValueBitmask & kPayloadLengthBitmask))
        result = into->AddInt64("PayloadLength", fPayloadLength);

    if (result == B_OK && 0 != (fHasValueBitmask & kPreReleaseBitmask))
        result = into->AddString("PreRelease", fPreRelease);

    if (result == B_OK && 0 != (fHasValueBitmask & kRevisionBitmask))
        result = into->AddInt64("Revision", fRevision);

    if (result == B_OK && 0 != (fHasValueBitmask & kSummaryBitmask))
        result = into->AddString("Summary", fSummary);

    if (result == B_OK && 0 != (fHasValueBitmask & kTitleBitmask))
        result = into->AddString("Title", fTitle);

    return result;
}


DumpExportPkgVersionBuilder::DumpExportPkgVersionBuilder()
    :
    fHasValueBitmask(0),
    fSourceRef(),
    fArchitectureCode(""),
    fCreateTimestamp(0),
    fDescription(""),
    fMajor(""),
    fMicro(""),
    fMinor(""),
    fModifyTimestamp(0),
    fPayloadLength(0),
    fPreRelease(""),
    fRevision(0),
    fSummary(""),
    fTitle("")
{
}


DumpExportPkgVersionBuilder::DumpExportPkgVersionBuilder(const DumpExportPkgVersionRef& source)
    :
    fHasValueBitmask(0),
    fSourceRef(source),
    fArchitectureCode(""),
    fCreateTimestamp(0),
    fDescription(""),
    fMajor(""),
    fMicro(""),
    fMinor(""),
    fModifyTimestamp(0),
    fPayloadLength(0),
    fPreRelease(""),
    fRevision(0),
    fSummary(""),
    fTitle("")
{
}


DumpExportPkgVersionBuilder::~DumpExportPkgVersionBuilder()
{
}


void
DumpExportPkgVersionBuilder::_InitFromSource()
{
    if (fSourceRef.IsSet()) {
        _Init(fSourceRef.Get());
        fSourceRef.Unset();
    }
}


void
DumpExportPkgVersionBuilder::_Init(const DumpExportPkgVersion* source)
{
    if (source->IsSetArchitectureCode()) {
        fHasValueBitmask |= DumpExportPkgVersion::kArchitectureCodeBitmask;
        fArchitectureCode = source->ArchitectureCode();
    }
    if (source->IsSetCreateTimestamp()) {
        fHasValueBitmask |= DumpExportPkgVersion::kCreateTimestampBitmask;
        fCreateTimestamp = source->CreateTimestamp();
    }
    if (source->IsSetDescription()) {
        fHasValueBitmask |= DumpExportPkgVersion::kDescriptionBitmask;
        fDescription = source->Description();
    }
    if (source->IsSetMajor()) {
        fHasValueBitmask |= DumpExportPkgVersion::kMajorBitmask;
        fMajor = source->Major();
    }
    if (source->IsSetMicro()) {
        fHasValueBitmask |= DumpExportPkgVersion::kMicroBitmask;
        fMicro = source->Micro();
    }
    if (source->IsSetMinor()) {
        fHasValueBitmask |= DumpExportPkgVersion::kMinorBitmask;
        fMinor = source->Minor();
    }
    if (source->IsSetModifyTimestamp()) {
        fHasValueBitmask |= DumpExportPkgVersion::kModifyTimestampBitmask;
        fModifyTimestamp = source->ModifyTimestamp();
    }
    if (source->IsSetPayloadLength()) {
        fHasValueBitmask |= DumpExportPkgVersion::kPayloadLengthBitmask;
        fPayloadLength = source->PayloadLength();
    }
    if (source->IsSetPreRelease()) {
        fHasValueBitmask |= DumpExportPkgVersion::kPreReleaseBitmask;
        fPreRelease = source->PreRelease();
    }
    if (source->IsSetRevision()) {
        fHasValueBitmask |= DumpExportPkgVersion::kRevisionBitmask;
        fRevision = source->Revision();
    }
    if (source->IsSetSummary()) {
        fHasValueBitmask |= DumpExportPkgVersion::kSummaryBitmask;
        fSummary = source->Summary();
    }
    if (source->IsSetTitle()) {
        fHasValueBitmask |= DumpExportPkgVersion::kTitleBitmask;
        fTitle = source->Title();
    }

}




DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithArchitectureCode(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetArchitectureCode() || fSourceRef->ArchitectureCode() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkgVersion::kArchitectureCodeBitmask;
        fArchitectureCode = value;
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithoutArchitectureCode()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetArchitectureCode()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkgVersion::kArchitectureCodeBitmask;
        fArchitectureCode = "";
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithCreateTimestamp(int64 value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetCreateTimestamp() || fSourceRef->CreateTimestamp() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkgVersion::kCreateTimestampBitmask;
        fCreateTimestamp = value;
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithoutCreateTimestamp()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetCreateTimestamp()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkgVersion::kCreateTimestampBitmask;
        fCreateTimestamp = 0;
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithDescription(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetDescription() || fSourceRef->Description() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkgVersion::kDescriptionBitmask;
        fDescription = value;
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithoutDescription()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetDescription()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkgVersion::kDescriptionBitmask;
        fDescription = "";
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithMajor(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetMajor() || fSourceRef->Major() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkgVersion::kMajorBitmask;
        fMajor = value;
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithoutMajor()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetMajor()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkgVersion::kMajorBitmask;
        fMajor = "";
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithMicro(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetMicro() || fSourceRef->Micro() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkgVersion::kMicroBitmask;
        fMicro = value;
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithoutMicro()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetMicro()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkgVersion::kMicroBitmask;
        fMicro = "";
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithMinor(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetMinor() || fSourceRef->Minor() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkgVersion::kMinorBitmask;
        fMinor = value;
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithoutMinor()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetMinor()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkgVersion::kMinorBitmask;
        fMinor = "";
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithModifyTimestamp(int64 value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetModifyTimestamp() || fSourceRef->ModifyTimestamp() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkgVersion::kModifyTimestampBitmask;
        fModifyTimestamp = value;
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithoutModifyTimestamp()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetModifyTimestamp()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkgVersion::kModifyTimestampBitmask;
        fModifyTimestamp = 0;
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithPayloadLength(int64 value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetPayloadLength() || fSourceRef->PayloadLength() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkgVersion::kPayloadLengthBitmask;
        fPayloadLength = value;
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithoutPayloadLength()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetPayloadLength()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkgVersion::kPayloadLengthBitmask;
        fPayloadLength = 0;
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithPreRelease(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetPreRelease() || fSourceRef->PreRelease() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkgVersion::kPreReleaseBitmask;
        fPreRelease = value;
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithoutPreRelease()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetPreRelease()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkgVersion::kPreReleaseBitmask;
        fPreRelease = "";
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithRevision(int64 value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetRevision() || fSourceRef->Revision() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkgVersion::kRevisionBitmask;
        fRevision = value;
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithoutRevision()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetRevision()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkgVersion::kRevisionBitmask;
        fRevision = 0;
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithSummary(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetSummary() || fSourceRef->Summary() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkgVersion::kSummaryBitmask;
        fSummary = value;
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithoutSummary()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetSummary()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkgVersion::kSummaryBitmask;
        fSummary = "";
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithTitle(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetTitle() || fSourceRef->Title() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkgVersion::kTitleBitmask;
        fTitle = value;
    }
    return *this;
}


DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::WithoutTitle()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetTitle()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkgVersion::kTitleBitmask;
        fTitle = "";
    }
    return *this;
}


DumpExportPkgVersionRef
DumpExportPkgVersionBuilder::BuildRef()
{
    if (fSourceRef.IsSet())
        return fSourceRef;

    DumpExportPkgVersion* result = new DumpExportPkgVersion();

    if (0 != (fHasValueBitmask & DumpExportPkgVersion::kArchitectureCodeBitmask))
        result->_SetArchitectureCode(fArchitectureCode);
    if (0 != (fHasValueBitmask & DumpExportPkgVersion::kCreateTimestampBitmask))
        result->_SetCreateTimestamp(fCreateTimestamp);
    if (0 != (fHasValueBitmask & DumpExportPkgVersion::kDescriptionBitmask))
        result->_SetDescription(fDescription);
    if (0 != (fHasValueBitmask & DumpExportPkgVersion::kMajorBitmask))
        result->_SetMajor(fMajor);
    if (0 != (fHasValueBitmask & DumpExportPkgVersion::kMicroBitmask))
        result->_SetMicro(fMicro);
    if (0 != (fHasValueBitmask & DumpExportPkgVersion::kMinorBitmask))
        result->_SetMinor(fMinor);
    if (0 != (fHasValueBitmask & DumpExportPkgVersion::kModifyTimestampBitmask))
        result->_SetModifyTimestamp(fModifyTimestamp);
    if (0 != (fHasValueBitmask & DumpExportPkgVersion::kPayloadLengthBitmask))
        result->_SetPayloadLength(fPayloadLength);
    if (0 != (fHasValueBitmask & DumpExportPkgVersion::kPreReleaseBitmask))
        result->_SetPreRelease(fPreRelease);
    if (0 != (fHasValueBitmask & DumpExportPkgVersion::kRevisionBitmask))
        result->_SetRevision(fRevision);
    if (0 != (fHasValueBitmask & DumpExportPkgVersion::kSummaryBitmask))
        result->_SetSummary(fSummary);
    if (0 != (fHasValueBitmask & DumpExportPkgVersion::kTitleBitmask))
        result->_SetTitle(fTitle);

    return DumpExportPkgVersionRef(result, true);
}


/*! Sets the builder as if it had no values set. Even if it was initialized
    with an existing object, it will be reset with no values.
*/
DumpExportPkgVersionBuilder&
DumpExportPkgVersionBuilder::Clear()
{
    fHasValueBitmask = 0;
    fSourceRef.Unset();
    return *this;
}

#include <Catalog.h>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "DumpExportPkg"


/*static*/ const uint16 DumpExportPkg::kCreateTimestampBitmask = (1 << 0);
/*static*/ const uint16 DumpExportPkg::kDerivedRatingBitmask = (1 << 1);
/*static*/ const uint16 DumpExportPkg::kDerivedRatingSampleSizeBitmask = (1 << 2);
/*static*/ const uint16 DumpExportPkg::kHasChangelogBitmask = (1 << 3);
/*static*/ const uint16 DumpExportPkg::kIsDesktopBitmask = (1 << 4);
/*static*/ const uint16 DumpExportPkg::kIsNativeDesktopBitmask = (1 << 5);
/*static*/ const uint16 DumpExportPkg::kModifyTimestampBitmask = (1 << 6);
/*static*/ const uint16 DumpExportPkg::kNameBitmask = (1 << 7);
/*static*/ const uint16 DumpExportPkg::kPkgCategoriesBitmask = (1 << 8);
/*static*/ const uint16 DumpExportPkg::kPkgScreenshotsBitmask = (1 << 9);
/*static*/ const uint16 DumpExportPkg::kPkgVersionsBitmask = (1 << 10);
/*static*/ const uint16 DumpExportPkg::kProminenceOrderingBitmask = (1 << 11);


/*static*/ const char* DumpExportPkg::kCreateTimestampPropertyName = "CreateTimestamp";
/*static*/ const char* DumpExportPkg::kDerivedRatingPropertyName = "DerivedRating";
/*static*/ const char* DumpExportPkg::kDerivedRatingSampleSizePropertyName = "DerivedRatingSampleSize";
/*static*/ const char* DumpExportPkg::kHasChangelogPropertyName = "HasChangelog";
/*static*/ const char* DumpExportPkg::kIsDesktopPropertyName = "IsDesktop";
/*static*/ const char* DumpExportPkg::kIsNativeDesktopPropertyName = "IsNativeDesktop";
/*static*/ const char* DumpExportPkg::kModifyTimestampPropertyName = "ModifyTimestamp";
/*static*/ const char* DumpExportPkg::kNamePropertyName = "Name";
/*static*/ const char* DumpExportPkg::kPkgCategoriesPropertyName = "PkgCategories";
/*static*/ const char* DumpExportPkg::kPkgScreenshotsPropertyName = "PkgScreenshots";
/*static*/ const char* DumpExportPkg::kPkgVersionsPropertyName = "PkgVersions";
/*static*/ const char* DumpExportPkg::kProminenceOrderingPropertyName = "ProminenceOrdering";


DumpExportPkg::DumpExportPkg()
    :
    fHasValueBitmask(0),
    fCreateTimestamp(0),
    fDerivedRating(0.0),
    fDerivedRatingSampleSize(0),
    fHasChangelog(false),
    fIsDesktop(false),
    fIsNativeDesktop(false),
    fModifyTimestamp(0),
    fName(""),
    fPkgCategories(std::vector<DumpExportPkgCategoryRef>()),
    fPkgScreenshots(std::vector<DumpExportPkgScreenshotRef>()),
    fPkgVersions(std::vector<DumpExportPkgVersionRef>()),
    fProminenceOrdering(0)
{
}


DumpExportPkg::DumpExportPkg(const BMessage* from)
    :
    fHasValueBitmask(0)
{
    bool arrayIsSet;
    BString arrayItemKey;

    if (from->FindInt64("CreateTimestamp", &fCreateTimestamp) == B_OK)
         fHasValueBitmask |= kCreateTimestampBitmask;
    if (from->FindDouble("DerivedRating", &fDerivedRating) == B_OK)
         fHasValueBitmask |= kDerivedRatingBitmask;
    if (from->FindInt64("DerivedRatingSampleSize", &fDerivedRatingSampleSize) == B_OK)
         fHasValueBitmask |= kDerivedRatingSampleSizeBitmask;
    if (from->FindBool("HasChangelog", &fHasChangelog) == B_OK)
         fHasValueBitmask |= kHasChangelogBitmask;
    if (from->FindBool("IsDesktop", &fIsDesktop) == B_OK)
         fHasValueBitmask |= kIsDesktopBitmask;
    if (from->FindBool("IsNativeDesktop", &fIsNativeDesktop) == B_OK)
         fHasValueBitmask |= kIsNativeDesktopBitmask;
    if (from->FindInt64("ModifyTimestamp", &fModifyTimestamp) == B_OK)
         fHasValueBitmask |= kModifyTimestampBitmask;
    if (from->FindString("Name", &fName) == B_OK)
        fHasValueBitmask |= kNameBitmask;
    if (from->FindBool("PkgCategories_isSet", &arrayIsSet) == B_OK && arrayIsSet) {
        status_t arrayItemFindResult = B_OK;

        for (int32 i = 0; arrayItemFindResult == B_OK; i++) {
            arrayItemKey.SetToFormat("PkgCategories_%" B_PRId32, i);
            BMessage arrayItemMessage;
            arrayItemFindResult = from->FindMessage(arrayItemKey, &arrayItemMessage);
            if (arrayItemFindResult == B_OK) {
                DumpExportPkgCategory* arrayItemObject = new DumpExportPkgCategory(&arrayItemMessage);
                fPkgCategories.push_back(DumpExportPkgCategoryRef(arrayItemObject, true));
            }
        }
    }
    if (from->FindBool("PkgScreenshots_isSet", &arrayIsSet) == B_OK && arrayIsSet) {
        status_t arrayItemFindResult = B_OK;

        for (int32 i = 0; arrayItemFindResult == B_OK; i++) {
            arrayItemKey.SetToFormat("PkgScreenshots_%" B_PRId32, i);
            BMessage arrayItemMessage;
            arrayItemFindResult = from->FindMessage(arrayItemKey, &arrayItemMessage);
            if (arrayItemFindResult == B_OK) {
                DumpExportPkgScreenshot* arrayItemObject = new DumpExportPkgScreenshot(&arrayItemMessage);
                fPkgScreenshots.push_back(DumpExportPkgScreenshotRef(arrayItemObject, true));
            }
        }
    }
    if (from->FindBool("PkgVersions_isSet", &arrayIsSet) == B_OK && arrayIsSet) {
        status_t arrayItemFindResult = B_OK;

        for (int32 i = 0; arrayItemFindResult == B_OK; i++) {
            arrayItemKey.SetToFormat("PkgVersions_%" B_PRId32, i);
            BMessage arrayItemMessage;
            arrayItemFindResult = from->FindMessage(arrayItemKey, &arrayItemMessage);
            if (arrayItemFindResult == B_OK) {
                DumpExportPkgVersion* arrayItemObject = new DumpExportPkgVersion(&arrayItemMessage);
                fPkgVersions.push_back(DumpExportPkgVersionRef(arrayItemObject, true));
            }
        }
    }
    if (from->FindInt64("ProminenceOrdering", &fProminenceOrdering) == B_OK)
         fHasValueBitmask |= kProminenceOrderingBitmask;

}


DumpExportPkg::~DumpExportPkg()
{
}


bool
DumpExportPkg::operator==(const DumpExportPkg& other) const
{
    if (fHasValueBitmask != other.fHasValueBitmask)
        return false;
    if (0 != (fHasValueBitmask & kCreateTimestampBitmask) && fCreateTimestamp != other.fCreateTimestamp)
        return false;
    if (0 != (fHasValueBitmask & kDerivedRatingBitmask) && fDerivedRating != other.fDerivedRating)
        return false;
    if (0 != (fHasValueBitmask & kDerivedRatingSampleSizeBitmask) && fDerivedRatingSampleSize != other.fDerivedRatingSampleSize)
        return false;
    if (0 != (fHasValueBitmask & kHasChangelogBitmask) && fHasChangelog != other.fHasChangelog)
        return false;
    if (0 != (fHasValueBitmask & kIsDesktopBitmask) && fIsDesktop != other.fIsDesktop)
        return false;
    if (0 != (fHasValueBitmask & kIsNativeDesktopBitmask) && fIsNativeDesktop != other.fIsNativeDesktop)
        return false;
    if (0 != (fHasValueBitmask & kModifyTimestampBitmask) && fModifyTimestamp != other.fModifyTimestamp)
        return false;
    if (0 != (fHasValueBitmask & kProminenceOrderingBitmask) && fProminenceOrdering != other.fProminenceOrdering)
        return false;
    if (0 != (fHasValueBitmask & kNameBitmask) && fName != other.fName)
        return false;
    if (0 != (fHasValueBitmask & kPkgCategoriesBitmask)) {
        if (fPkgCategories.size() != other.fPkgCategories.size())
            return false;
        for (int32 i = fPkgCategories.size() - 1; i >= 0; i--) {
            if (*(fPkgCategories[i].Get()) != *(other.fPkgCategories[i].Get()))
                return false;

        }
    }
    if (0 != (fHasValueBitmask & kPkgScreenshotsBitmask)) {
        if (fPkgScreenshots.size() != other.fPkgScreenshots.size())
            return false;
        for (int32 i = fPkgScreenshots.size() - 1; i >= 0; i--) {
            if (*(fPkgScreenshots[i].Get()) != *(other.fPkgScreenshots[i].Get()))
                return false;

        }
    }
    if (0 != (fHasValueBitmask & kPkgVersionsBitmask)) {
        if (fPkgVersions.size() != other.fPkgVersions.size())
            return false;
        for (int32 i = fPkgVersions.size() - 1; i >= 0; i--) {
            if (*(fPkgVersions[i].Get()) != *(other.fPkgVersions[i].Get()))
                return false;

        }
    }

    return true;
}


bool
DumpExportPkg::operator!=(const DumpExportPkg& other) const
{
	return !(*this == other);
}


status_t
DumpExportPkg::IsValid() const
{
    return IsValid(NULL);
}


status_t
DumpExportPkg::IsValid(ValidationFailures* failures) const
{
    status_t result = B_OK;

    {
        status_t propResult = IsValidCreateTimestamp(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidDerivedRating(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidDerivedRatingSampleSize(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidHasChangelog(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidIsDesktop(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidIsNativeDesktop(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidModifyTimestamp(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidName(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidPkgCategories(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidPkgScreenshots(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidPkgVersions(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }
    {
        status_t propResult = IsValidProminenceOrdering(failures);
        if (propResult != B_OK && result == B_OK)
            result = propResult;
    }

    return result;
}


void
DumpExportPkg::_SetCreateTimestamp(int64 value)
{
    fHasValueBitmask |= kCreateTimestampBitmask;
    fCreateTimestamp = value;
}


void
DumpExportPkg::_UnsetCreateTimestamp()
{
    fHasValueBitmask &= ~kCreateTimestampBitmask;
    fCreateTimestamp = 0;
}


bool
DumpExportPkg::IsSetCreateTimestamp() const
{
    return 0 != (fHasValueBitmask & kCreateTimestampBitmask);
}


status_t
DumpExportPkg::IsValidCreateTimestamp() const
{
    return IsValidCreateTimestamp(NULL);
}


status_t
DumpExportPkg::IsValidCreateTimestamp(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


int64
DumpExportPkg::CreateTimestamp() const
{
    return fCreateTimestamp;
}


void
DumpExportPkg::_SetDerivedRating(double value)
{
    fHasValueBitmask |= kDerivedRatingBitmask;
    fDerivedRating = value;
}


void
DumpExportPkg::_UnsetDerivedRating()
{
    fHasValueBitmask &= ~kDerivedRatingBitmask;
    fDerivedRating = 0.0;
}


bool
DumpExportPkg::IsSetDerivedRating() const
{
    return 0 != (fHasValueBitmask & kDerivedRatingBitmask);
}


status_t
DumpExportPkg::IsValidDerivedRating() const
{
    return IsValidDerivedRating(NULL);
}


status_t
DumpExportPkg::IsValidDerivedRating(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


double
DumpExportPkg::DerivedRating() const
{
    return fDerivedRating;
}


void
DumpExportPkg::_SetDerivedRatingSampleSize(int64 value)
{
    fHasValueBitmask |= kDerivedRatingSampleSizeBitmask;
    fDerivedRatingSampleSize = value;
}


void
DumpExportPkg::_UnsetDerivedRatingSampleSize()
{
    fHasValueBitmask &= ~kDerivedRatingSampleSizeBitmask;
    fDerivedRatingSampleSize = 0;
}


bool
DumpExportPkg::IsSetDerivedRatingSampleSize() const
{
    return 0 != (fHasValueBitmask & kDerivedRatingSampleSizeBitmask);
}


status_t
DumpExportPkg::IsValidDerivedRatingSampleSize() const
{
    return IsValidDerivedRatingSampleSize(NULL);
}


status_t
DumpExportPkg::IsValidDerivedRatingSampleSize(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


int64
DumpExportPkg::DerivedRatingSampleSize() const
{
    return fDerivedRatingSampleSize;
}


void
DumpExportPkg::_SetHasChangelog(bool value)
{
    fHasValueBitmask |= kHasChangelogBitmask;
    fHasChangelog = value;
}


void
DumpExportPkg::_UnsetHasChangelog()
{
    fHasValueBitmask &= ~kHasChangelogBitmask;
    fHasChangelog = false;
}


bool
DumpExportPkg::IsSetHasChangelog() const
{
    return 0 != (fHasValueBitmask & kHasChangelogBitmask);
}


status_t
DumpExportPkg::IsValidHasChangelog() const
{
    return IsValidHasChangelog(NULL);
}


status_t
DumpExportPkg::IsValidHasChangelog(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


bool
DumpExportPkg::HasChangelog() const
{
    return fHasChangelog;
}


void
DumpExportPkg::_SetIsDesktop(bool value)
{
    fHasValueBitmask |= kIsDesktopBitmask;
    fIsDesktop = value;
}


void
DumpExportPkg::_UnsetIsDesktop()
{
    fHasValueBitmask &= ~kIsDesktopBitmask;
    fIsDesktop = false;
}


bool
DumpExportPkg::IsSetIsDesktop() const
{
    return 0 != (fHasValueBitmask & kIsDesktopBitmask);
}


status_t
DumpExportPkg::IsValidIsDesktop() const
{
    return IsValidIsDesktop(NULL);
}


status_t
DumpExportPkg::IsValidIsDesktop(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


bool
DumpExportPkg::IsDesktop() const
{
    return fIsDesktop;
}


void
DumpExportPkg::_SetIsNativeDesktop(bool value)
{
    fHasValueBitmask |= kIsNativeDesktopBitmask;
    fIsNativeDesktop = value;
}


void
DumpExportPkg::_UnsetIsNativeDesktop()
{
    fHasValueBitmask &= ~kIsNativeDesktopBitmask;
    fIsNativeDesktop = false;
}


bool
DumpExportPkg::IsSetIsNativeDesktop() const
{
    return 0 != (fHasValueBitmask & kIsNativeDesktopBitmask);
}


status_t
DumpExportPkg::IsValidIsNativeDesktop() const
{
    return IsValidIsNativeDesktop(NULL);
}


status_t
DumpExportPkg::IsValidIsNativeDesktop(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


bool
DumpExportPkg::IsNativeDesktop() const
{
    return fIsNativeDesktop;
}


void
DumpExportPkg::_SetModifyTimestamp(int64 value)
{
    fHasValueBitmask |= kModifyTimestampBitmask;
    fModifyTimestamp = value;
}


void
DumpExportPkg::_UnsetModifyTimestamp()
{
    fHasValueBitmask &= ~kModifyTimestampBitmask;
    fModifyTimestamp = 0;
}


bool
DumpExportPkg::IsSetModifyTimestamp() const
{
    return 0 != (fHasValueBitmask & kModifyTimestampBitmask);
}


status_t
DumpExportPkg::IsValidModifyTimestamp() const
{
    return IsValidModifyTimestamp(NULL);
}


status_t
DumpExportPkg::IsValidModifyTimestamp(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


int64
DumpExportPkg::ModifyTimestamp() const
{
    return fModifyTimestamp;
}


void
DumpExportPkg::_SetName(const BString& value)
{
    fHasValueBitmask |= kNameBitmask;
    fName = value;
}


void
DumpExportPkg::_UnsetName()
{
    fHasValueBitmask &= ~kNameBitmask;
    fName = "";
}


bool
DumpExportPkg::IsSetName() const
{
    return 0 != (fHasValueBitmask & kNameBitmask);
}


status_t
DumpExportPkg::IsValidName() const
{
    return IsValidName(NULL);
}


status_t
DumpExportPkg::IsValidName(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


const BString&
DumpExportPkg::Name() const
{
    return fName;
}


void
DumpExportPkg::_SetPkgCategories(const std::vector<DumpExportPkgCategoryRef>& value)
{
    fHasValueBitmask |= kPkgCategoriesBitmask;
    fPkgCategories = value;
}


void
DumpExportPkg::_UnsetPkgCategories()
{
    fHasValueBitmask &= ~kPkgCategoriesBitmask;
    fPkgCategories = std::vector<DumpExportPkgCategoryRef>();
}


bool
DumpExportPkg::IsSetPkgCategories() const
{
    return 0 != (fHasValueBitmask & kPkgCategoriesBitmask);
}


status_t
DumpExportPkg::IsValidPkgCategories() const
{
    return IsValidPkgCategories(NULL);
}


status_t
DumpExportPkg::IsValidPkgCategories(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


void
DumpExportPkg::_AddToPkgCategories(const DumpExportPkgCategoryRef& value)
{
    if (!value.IsSet()) {
        debugger("attempt to inset an unset object into an array field [fPkgCategories] of [DumpExportPkg]");
        return;
    }
    fHasValueBitmask |= kPkgCategoriesBitmask;
    fPkgCategories.push_back(value);
}


const std::vector<DumpExportPkgCategoryRef>
DumpExportPkg::PkgCategories() const
{
    return fPkgCategories;
}


int32
DumpExportPkg::CountPkgCategories() const
{
    return fPkgCategories.size();
}


const DumpExportPkgCategoryRef&
DumpExportPkg::PkgCategoriesItemAt(int32 index) const
{
    return fPkgCategories[index];
}


void
DumpExportPkg::_SetPkgScreenshots(const std::vector<DumpExportPkgScreenshotRef>& value)
{
    fHasValueBitmask |= kPkgScreenshotsBitmask;
    fPkgScreenshots = value;
}


void
DumpExportPkg::_UnsetPkgScreenshots()
{
    fHasValueBitmask &= ~kPkgScreenshotsBitmask;
    fPkgScreenshots = std::vector<DumpExportPkgScreenshotRef>();
}


bool
DumpExportPkg::IsSetPkgScreenshots() const
{
    return 0 != (fHasValueBitmask & kPkgScreenshotsBitmask);
}


status_t
DumpExportPkg::IsValidPkgScreenshots() const
{
    return IsValidPkgScreenshots(NULL);
}


status_t
DumpExportPkg::IsValidPkgScreenshots(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


void
DumpExportPkg::_AddToPkgScreenshots(const DumpExportPkgScreenshotRef& value)
{
    if (!value.IsSet()) {
        debugger("attempt to inset an unset object into an array field [fPkgScreenshots] of [DumpExportPkg]");
        return;
    }
    fHasValueBitmask |= kPkgScreenshotsBitmask;
    fPkgScreenshots.push_back(value);
}


const std::vector<DumpExportPkgScreenshotRef>
DumpExportPkg::PkgScreenshots() const
{
    return fPkgScreenshots;
}


int32
DumpExportPkg::CountPkgScreenshots() const
{
    return fPkgScreenshots.size();
}


const DumpExportPkgScreenshotRef&
DumpExportPkg::PkgScreenshotsItemAt(int32 index) const
{
    return fPkgScreenshots[index];
}


void
DumpExportPkg::_SetPkgVersions(const std::vector<DumpExportPkgVersionRef>& value)
{
    fHasValueBitmask |= kPkgVersionsBitmask;
    fPkgVersions = value;
}


void
DumpExportPkg::_UnsetPkgVersions()
{
    fHasValueBitmask &= ~kPkgVersionsBitmask;
    fPkgVersions = std::vector<DumpExportPkgVersionRef>();
}


bool
DumpExportPkg::IsSetPkgVersions() const
{
    return 0 != (fHasValueBitmask & kPkgVersionsBitmask);
}


status_t
DumpExportPkg::IsValidPkgVersions() const
{
    return IsValidPkgVersions(NULL);
}


status_t
DumpExportPkg::IsValidPkgVersions(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


void
DumpExportPkg::_AddToPkgVersions(const DumpExportPkgVersionRef& value)
{
    if (!value.IsSet()) {
        debugger("attempt to inset an unset object into an array field [fPkgVersions] of [DumpExportPkg]");
        return;
    }
    fHasValueBitmask |= kPkgVersionsBitmask;
    fPkgVersions.push_back(value);
}


const std::vector<DumpExportPkgVersionRef>
DumpExportPkg::PkgVersions() const
{
    return fPkgVersions;
}


int32
DumpExportPkg::CountPkgVersions() const
{
    return fPkgVersions.size();
}


const DumpExportPkgVersionRef&
DumpExportPkg::PkgVersionsItemAt(int32 index) const
{
    return fPkgVersions[index];
}


void
DumpExportPkg::_SetProminenceOrdering(int64 value)
{
    fHasValueBitmask |= kProminenceOrderingBitmask;
    fProminenceOrdering = value;
}


void
DumpExportPkg::_UnsetProminenceOrdering()
{
    fHasValueBitmask &= ~kProminenceOrderingBitmask;
    fProminenceOrdering = 0;
}


bool
DumpExportPkg::IsSetProminenceOrdering() const
{
    return 0 != (fHasValueBitmask & kProminenceOrderingBitmask);
}


status_t
DumpExportPkg::IsValidProminenceOrdering() const
{
    return IsValidProminenceOrdering(NULL);
}


status_t
DumpExportPkg::IsValidProminenceOrdering(ValidationFailures* failures) const
{
    status_t result = B_OK;


    return result;
}


int64
DumpExportPkg::ProminenceOrdering() const
{
    return fProminenceOrdering;
}



status_t
DumpExportPkg::Archive(BMessage* into, bool deep) const
{
    BString arrayItemKey;
    status_t result = B_OK;

    if (result == B_OK && 0 != (fHasValueBitmask & kCreateTimestampBitmask))
        result = into->AddInt64("CreateTimestamp", fCreateTimestamp);

    if (result == B_OK && 0 != (fHasValueBitmask & kDerivedRatingBitmask))
        result = into->AddDouble("DerivedRating", fDerivedRating);

    if (result == B_OK && 0 != (fHasValueBitmask & kDerivedRatingSampleSizeBitmask))
        result = into->AddInt64("DerivedRatingSampleSize", fDerivedRatingSampleSize);

    if (result == B_OK && 0 != (fHasValueBitmask & kHasChangelogBitmask))
        result = into->AddBool("HasChangelog", fHasChangelog);

    if (result == B_OK && 0 != (fHasValueBitmask & kIsDesktopBitmask))
        result = into->AddBool("IsDesktop", fIsDesktop);

    if (result == B_OK && 0 != (fHasValueBitmask & kIsNativeDesktopBitmask))
        result = into->AddBool("IsNativeDesktop", fIsNativeDesktop);

    if (result == B_OK && 0 != (fHasValueBitmask & kModifyTimestampBitmask))
        result = into->AddInt64("ModifyTimestamp", fModifyTimestamp);

    if (result == B_OK && 0 != (fHasValueBitmask & kNameBitmask))
        result = into->AddString("Name", fName);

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

    if (deep && result == B_OK && 0 != (fHasValueBitmask & kPkgScreenshotsBitmask)) {
        for (int32 i = CountPkgScreenshots() - 1; result == B_OK && i >= 0; i--) {
            arrayItemKey.SetToFormat("%s_%" B_PRId32, "PkgScreenshots", i);
            BMessage arrayItemMessage;
            result = PkgScreenshotsItemAt(i)->Archive(&arrayItemMessage, deep);
            if (result == B_OK)
                result = into->AddMessage(arrayItemKey, &arrayItemMessage);
        }
        if (result == B_OK)
            result = into->AddBool("PkgScreenshots_isSet", true);
    }

    if (deep && result == B_OK && 0 != (fHasValueBitmask & kPkgVersionsBitmask)) {
        for (int32 i = CountPkgVersions() - 1; result == B_OK && i >= 0; i--) {
            arrayItemKey.SetToFormat("%s_%" B_PRId32, "PkgVersions", i);
            BMessage arrayItemMessage;
            result = PkgVersionsItemAt(i)->Archive(&arrayItemMessage, deep);
            if (result == B_OK)
                result = into->AddMessage(arrayItemKey, &arrayItemMessage);
        }
        if (result == B_OK)
            result = into->AddBool("PkgVersions_isSet", true);
    }

    if (result == B_OK && 0 != (fHasValueBitmask & kProminenceOrderingBitmask))
        result = into->AddInt64("ProminenceOrdering", fProminenceOrdering);

    return result;
}


DumpExportPkgBuilder::DumpExportPkgBuilder()
    :
    fHasValueBitmask(0),
    fSourceRef(),
    fCreateTimestamp(0),
    fDerivedRating(0.0),
    fDerivedRatingSampleSize(0),
    fHasChangelog(false),
    fIsDesktop(false),
    fIsNativeDesktop(false),
    fModifyTimestamp(0),
    fName(""),
    fPkgCategories(std::vector<DumpExportPkgCategoryRef>()),
    fPkgScreenshots(std::vector<DumpExportPkgScreenshotRef>()),
    fPkgVersions(std::vector<DumpExportPkgVersionRef>()),
    fProminenceOrdering(0)
{
}


DumpExportPkgBuilder::DumpExportPkgBuilder(const DumpExportPkgRef& source)
    :
    fHasValueBitmask(0),
    fSourceRef(source),
    fCreateTimestamp(0),
    fDerivedRating(0.0),
    fDerivedRatingSampleSize(0),
    fHasChangelog(false),
    fIsDesktop(false),
    fIsNativeDesktop(false),
    fModifyTimestamp(0),
    fName(""),
    fPkgCategories(std::vector<DumpExportPkgCategoryRef>()),
    fPkgScreenshots(std::vector<DumpExportPkgScreenshotRef>()),
    fPkgVersions(std::vector<DumpExportPkgVersionRef>()),
    fProminenceOrdering(0)
{
}


DumpExportPkgBuilder::~DumpExportPkgBuilder()
{
}


void
DumpExportPkgBuilder::_InitFromSource()
{
    if (fSourceRef.IsSet()) {
        _Init(fSourceRef.Get());
        fSourceRef.Unset();
    }
}


void
DumpExportPkgBuilder::_Init(const DumpExportPkg* source)
{
    if (source->IsSetCreateTimestamp()) {
        fHasValueBitmask |= DumpExportPkg::kCreateTimestampBitmask;
        fCreateTimestamp = source->CreateTimestamp();
    }
    if (source->IsSetDerivedRating()) {
        fHasValueBitmask |= DumpExportPkg::kDerivedRatingBitmask;
        fDerivedRating = source->DerivedRating();
    }
    if (source->IsSetDerivedRatingSampleSize()) {
        fHasValueBitmask |= DumpExportPkg::kDerivedRatingSampleSizeBitmask;
        fDerivedRatingSampleSize = source->DerivedRatingSampleSize();
    }
    if (source->IsSetHasChangelog()) {
        fHasValueBitmask |= DumpExportPkg::kHasChangelogBitmask;
        fHasChangelog = source->HasChangelog();
    }
    if (source->IsSetIsDesktop()) {
        fHasValueBitmask |= DumpExportPkg::kIsDesktopBitmask;
        fIsDesktop = source->IsDesktop();
    }
    if (source->IsSetIsNativeDesktop()) {
        fHasValueBitmask |= DumpExportPkg::kIsNativeDesktopBitmask;
        fIsNativeDesktop = source->IsNativeDesktop();
    }
    if (source->IsSetModifyTimestamp()) {
        fHasValueBitmask |= DumpExportPkg::kModifyTimestampBitmask;
        fModifyTimestamp = source->ModifyTimestamp();
    }
    if (source->IsSetName()) {
        fHasValueBitmask |= DumpExportPkg::kNameBitmask;
        fName = source->Name();
    }
    if (source->IsSetPkgCategories()) {
        fHasValueBitmask |= DumpExportPkg::kPkgCategoriesBitmask;
        fPkgCategories = source->PkgCategories();
    }
    if (source->IsSetPkgScreenshots()) {
        fHasValueBitmask |= DumpExportPkg::kPkgScreenshotsBitmask;
        fPkgScreenshots = source->PkgScreenshots();
    }
    if (source->IsSetPkgVersions()) {
        fHasValueBitmask |= DumpExportPkg::kPkgVersionsBitmask;
        fPkgVersions = source->PkgVersions();
    }
    if (source->IsSetProminenceOrdering()) {
        fHasValueBitmask |= DumpExportPkg::kProminenceOrderingBitmask;
        fProminenceOrdering = source->ProminenceOrdering();
    }

}




DumpExportPkgBuilder&
DumpExportPkgBuilder::WithCreateTimestamp(int64 value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetCreateTimestamp() || fSourceRef->CreateTimestamp() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkg::kCreateTimestampBitmask;
        fCreateTimestamp = value;
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithoutCreateTimestamp()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetCreateTimestamp()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkg::kCreateTimestampBitmask;
        fCreateTimestamp = 0;
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithDerivedRating(double value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetDerivedRating() || fSourceRef->DerivedRating() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkg::kDerivedRatingBitmask;
        fDerivedRating = value;
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithoutDerivedRating()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetDerivedRating()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkg::kDerivedRatingBitmask;
        fDerivedRating = 0.0;
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithDerivedRatingSampleSize(int64 value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetDerivedRatingSampleSize() || fSourceRef->DerivedRatingSampleSize() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkg::kDerivedRatingSampleSizeBitmask;
        fDerivedRatingSampleSize = value;
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithoutDerivedRatingSampleSize()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetDerivedRatingSampleSize()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkg::kDerivedRatingSampleSizeBitmask;
        fDerivedRatingSampleSize = 0;
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithHasChangelog(bool value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetHasChangelog() || fSourceRef->HasChangelog() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkg::kHasChangelogBitmask;
        fHasChangelog = value;
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithoutHasChangelog()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetHasChangelog()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkg::kHasChangelogBitmask;
        fHasChangelog = false;
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithIsDesktop(bool value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetIsDesktop() || fSourceRef->IsDesktop() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkg::kIsDesktopBitmask;
        fIsDesktop = value;
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithoutIsDesktop()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetIsDesktop()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkg::kIsDesktopBitmask;
        fIsDesktop = false;
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithIsNativeDesktop(bool value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetIsNativeDesktop() || fSourceRef->IsNativeDesktop() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkg::kIsNativeDesktopBitmask;
        fIsNativeDesktop = value;
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithoutIsNativeDesktop()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetIsNativeDesktop()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkg::kIsNativeDesktopBitmask;
        fIsNativeDesktop = false;
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithModifyTimestamp(int64 value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetModifyTimestamp() || fSourceRef->ModifyTimestamp() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkg::kModifyTimestampBitmask;
        fModifyTimestamp = value;
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithoutModifyTimestamp()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetModifyTimestamp()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkg::kModifyTimestampBitmask;
        fModifyTimestamp = 0;
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithName(BString value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetName() || fSourceRef->Name() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkg::kNameBitmask;
        fName = value;
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithoutName()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetName()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkg::kNameBitmask;
        fName = "";
    }
    return *this;
}
DumpExportPkgBuilder&
DumpExportPkgBuilder::AddToPkgCategories(DumpExportPkgCategoryRef value)
{
    if (!value.IsSet()) {
        debugger("value for [PkgCategories] in class [DumpExportPkgBuilder}}] is unset");
    } else {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkg::kPkgCategoriesBitmask;
        fPkgCategories.push_back(value);
    }

    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithPkgCategories(std::vector<DumpExportPkgCategoryRef> value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetPkgCategories() || fSourceRef->PkgCategories() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkg::kPkgCategoriesBitmask;
        fPkgCategories = value;
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithoutPkgCategories()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetPkgCategories()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkg::kPkgCategoriesBitmask;
        fPkgCategories = std::vector<DumpExportPkgCategoryRef>();
    }
    return *this;
}
DumpExportPkgBuilder&
DumpExportPkgBuilder::AddToPkgScreenshots(DumpExportPkgScreenshotRef value)
{
    if (!value.IsSet()) {
        debugger("value for [PkgScreenshots] in class [DumpExportPkgBuilder}}] is unset");
    } else {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkg::kPkgScreenshotsBitmask;
        fPkgScreenshots.push_back(value);
    }

    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithPkgScreenshots(std::vector<DumpExportPkgScreenshotRef> value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetPkgScreenshots() || fSourceRef->PkgScreenshots() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkg::kPkgScreenshotsBitmask;
        fPkgScreenshots = value;
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithoutPkgScreenshots()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetPkgScreenshots()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkg::kPkgScreenshotsBitmask;
        fPkgScreenshots = std::vector<DumpExportPkgScreenshotRef>();
    }
    return *this;
}
DumpExportPkgBuilder&
DumpExportPkgBuilder::AddToPkgVersions(DumpExportPkgVersionRef value)
{
    if (!value.IsSet()) {
        debugger("value for [PkgVersions] in class [DumpExportPkgBuilder}}] is unset");
    } else {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkg::kPkgVersionsBitmask;
        fPkgVersions.push_back(value);
    }

    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithPkgVersions(std::vector<DumpExportPkgVersionRef> value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetPkgVersions() || fSourceRef->PkgVersions() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkg::kPkgVersionsBitmask;
        fPkgVersions = value;
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithoutPkgVersions()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetPkgVersions()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkg::kPkgVersionsBitmask;
        fPkgVersions = std::vector<DumpExportPkgVersionRef>();
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithProminenceOrdering(int64 value)
{
    if (!fSourceRef.IsSet() || !fSourceRef->IsSetProminenceOrdering() || fSourceRef->ProminenceOrdering() != value) {
        _InitFromSource();
        fHasValueBitmask |= DumpExportPkg::kProminenceOrderingBitmask;
        fProminenceOrdering = value;
    }
    return *this;
}


DumpExportPkgBuilder&
DumpExportPkgBuilder::WithoutProminenceOrdering()
{
    if (!fSourceRef.IsSet() || fSourceRef->IsSetProminenceOrdering()) {
        _InitFromSource();
        fHasValueBitmask &= ~DumpExportPkg::kProminenceOrderingBitmask;
        fProminenceOrdering = 0;
    }
    return *this;
}


DumpExportPkgRef
DumpExportPkgBuilder::BuildRef()
{
    if (fSourceRef.IsSet())
        return fSourceRef;

    DumpExportPkg* result = new DumpExportPkg();

    if (0 != (fHasValueBitmask & DumpExportPkg::kCreateTimestampBitmask))
        result->_SetCreateTimestamp(fCreateTimestamp);
    if (0 != (fHasValueBitmask & DumpExportPkg::kDerivedRatingBitmask))
        result->_SetDerivedRating(fDerivedRating);
    if (0 != (fHasValueBitmask & DumpExportPkg::kDerivedRatingSampleSizeBitmask))
        result->_SetDerivedRatingSampleSize(fDerivedRatingSampleSize);
    if (0 != (fHasValueBitmask & DumpExportPkg::kHasChangelogBitmask))
        result->_SetHasChangelog(fHasChangelog);
    if (0 != (fHasValueBitmask & DumpExportPkg::kIsDesktopBitmask))
        result->_SetIsDesktop(fIsDesktop);
    if (0 != (fHasValueBitmask & DumpExportPkg::kIsNativeDesktopBitmask))
        result->_SetIsNativeDesktop(fIsNativeDesktop);
    if (0 != (fHasValueBitmask & DumpExportPkg::kModifyTimestampBitmask))
        result->_SetModifyTimestamp(fModifyTimestamp);
    if (0 != (fHasValueBitmask & DumpExportPkg::kNameBitmask))
        result->_SetName(fName);
    if (0 != (fHasValueBitmask & DumpExportPkg::kPkgCategoriesBitmask))
        result->_SetPkgCategories(fPkgCategories);
    if (0 != (fHasValueBitmask & DumpExportPkg::kPkgScreenshotsBitmask))
        result->_SetPkgScreenshots(fPkgScreenshots);
    if (0 != (fHasValueBitmask & DumpExportPkg::kPkgVersionsBitmask))
        result->_SetPkgVersions(fPkgVersions);
    if (0 != (fHasValueBitmask & DumpExportPkg::kProminenceOrderingBitmask))
        result->_SetProminenceOrdering(fProminenceOrdering);

    return DumpExportPkgRef(result, true);
}


/*! Sets the builder as if it had no values set. Even if it was initialized
    with an existing object, it will be reset with no values.
*/
DumpExportPkgBuilder&
DumpExportPkgBuilder::Clear()
{
    fHasValueBitmask = 0;
    fSourceRef.Unset();
    return *this;
}