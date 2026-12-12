/*
 * Generated Model Object for DumpExportRepositoryModel.h
 */

#ifndef GEN_JSON_SCHEMA_MODEL__DUMPEXPORTREPOSITORYMODEL_H
#define GEN_JSON_SCHEMA_MODEL__DUMPEXPORTREPOSITORYMODEL_H

#include <vector>

#include <Archivable.h>
#include <Referenceable.h>
#include <String.h>

#include "ValidationFailure.h"


class DumpExportRepositorySourceMirror : public BArchivable, public BReferenceable
{
friend class DumpExportRepositorySourceMirrorBuilder;

public:
    DumpExportRepositorySourceMirror();
    DumpExportRepositorySourceMirror(const BMessage* message);
    virtual ~DumpExportRepositorySourceMirror();

    bool operator==(const DumpExportRepositorySourceMirror& other) const;
    bool operator!=(const DumpExportRepositorySourceMirror& other) const;


    const BString& BaseUrl() const;


    bool IsSetBaseUrl() const;
    status_t IsValidBaseUrl(ValidationFailures* failures) const;
    status_t IsValidBaseUrl() const;

    const BString& CountryCode() const;


    bool IsSetCountryCode() const;
    status_t IsValidCountryCode(ValidationFailures* failures) const;
    status_t IsValidCountryCode() const;

    const BString& Description() const;


    bool IsSetDescription() const;
    status_t IsValidDescription(ValidationFailures* failures) const;
    status_t IsValidDescription() const;

    bool IsPrimary() const;


    bool IsSetIsPrimary() const;
    status_t IsValidIsPrimary(ValidationFailures* failures) const;
    status_t IsValidIsPrimary() const;


    status_t IsValid() const;
    status_t IsValid(ValidationFailures* failures) const;

    status_t Archive(BMessage* into, bool deep = true) const;

private:

    void _SetBaseUrl(const BString& value);

    void _UnsetBaseUrl();


    void _SetCountryCode(const BString& value);

    void _UnsetCountryCode();


    void _SetDescription(const BString& value);

    void _UnsetDescription();


    void _SetIsPrimary(bool value);

    void _UnsetIsPrimary();



public:
    static const uint16 kBaseUrlBitmask;
    static const uint16 kCountryCodeBitmask;
    static const uint16 kDescriptionBitmask;
    static const uint16 kIsPrimaryBitmask;

    static const char* kBaseUrlPropertyName;
    static const char* kCountryCodePropertyName;
    static const char* kDescriptionPropertyName;
    static const char* kIsPrimaryPropertyName;

private:
    uint16 fHasValueBitmask;
    BString fBaseUrl;
    BString fCountryCode;
    BString fDescription;
    bool fIsPrimary;

};


typedef BReference<DumpExportRepositorySourceMirror> DumpExportRepositorySourceMirrorRef;


class DumpExportRepositorySourceMirrorBuilder
{
public:
    DumpExportRepositorySourceMirrorBuilder();
    DumpExportRepositorySourceMirrorBuilder(const DumpExportRepositorySourceMirrorRef& source);
    DumpExportRepositorySourceMirrorBuilder(const DumpExportRepositorySourceMirror* source);
    virtual ~DumpExportRepositorySourceMirrorBuilder();

    DumpExportRepositorySourceMirrorBuilder& Clear();
    DumpExportRepositorySourceMirrorRef BuildRef();


    DumpExportRepositorySourceMirrorBuilder& WithBaseUrl(BString value);
    DumpExportRepositorySourceMirrorBuilder& WithoutBaseUrl();


    DumpExportRepositorySourceMirrorBuilder& WithCountryCode(BString value);
    DumpExportRepositorySourceMirrorBuilder& WithoutCountryCode();


    DumpExportRepositorySourceMirrorBuilder& WithDescription(BString value);
    DumpExportRepositorySourceMirrorBuilder& WithoutDescription();


    DumpExportRepositorySourceMirrorBuilder& WithIsPrimary(bool value);
    DumpExportRepositorySourceMirrorBuilder& WithoutIsPrimary();



private:
    void _InitFromSource();
    void _Init(const DumpExportRepositorySourceMirror* source);

private:
    uint16 fHasValueBitmask;
    DumpExportRepositorySourceMirrorRef fSourceRef;

    BString fBaseUrl;
    BString fCountryCode;
    BString fDescription;
    bool fIsPrimary;

};

#include "ValidationFailure.h"


class DumpExportRepositorySource : public BArchivable, public BReferenceable
{
friend class DumpExportRepositorySourceBuilder;

public:
    DumpExportRepositorySource();
    DumpExportRepositorySource(const BMessage* message);
    virtual ~DumpExportRepositorySource();

    bool operator==(const DumpExportRepositorySource& other) const;
    bool operator!=(const DumpExportRepositorySource& other) const;


    const BString& ArchitectureCode() const;


    bool IsSetArchitectureCode() const;
    status_t IsValidArchitectureCode(ValidationFailures* failures) const;
    status_t IsValidArchitectureCode() const;

    const BString& Code() const;


    bool IsSetCode() const;
    status_t IsValidCode(ValidationFailures* failures) const;
    status_t IsValidCode() const;

    const std::vector<BString> ExtraIdentifiers() const;
    int32 CountExtraIdentifiers() const;
    const BString& ExtraIdentifiersItemAt(int32 index) const;

    bool IsSetExtraIdentifiers() const;
    status_t IsValidExtraIdentifiers(ValidationFailures* failures) const;
    status_t IsValidExtraIdentifiers() const;

    const BString& Identifier() const;


    bool IsSetIdentifier() const;
    status_t IsValidIdentifier(ValidationFailures* failures) const;
    status_t IsValidIdentifier() const;

    const BString& RepoInfoUrl() const;


    bool IsSetRepoInfoUrl() const;
    status_t IsValidRepoInfoUrl(ValidationFailures* failures) const;
    status_t IsValidRepoInfoUrl() const;

    const std::vector<DumpExportRepositorySourceMirrorRef> RepositorySourceMirrors() const;
    int32 CountRepositorySourceMirrors() const;
    const DumpExportRepositorySourceMirrorRef& RepositorySourceMirrorsItemAt(int32 index) const;

    bool IsSetRepositorySourceMirrors() const;
    status_t IsValidRepositorySourceMirrors(ValidationFailures* failures) const;
    status_t IsValidRepositorySourceMirrors() const;


    status_t IsValid() const;
    status_t IsValid(ValidationFailures* failures) const;

    status_t Archive(BMessage* into, bool deep = true) const;

private:

    void _SetArchitectureCode(const BString& value);

    void _UnsetArchitectureCode();


    void _SetCode(const BString& value);

    void _UnsetCode();

   void _SetExtraIdentifiers(const std::vector<BString>& value);
    void _AddToExtraIdentifiers(const BString& value);
    void _UnsetExtraIdentifiers();


    void _SetIdentifier(const BString& value);

    void _UnsetIdentifier();


    void _SetRepoInfoUrl(const BString& value);

    void _UnsetRepoInfoUrl();

   void _SetRepositorySourceMirrors(const std::vector<DumpExportRepositorySourceMirrorRef>& value);
    void _AddToRepositorySourceMirrors(const DumpExportRepositorySourceMirrorRef& value);
    void _UnsetRepositorySourceMirrors();



public:
    static const uint16 kArchitectureCodeBitmask;
    static const uint16 kCodeBitmask;
    static const uint16 kExtraIdentifiersBitmask;
    static const uint16 kIdentifierBitmask;
    static const uint16 kRepoInfoUrlBitmask;
    static const uint16 kRepositorySourceMirrorsBitmask;

    static const char* kArchitectureCodePropertyName;
    static const char* kCodePropertyName;
    static const char* kExtraIdentifiersPropertyName;
    static const char* kIdentifierPropertyName;
    static const char* kRepoInfoUrlPropertyName;
    static const char* kRepositorySourceMirrorsPropertyName;

private:
    uint16 fHasValueBitmask;
    BString fArchitectureCode;
    BString fCode;
    std::vector<BString> fExtraIdentifiers;
    BString fIdentifier;
    BString fRepoInfoUrl;
    std::vector<DumpExportRepositorySourceMirrorRef> fRepositorySourceMirrors;

};


typedef BReference<DumpExportRepositorySource> DumpExportRepositorySourceRef;


class DumpExportRepositorySourceBuilder
{
public:
    DumpExportRepositorySourceBuilder();
    DumpExportRepositorySourceBuilder(const DumpExportRepositorySourceRef& source);
    DumpExportRepositorySourceBuilder(const DumpExportRepositorySource* source);
    virtual ~DumpExportRepositorySourceBuilder();

    DumpExportRepositorySourceBuilder& Clear();
    DumpExportRepositorySourceRef BuildRef();


    DumpExportRepositorySourceBuilder& WithArchitectureCode(BString value);
    DumpExportRepositorySourceBuilder& WithoutArchitectureCode();


    DumpExportRepositorySourceBuilder& WithCode(BString value);
    DumpExportRepositorySourceBuilder& WithoutCode();


    DumpExportRepositorySourceBuilder& WithExtraIdentifiers(std::vector<BString> value);
    DumpExportRepositorySourceBuilder& WithoutExtraIdentifiers();
    DumpExportRepositorySourceBuilder& AddToExtraIdentifiers(BString value);


    DumpExportRepositorySourceBuilder& WithIdentifier(BString value);
    DumpExportRepositorySourceBuilder& WithoutIdentifier();


    DumpExportRepositorySourceBuilder& WithRepoInfoUrl(BString value);
    DumpExportRepositorySourceBuilder& WithoutRepoInfoUrl();


    DumpExportRepositorySourceBuilder& WithRepositorySourceMirrors(std::vector<DumpExportRepositorySourceMirrorRef> value);
    DumpExportRepositorySourceBuilder& WithoutRepositorySourceMirrors();
    DumpExportRepositorySourceBuilder& AddToRepositorySourceMirrors(DumpExportRepositorySourceMirrorRef value);



private:
    void _InitFromSource();
    void _Init(const DumpExportRepositorySource* source);

private:
    uint16 fHasValueBitmask;
    DumpExportRepositorySourceRef fSourceRef;

    BString fArchitectureCode;
    BString fCode;
    std::vector<BString> fExtraIdentifiers;
    BString fIdentifier;
    BString fRepoInfoUrl;
    std::vector<DumpExportRepositorySourceMirrorRef> fRepositorySourceMirrors;

};

#include "ValidationFailure.h"


class DumpExportRepository : public BArchivable, public BReferenceable
{
friend class DumpExportRepositoryBuilder;

public:
    DumpExportRepository();
    DumpExportRepository(const BMessage* message);
    virtual ~DumpExportRepository();

    bool operator==(const DumpExportRepository& other) const;
    bool operator!=(const DumpExportRepository& other) const;


    const BString& Code() const;


    bool IsSetCode() const;
    status_t IsValidCode(ValidationFailures* failures) const;
    status_t IsValidCode() const;

    const BString& Description() const;


    bool IsSetDescription() const;
    status_t IsValidDescription(ValidationFailures* failures) const;
    status_t IsValidDescription() const;

    const BString& InformationUrl() const;


    bool IsSetInformationUrl() const;
    status_t IsValidInformationUrl(ValidationFailures* failures) const;
    status_t IsValidInformationUrl() const;

    const BString& Name() const;


    bool IsSetName() const;
    status_t IsValidName(ValidationFailures* failures) const;
    status_t IsValidName() const;

    const std::vector<DumpExportRepositorySourceRef> RepositorySources() const;
    int32 CountRepositorySources() const;
    const DumpExportRepositorySourceRef& RepositorySourcesItemAt(int32 index) const;

    bool IsSetRepositorySources() const;
    status_t IsValidRepositorySources(ValidationFailures* failures) const;
    status_t IsValidRepositorySources() const;


    status_t IsValid() const;
    status_t IsValid(ValidationFailures* failures) const;

    status_t Archive(BMessage* into, bool deep = true) const;

private:

    void _SetCode(const BString& value);

    void _UnsetCode();


    void _SetDescription(const BString& value);

    void _UnsetDescription();


    void _SetInformationUrl(const BString& value);

    void _UnsetInformationUrl();


    void _SetName(const BString& value);

    void _UnsetName();

   void _SetRepositorySources(const std::vector<DumpExportRepositorySourceRef>& value);
    void _AddToRepositorySources(const DumpExportRepositorySourceRef& value);
    void _UnsetRepositorySources();



public:
    static const uint16 kCodeBitmask;
    static const uint16 kDescriptionBitmask;
    static const uint16 kInformationUrlBitmask;
    static const uint16 kNameBitmask;
    static const uint16 kRepositorySourcesBitmask;

    static const char* kCodePropertyName;
    static const char* kDescriptionPropertyName;
    static const char* kInformationUrlPropertyName;
    static const char* kNamePropertyName;
    static const char* kRepositorySourcesPropertyName;

private:
    uint16 fHasValueBitmask;
    BString fCode;
    BString fDescription;
    BString fInformationUrl;
    BString fName;
    std::vector<DumpExportRepositorySourceRef> fRepositorySources;

};


typedef BReference<DumpExportRepository> DumpExportRepositoryRef;


class DumpExportRepositoryBuilder
{
public:
    DumpExportRepositoryBuilder();
    DumpExportRepositoryBuilder(const DumpExportRepositoryRef& source);
    DumpExportRepositoryBuilder(const DumpExportRepository* source);
    virtual ~DumpExportRepositoryBuilder();

    DumpExportRepositoryBuilder& Clear();
    DumpExportRepositoryRef BuildRef();


    DumpExportRepositoryBuilder& WithCode(BString value);
    DumpExportRepositoryBuilder& WithoutCode();


    DumpExportRepositoryBuilder& WithDescription(BString value);
    DumpExportRepositoryBuilder& WithoutDescription();


    DumpExportRepositoryBuilder& WithInformationUrl(BString value);
    DumpExportRepositoryBuilder& WithoutInformationUrl();


    DumpExportRepositoryBuilder& WithName(BString value);
    DumpExportRepositoryBuilder& WithoutName();


    DumpExportRepositoryBuilder& WithRepositorySources(std::vector<DumpExportRepositorySourceRef> value);
    DumpExportRepositoryBuilder& WithoutRepositorySources();
    DumpExportRepositoryBuilder& AddToRepositorySources(DumpExportRepositorySourceRef value);



private:
    void _InitFromSource();
    void _Init(const DumpExportRepository* source);

private:
    uint16 fHasValueBitmask;
    DumpExportRepositoryRef fSourceRef;

    BString fCode;
    BString fDescription;
    BString fInformationUrl;
    BString fName;
    std::vector<DumpExportRepositorySourceRef> fRepositorySources;

};

#endif // GEN_JSON_SCHEMA_MODEL__DUMPEXPORTREPOSITORYMODEL_H