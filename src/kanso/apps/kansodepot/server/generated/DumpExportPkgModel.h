/*
 * Generated Model Object for DumpExportPkgModel.h
 */

#ifndef GEN_JSON_SCHEMA_MODEL__DUMPEXPORTPKGMODEL_H
#define GEN_JSON_SCHEMA_MODEL__DUMPEXPORTPKGMODEL_H

#include <vector>

#include <Archivable.h>
#include <Referenceable.h>
#include <String.h>

#include "ValidationFailure.h"


class DumpExportPkgCategory : public BArchivable, public BReferenceable
{
friend class DumpExportPkgCategoryBuilder;

public:
    DumpExportPkgCategory();
    DumpExportPkgCategory(const BMessage* message);
    virtual ~DumpExportPkgCategory();

    bool operator==(const DumpExportPkgCategory& other) const;
    bool operator!=(const DumpExportPkgCategory& other) const;


    const BString& Code() const;


    bool IsSetCode() const;
    status_t IsValidCode(ValidationFailures* failures) const;
    status_t IsValidCode() const;


    status_t IsValid() const;
    status_t IsValid(ValidationFailures* failures) const;

    status_t Archive(BMessage* into, bool deep = true) const;

private:

    void _SetCode(const BString& value);

    void _UnsetCode();



public:
    static const uint16 kCodeBitmask;

    static const char* kCodePropertyName;

private:
    uint16 fHasValueBitmask;
    BString fCode;

};


typedef BReference<DumpExportPkgCategory> DumpExportPkgCategoryRef;


class DumpExportPkgCategoryBuilder
{
public:
    DumpExportPkgCategoryBuilder();
    DumpExportPkgCategoryBuilder(const DumpExportPkgCategoryRef& source);
    DumpExportPkgCategoryBuilder(const DumpExportPkgCategory* source);
    virtual ~DumpExportPkgCategoryBuilder();

    DumpExportPkgCategoryBuilder& Clear();
    DumpExportPkgCategoryRef BuildRef();


    DumpExportPkgCategoryBuilder& WithCode(BString value);
    DumpExportPkgCategoryBuilder& WithoutCode();



private:
    void _InitFromSource();
    void _Init(const DumpExportPkgCategory* source);

private:
    uint16 fHasValueBitmask;
    DumpExportPkgCategoryRef fSourceRef;

    BString fCode;

};

#include "ValidationFailure.h"


class DumpExportPkgScreenshot : public BArchivable, public BReferenceable
{
friend class DumpExportPkgScreenshotBuilder;

public:
    DumpExportPkgScreenshot();
    DumpExportPkgScreenshot(const BMessage* message);
    virtual ~DumpExportPkgScreenshot();

    bool operator==(const DumpExportPkgScreenshot& other) const;
    bool operator!=(const DumpExportPkgScreenshot& other) const;


    const BString& Code() const;


    bool IsSetCode() const;
    status_t IsValidCode(ValidationFailures* failures) const;
    status_t IsValidCode() const;

    int64 Height() const;


    bool IsSetHeight() const;
    status_t IsValidHeight(ValidationFailures* failures) const;
    status_t IsValidHeight() const;

    int64 Length() const;


    bool IsSetLength() const;
    status_t IsValidLength(ValidationFailures* failures) const;
    status_t IsValidLength() const;

    int64 Ordering() const;


    bool IsSetOrdering() const;
    status_t IsValidOrdering(ValidationFailures* failures) const;
    status_t IsValidOrdering() const;

    int64 Width() const;


    bool IsSetWidth() const;
    status_t IsValidWidth(ValidationFailures* failures) const;
    status_t IsValidWidth() const;


    status_t IsValid() const;
    status_t IsValid(ValidationFailures* failures) const;

    status_t Archive(BMessage* into, bool deep = true) const;

private:

    void _SetCode(const BString& value);

    void _UnsetCode();


    void _SetHeight(int64 value);

    void _UnsetHeight();


    void _SetLength(int64 value);

    void _UnsetLength();


    void _SetOrdering(int64 value);

    void _UnsetOrdering();


    void _SetWidth(int64 value);

    void _UnsetWidth();



public:
    static const uint16 kCodeBitmask;
    static const uint16 kHeightBitmask;
    static const uint16 kLengthBitmask;
    static const uint16 kOrderingBitmask;
    static const uint16 kWidthBitmask;

    static const char* kCodePropertyName;
    static const char* kHeightPropertyName;
    static const char* kLengthPropertyName;
    static const char* kOrderingPropertyName;
    static const char* kWidthPropertyName;

private:
    uint16 fHasValueBitmask;
    BString fCode;
    int64 fHeight;
    int64 fLength;
    int64 fOrdering;
    int64 fWidth;

};


typedef BReference<DumpExportPkgScreenshot> DumpExportPkgScreenshotRef;


class DumpExportPkgScreenshotBuilder
{
public:
    DumpExportPkgScreenshotBuilder();
    DumpExportPkgScreenshotBuilder(const DumpExportPkgScreenshotRef& source);
    DumpExportPkgScreenshotBuilder(const DumpExportPkgScreenshot* source);
    virtual ~DumpExportPkgScreenshotBuilder();

    DumpExportPkgScreenshotBuilder& Clear();
    DumpExportPkgScreenshotRef BuildRef();


    DumpExportPkgScreenshotBuilder& WithCode(BString value);
    DumpExportPkgScreenshotBuilder& WithoutCode();


    DumpExportPkgScreenshotBuilder& WithHeight(int64 value);
    DumpExportPkgScreenshotBuilder& WithoutHeight();


    DumpExportPkgScreenshotBuilder& WithLength(int64 value);
    DumpExportPkgScreenshotBuilder& WithoutLength();


    DumpExportPkgScreenshotBuilder& WithOrdering(int64 value);
    DumpExportPkgScreenshotBuilder& WithoutOrdering();


    DumpExportPkgScreenshotBuilder& WithWidth(int64 value);
    DumpExportPkgScreenshotBuilder& WithoutWidth();



private:
    void _InitFromSource();
    void _Init(const DumpExportPkgScreenshot* source);

private:
    uint16 fHasValueBitmask;
    DumpExportPkgScreenshotRef fSourceRef;

    BString fCode;
    int64 fHeight;
    int64 fLength;
    int64 fOrdering;
    int64 fWidth;

};

#include "ValidationFailure.h"


class DumpExportPkgVersion : public BArchivable, public BReferenceable
{
friend class DumpExportPkgVersionBuilder;

public:
    DumpExportPkgVersion();
    DumpExportPkgVersion(const BMessage* message);
    virtual ~DumpExportPkgVersion();

    bool operator==(const DumpExportPkgVersion& other) const;
    bool operator!=(const DumpExportPkgVersion& other) const;


    const BString& ArchitectureCode() const;


    bool IsSetArchitectureCode() const;
    status_t IsValidArchitectureCode(ValidationFailures* failures) const;
    status_t IsValidArchitectureCode() const;

    int64 CreateTimestamp() const;


    bool IsSetCreateTimestamp() const;
    status_t IsValidCreateTimestamp(ValidationFailures* failures) const;
    status_t IsValidCreateTimestamp() const;

    const BString& Description() const;


    bool IsSetDescription() const;
    status_t IsValidDescription(ValidationFailures* failures) const;
    status_t IsValidDescription() const;

    const BString& Major() const;


    bool IsSetMajor() const;
    status_t IsValidMajor(ValidationFailures* failures) const;
    status_t IsValidMajor() const;

    const BString& Micro() const;


    bool IsSetMicro() const;
    status_t IsValidMicro(ValidationFailures* failures) const;
    status_t IsValidMicro() const;

    const BString& Minor() const;


    bool IsSetMinor() const;
    status_t IsValidMinor(ValidationFailures* failures) const;
    status_t IsValidMinor() const;

    int64 ModifyTimestamp() const;


    bool IsSetModifyTimestamp() const;
    status_t IsValidModifyTimestamp(ValidationFailures* failures) const;
    status_t IsValidModifyTimestamp() const;

    int64 PayloadLength() const;


    bool IsSetPayloadLength() const;
    status_t IsValidPayloadLength(ValidationFailures* failures) const;
    status_t IsValidPayloadLength() const;

    const BString& PreRelease() const;


    bool IsSetPreRelease() const;
    status_t IsValidPreRelease(ValidationFailures* failures) const;
    status_t IsValidPreRelease() const;

    int64 Revision() const;


    bool IsSetRevision() const;
    status_t IsValidRevision(ValidationFailures* failures) const;
    status_t IsValidRevision() const;

    const BString& Summary() const;


    bool IsSetSummary() const;
    status_t IsValidSummary(ValidationFailures* failures) const;
    status_t IsValidSummary() const;

    const BString& Title() const;


    bool IsSetTitle() const;
    status_t IsValidTitle(ValidationFailures* failures) const;
    status_t IsValidTitle() const;


    status_t IsValid() const;
    status_t IsValid(ValidationFailures* failures) const;

    status_t Archive(BMessage* into, bool deep = true) const;

private:

    void _SetArchitectureCode(const BString& value);

    void _UnsetArchitectureCode();


    void _SetCreateTimestamp(int64 value);

    void _UnsetCreateTimestamp();


    void _SetDescription(const BString& value);

    void _UnsetDescription();


    void _SetMajor(const BString& value);

    void _UnsetMajor();


    void _SetMicro(const BString& value);

    void _UnsetMicro();


    void _SetMinor(const BString& value);

    void _UnsetMinor();


    void _SetModifyTimestamp(int64 value);

    void _UnsetModifyTimestamp();


    void _SetPayloadLength(int64 value);

    void _UnsetPayloadLength();


    void _SetPreRelease(const BString& value);

    void _UnsetPreRelease();


    void _SetRevision(int64 value);

    void _UnsetRevision();


    void _SetSummary(const BString& value);

    void _UnsetSummary();


    void _SetTitle(const BString& value);

    void _UnsetTitle();



public:
    static const uint16 kArchitectureCodeBitmask;
    static const uint16 kCreateTimestampBitmask;
    static const uint16 kDescriptionBitmask;
    static const uint16 kMajorBitmask;
    static const uint16 kMicroBitmask;
    static const uint16 kMinorBitmask;
    static const uint16 kModifyTimestampBitmask;
    static const uint16 kPayloadLengthBitmask;
    static const uint16 kPreReleaseBitmask;
    static const uint16 kRevisionBitmask;
    static const uint16 kSummaryBitmask;
    static const uint16 kTitleBitmask;

    static const char* kArchitectureCodePropertyName;
    static const char* kCreateTimestampPropertyName;
    static const char* kDescriptionPropertyName;
    static const char* kMajorPropertyName;
    static const char* kMicroPropertyName;
    static const char* kMinorPropertyName;
    static const char* kModifyTimestampPropertyName;
    static const char* kPayloadLengthPropertyName;
    static const char* kPreReleasePropertyName;
    static const char* kRevisionPropertyName;
    static const char* kSummaryPropertyName;
    static const char* kTitlePropertyName;

private:
    uint16 fHasValueBitmask;
    BString fArchitectureCode;
    int64 fCreateTimestamp;
    BString fDescription;
    BString fMajor;
    BString fMicro;
    BString fMinor;
    int64 fModifyTimestamp;
    int64 fPayloadLength;
    BString fPreRelease;
    int64 fRevision;
    BString fSummary;
    BString fTitle;

};


typedef BReference<DumpExportPkgVersion> DumpExportPkgVersionRef;


class DumpExportPkgVersionBuilder
{
public:
    DumpExportPkgVersionBuilder();
    DumpExportPkgVersionBuilder(const DumpExportPkgVersionRef& source);
    DumpExportPkgVersionBuilder(const DumpExportPkgVersion* source);
    virtual ~DumpExportPkgVersionBuilder();

    DumpExportPkgVersionBuilder& Clear();
    DumpExportPkgVersionRef BuildRef();


    DumpExportPkgVersionBuilder& WithArchitectureCode(BString value);
    DumpExportPkgVersionBuilder& WithoutArchitectureCode();


    DumpExportPkgVersionBuilder& WithCreateTimestamp(int64 value);
    DumpExportPkgVersionBuilder& WithoutCreateTimestamp();


    DumpExportPkgVersionBuilder& WithDescription(BString value);
    DumpExportPkgVersionBuilder& WithoutDescription();


    DumpExportPkgVersionBuilder& WithMajor(BString value);
    DumpExportPkgVersionBuilder& WithoutMajor();


    DumpExportPkgVersionBuilder& WithMicro(BString value);
    DumpExportPkgVersionBuilder& WithoutMicro();


    DumpExportPkgVersionBuilder& WithMinor(BString value);
    DumpExportPkgVersionBuilder& WithoutMinor();


    DumpExportPkgVersionBuilder& WithModifyTimestamp(int64 value);
    DumpExportPkgVersionBuilder& WithoutModifyTimestamp();


    DumpExportPkgVersionBuilder& WithPayloadLength(int64 value);
    DumpExportPkgVersionBuilder& WithoutPayloadLength();


    DumpExportPkgVersionBuilder& WithPreRelease(BString value);
    DumpExportPkgVersionBuilder& WithoutPreRelease();


    DumpExportPkgVersionBuilder& WithRevision(int64 value);
    DumpExportPkgVersionBuilder& WithoutRevision();


    DumpExportPkgVersionBuilder& WithSummary(BString value);
    DumpExportPkgVersionBuilder& WithoutSummary();


    DumpExportPkgVersionBuilder& WithTitle(BString value);
    DumpExportPkgVersionBuilder& WithoutTitle();



private:
    void _InitFromSource();
    void _Init(const DumpExportPkgVersion* source);

private:
    uint16 fHasValueBitmask;
    DumpExportPkgVersionRef fSourceRef;

    BString fArchitectureCode;
    int64 fCreateTimestamp;
    BString fDescription;
    BString fMajor;
    BString fMicro;
    BString fMinor;
    int64 fModifyTimestamp;
    int64 fPayloadLength;
    BString fPreRelease;
    int64 fRevision;
    BString fSummary;
    BString fTitle;

};

#include "ValidationFailure.h"


class DumpExportPkg : public BArchivable, public BReferenceable
{
friend class DumpExportPkgBuilder;

public:
    DumpExportPkg();
    DumpExportPkg(const BMessage* message);
    virtual ~DumpExportPkg();

    bool operator==(const DumpExportPkg& other) const;
    bool operator!=(const DumpExportPkg& other) const;


    int64 CreateTimestamp() const;


    bool IsSetCreateTimestamp() const;
    status_t IsValidCreateTimestamp(ValidationFailures* failures) const;
    status_t IsValidCreateTimestamp() const;

    double DerivedRating() const;


    bool IsSetDerivedRating() const;
    status_t IsValidDerivedRating(ValidationFailures* failures) const;
    status_t IsValidDerivedRating() const;

    int64 DerivedRatingSampleSize() const;


    bool IsSetDerivedRatingSampleSize() const;
    status_t IsValidDerivedRatingSampleSize(ValidationFailures* failures) const;
    status_t IsValidDerivedRatingSampleSize() const;

    bool HasChangelog() const;


    bool IsSetHasChangelog() const;
    status_t IsValidHasChangelog(ValidationFailures* failures) const;
    status_t IsValidHasChangelog() const;

    bool IsDesktop() const;


    bool IsSetIsDesktop() const;
    status_t IsValidIsDesktop(ValidationFailures* failures) const;
    status_t IsValidIsDesktop() const;

    bool IsNativeDesktop() const;


    bool IsSetIsNativeDesktop() const;
    status_t IsValidIsNativeDesktop(ValidationFailures* failures) const;
    status_t IsValidIsNativeDesktop() const;

    int64 ModifyTimestamp() const;


    bool IsSetModifyTimestamp() const;
    status_t IsValidModifyTimestamp(ValidationFailures* failures) const;
    status_t IsValidModifyTimestamp() const;

    const BString& Name() const;


    bool IsSetName() const;
    status_t IsValidName(ValidationFailures* failures) const;
    status_t IsValidName() const;

    const std::vector<DumpExportPkgCategoryRef> PkgCategories() const;
    int32 CountPkgCategories() const;
    const DumpExportPkgCategoryRef& PkgCategoriesItemAt(int32 index) const;

    bool IsSetPkgCategories() const;
    status_t IsValidPkgCategories(ValidationFailures* failures) const;
    status_t IsValidPkgCategories() const;

    const std::vector<DumpExportPkgScreenshotRef> PkgScreenshots() const;
    int32 CountPkgScreenshots() const;
    const DumpExportPkgScreenshotRef& PkgScreenshotsItemAt(int32 index) const;

    bool IsSetPkgScreenshots() const;
    status_t IsValidPkgScreenshots(ValidationFailures* failures) const;
    status_t IsValidPkgScreenshots() const;

    const std::vector<DumpExportPkgVersionRef> PkgVersions() const;
    int32 CountPkgVersions() const;
    const DumpExportPkgVersionRef& PkgVersionsItemAt(int32 index) const;

    bool IsSetPkgVersions() const;
    status_t IsValidPkgVersions(ValidationFailures* failures) const;
    status_t IsValidPkgVersions() const;

    int64 ProminenceOrdering() const;


    bool IsSetProminenceOrdering() const;
    status_t IsValidProminenceOrdering(ValidationFailures* failures) const;
    status_t IsValidProminenceOrdering() const;


    status_t IsValid() const;
    status_t IsValid(ValidationFailures* failures) const;

    status_t Archive(BMessage* into, bool deep = true) const;

private:

    void _SetCreateTimestamp(int64 value);

    void _UnsetCreateTimestamp();


    void _SetDerivedRating(double value);

    void _UnsetDerivedRating();


    void _SetDerivedRatingSampleSize(int64 value);

    void _UnsetDerivedRatingSampleSize();


    void _SetHasChangelog(bool value);

    void _UnsetHasChangelog();


    void _SetIsDesktop(bool value);

    void _UnsetIsDesktop();


    void _SetIsNativeDesktop(bool value);

    void _UnsetIsNativeDesktop();


    void _SetModifyTimestamp(int64 value);

    void _UnsetModifyTimestamp();


    void _SetName(const BString& value);

    void _UnsetName();

   void _SetPkgCategories(const std::vector<DumpExportPkgCategoryRef>& value);
    void _AddToPkgCategories(const DumpExportPkgCategoryRef& value);
    void _UnsetPkgCategories();

   void _SetPkgScreenshots(const std::vector<DumpExportPkgScreenshotRef>& value);
    void _AddToPkgScreenshots(const DumpExportPkgScreenshotRef& value);
    void _UnsetPkgScreenshots();

   void _SetPkgVersions(const std::vector<DumpExportPkgVersionRef>& value);
    void _AddToPkgVersions(const DumpExportPkgVersionRef& value);
    void _UnsetPkgVersions();


    void _SetProminenceOrdering(int64 value);

    void _UnsetProminenceOrdering();



public:
    static const uint16 kCreateTimestampBitmask;
    static const uint16 kDerivedRatingBitmask;
    static const uint16 kDerivedRatingSampleSizeBitmask;
    static const uint16 kHasChangelogBitmask;
    static const uint16 kIsDesktopBitmask;
    static const uint16 kIsNativeDesktopBitmask;
    static const uint16 kModifyTimestampBitmask;
    static const uint16 kNameBitmask;
    static const uint16 kPkgCategoriesBitmask;
    static const uint16 kPkgScreenshotsBitmask;
    static const uint16 kPkgVersionsBitmask;
    static const uint16 kProminenceOrderingBitmask;

    static const char* kCreateTimestampPropertyName;
    static const char* kDerivedRatingPropertyName;
    static const char* kDerivedRatingSampleSizePropertyName;
    static const char* kHasChangelogPropertyName;
    static const char* kIsDesktopPropertyName;
    static const char* kIsNativeDesktopPropertyName;
    static const char* kModifyTimestampPropertyName;
    static const char* kNamePropertyName;
    static const char* kPkgCategoriesPropertyName;
    static const char* kPkgScreenshotsPropertyName;
    static const char* kPkgVersionsPropertyName;
    static const char* kProminenceOrderingPropertyName;

private:
    uint16 fHasValueBitmask;
    int64 fCreateTimestamp;
    double fDerivedRating;
    int64 fDerivedRatingSampleSize;
    bool fHasChangelog;
    bool fIsDesktop;
    bool fIsNativeDesktop;
    int64 fModifyTimestamp;
    BString fName;
    std::vector<DumpExportPkgCategoryRef> fPkgCategories;
    std::vector<DumpExportPkgScreenshotRef> fPkgScreenshots;
    std::vector<DumpExportPkgVersionRef> fPkgVersions;
    int64 fProminenceOrdering;

};


typedef BReference<DumpExportPkg> DumpExportPkgRef;


class DumpExportPkgBuilder
{
public:
    DumpExportPkgBuilder();
    DumpExportPkgBuilder(const DumpExportPkgRef& source);
    DumpExportPkgBuilder(const DumpExportPkg* source);
    virtual ~DumpExportPkgBuilder();

    DumpExportPkgBuilder& Clear();
    DumpExportPkgRef BuildRef();


    DumpExportPkgBuilder& WithCreateTimestamp(int64 value);
    DumpExportPkgBuilder& WithoutCreateTimestamp();


    DumpExportPkgBuilder& WithDerivedRating(double value);
    DumpExportPkgBuilder& WithoutDerivedRating();


    DumpExportPkgBuilder& WithDerivedRatingSampleSize(int64 value);
    DumpExportPkgBuilder& WithoutDerivedRatingSampleSize();


    DumpExportPkgBuilder& WithHasChangelog(bool value);
    DumpExportPkgBuilder& WithoutHasChangelog();


    DumpExportPkgBuilder& WithIsDesktop(bool value);
    DumpExportPkgBuilder& WithoutIsDesktop();


    DumpExportPkgBuilder& WithIsNativeDesktop(bool value);
    DumpExportPkgBuilder& WithoutIsNativeDesktop();


    DumpExportPkgBuilder& WithModifyTimestamp(int64 value);
    DumpExportPkgBuilder& WithoutModifyTimestamp();


    DumpExportPkgBuilder& WithName(BString value);
    DumpExportPkgBuilder& WithoutName();


    DumpExportPkgBuilder& WithPkgCategories(std::vector<DumpExportPkgCategoryRef> value);
    DumpExportPkgBuilder& WithoutPkgCategories();
    DumpExportPkgBuilder& AddToPkgCategories(DumpExportPkgCategoryRef value);


    DumpExportPkgBuilder& WithPkgScreenshots(std::vector<DumpExportPkgScreenshotRef> value);
    DumpExportPkgBuilder& WithoutPkgScreenshots();
    DumpExportPkgBuilder& AddToPkgScreenshots(DumpExportPkgScreenshotRef value);


    DumpExportPkgBuilder& WithPkgVersions(std::vector<DumpExportPkgVersionRef> value);
    DumpExportPkgBuilder& WithoutPkgVersions();
    DumpExportPkgBuilder& AddToPkgVersions(DumpExportPkgVersionRef value);


    DumpExportPkgBuilder& WithProminenceOrdering(int64 value);
    DumpExportPkgBuilder& WithoutProminenceOrdering();



private:
    void _InitFromSource();
    void _Init(const DumpExportPkg* source);

private:
    uint16 fHasValueBitmask;
    DumpExportPkgRef fSourceRef;

    int64 fCreateTimestamp;
    double fDerivedRating;
    int64 fDerivedRatingSampleSize;
    bool fHasChangelog;
    bool fIsDesktop;
    bool fIsNativeDesktop;
    int64 fModifyTimestamp;
    BString fName;
    std::vector<DumpExportPkgCategoryRef> fPkgCategories;
    std::vector<DumpExportPkgScreenshotRef> fPkgScreenshots;
    std::vector<DumpExportPkgVersionRef> fPkgVersions;
    int64 fProminenceOrdering;

};

#endif // GEN_JSON_SCHEMA_MODEL__DUMPEXPORTPKGMODEL_H