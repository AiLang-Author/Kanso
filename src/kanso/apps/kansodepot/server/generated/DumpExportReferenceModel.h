/*
 * Generated Model Object for DumpExportReferenceModel.h
 */

#ifndef GEN_JSON_SCHEMA_MODEL__DUMPEXPORTREFERENCEMODEL_H
#define GEN_JSON_SCHEMA_MODEL__DUMPEXPORTREFERENCEMODEL_H

#include <vector>

#include <Archivable.h>
#include <Referenceable.h>
#include <String.h>

#include "ValidationFailure.h"


class DumpExportReferenceCountry : public BArchivable, public BReferenceable
{
friend class DumpExportReferenceCountryBuilder;

public:
    DumpExportReferenceCountry();
    DumpExportReferenceCountry(const BMessage* message);
    virtual ~DumpExportReferenceCountry();

    bool operator==(const DumpExportReferenceCountry& other) const;
    bool operator!=(const DumpExportReferenceCountry& other) const;


    const BString& Code() const;


    bool IsSetCode() const;
    status_t IsValidCode(ValidationFailures* failures) const;
    status_t IsValidCode() const;

    const BString& Name() const;


    bool IsSetName() const;
    status_t IsValidName(ValidationFailures* failures) const;
    status_t IsValidName() const;


    status_t IsValid() const;
    status_t IsValid(ValidationFailures* failures) const;

    status_t Archive(BMessage* into, bool deep = true) const;

private:

    void _SetCode(const BString& value);

    void _UnsetCode();


    void _SetName(const BString& value);

    void _UnsetName();



public:
    static const uint16 kCodeBitmask;
    static const uint16 kNameBitmask;

    static const char* kCodePropertyName;
    static const char* kNamePropertyName;

private:
    uint16 fHasValueBitmask;
    BString fCode;
    BString fName;

};


typedef BReference<DumpExportReferenceCountry> DumpExportReferenceCountryRef;


class DumpExportReferenceCountryBuilder
{
public:
    DumpExportReferenceCountryBuilder();
    DumpExportReferenceCountryBuilder(const DumpExportReferenceCountryRef& source);
    DumpExportReferenceCountryBuilder(const DumpExportReferenceCountry* source);
    virtual ~DumpExportReferenceCountryBuilder();

    DumpExportReferenceCountryBuilder& Clear();
    DumpExportReferenceCountryRef BuildRef();


    DumpExportReferenceCountryBuilder& WithCode(BString value);
    DumpExportReferenceCountryBuilder& WithoutCode();


    DumpExportReferenceCountryBuilder& WithName(BString value);
    DumpExportReferenceCountryBuilder& WithoutName();



private:
    void _InitFromSource();
    void _Init(const DumpExportReferenceCountry* source);

private:
    uint16 fHasValueBitmask;
    DumpExportReferenceCountryRef fSourceRef;

    BString fCode;
    BString fName;

};

#include "ValidationFailure.h"


class DumpExportReferenceNaturalLanguage : public BArchivable, public BReferenceable
{
friend class DumpExportReferenceNaturalLanguageBuilder;

public:
    DumpExportReferenceNaturalLanguage();
    DumpExportReferenceNaturalLanguage(const BMessage* message);
    virtual ~DumpExportReferenceNaturalLanguage();

    bool operator==(const DumpExportReferenceNaturalLanguage& other) const;
    bool operator!=(const DumpExportReferenceNaturalLanguage& other) const;


    const BString& Code() const;


    bool IsSetCode() const;
    status_t IsValidCode(ValidationFailures* failures) const;
    status_t IsValidCode() const;

    const BString& CountryCode() const;


    bool IsSetCountryCode() const;
    status_t IsValidCountryCode(ValidationFailures* failures) const;
    status_t IsValidCountryCode() const;

    bool HasData() const;


    bool IsSetHasData() const;
    status_t IsValidHasData(ValidationFailures* failures) const;
    status_t IsValidHasData() const;

    bool HasLocalizationMessages() const;


    bool IsSetHasLocalizationMessages() const;
    status_t IsValidHasLocalizationMessages(ValidationFailures* failures) const;
    status_t IsValidHasLocalizationMessages() const;

    bool IsPopular() const;


    bool IsSetIsPopular() const;
    status_t IsValidIsPopular(ValidationFailures* failures) const;
    status_t IsValidIsPopular() const;

    const BString& LanguageCode() const;


    bool IsSetLanguageCode() const;
    status_t IsValidLanguageCode(ValidationFailures* failures) const;
    status_t IsValidLanguageCode() const;

    const BString& Name() const;


    bool IsSetName() const;
    status_t IsValidName(ValidationFailures* failures) const;
    status_t IsValidName() const;

    const BString& ScriptCode() const;


    bool IsSetScriptCode() const;
    status_t IsValidScriptCode(ValidationFailures* failures) const;
    status_t IsValidScriptCode() const;


    status_t IsValid() const;
    status_t IsValid(ValidationFailures* failures) const;

    status_t Archive(BMessage* into, bool deep = true) const;

private:

    void _SetCode(const BString& value);

    void _UnsetCode();


    void _SetCountryCode(const BString& value);

    void _UnsetCountryCode();


    void _SetHasData(bool value);

    void _UnsetHasData();


    void _SetHasLocalizationMessages(bool value);

    void _UnsetHasLocalizationMessages();


    void _SetIsPopular(bool value);

    void _UnsetIsPopular();


    void _SetLanguageCode(const BString& value);

    void _UnsetLanguageCode();


    void _SetName(const BString& value);

    void _UnsetName();


    void _SetScriptCode(const BString& value);

    void _UnsetScriptCode();



public:
    static const uint16 kCodeBitmask;
    static const uint16 kCountryCodeBitmask;
    static const uint16 kHasDataBitmask;
    static const uint16 kHasLocalizationMessagesBitmask;
    static const uint16 kIsPopularBitmask;
    static const uint16 kLanguageCodeBitmask;
    static const uint16 kNameBitmask;
    static const uint16 kScriptCodeBitmask;

    static const char* kCodePropertyName;
    static const char* kCountryCodePropertyName;
    static const char* kHasDataPropertyName;
    static const char* kHasLocalizationMessagesPropertyName;
    static const char* kIsPopularPropertyName;
    static const char* kLanguageCodePropertyName;
    static const char* kNamePropertyName;
    static const char* kScriptCodePropertyName;

private:
    uint16 fHasValueBitmask;
    BString fCode;
    BString fCountryCode;
    bool fHasData;
    bool fHasLocalizationMessages;
    bool fIsPopular;
    BString fLanguageCode;
    BString fName;
    BString fScriptCode;

};


typedef BReference<DumpExportReferenceNaturalLanguage> DumpExportReferenceNaturalLanguageRef;


class DumpExportReferenceNaturalLanguageBuilder
{
public:
    DumpExportReferenceNaturalLanguageBuilder();
    DumpExportReferenceNaturalLanguageBuilder(const DumpExportReferenceNaturalLanguageRef& source);
    DumpExportReferenceNaturalLanguageBuilder(const DumpExportReferenceNaturalLanguage* source);
    virtual ~DumpExportReferenceNaturalLanguageBuilder();

    DumpExportReferenceNaturalLanguageBuilder& Clear();
    DumpExportReferenceNaturalLanguageRef BuildRef();


    DumpExportReferenceNaturalLanguageBuilder& WithCode(BString value);
    DumpExportReferenceNaturalLanguageBuilder& WithoutCode();


    DumpExportReferenceNaturalLanguageBuilder& WithCountryCode(BString value);
    DumpExportReferenceNaturalLanguageBuilder& WithoutCountryCode();


    DumpExportReferenceNaturalLanguageBuilder& WithHasData(bool value);
    DumpExportReferenceNaturalLanguageBuilder& WithoutHasData();


    DumpExportReferenceNaturalLanguageBuilder& WithHasLocalizationMessages(bool value);
    DumpExportReferenceNaturalLanguageBuilder& WithoutHasLocalizationMessages();


    DumpExportReferenceNaturalLanguageBuilder& WithIsPopular(bool value);
    DumpExportReferenceNaturalLanguageBuilder& WithoutIsPopular();


    DumpExportReferenceNaturalLanguageBuilder& WithLanguageCode(BString value);
    DumpExportReferenceNaturalLanguageBuilder& WithoutLanguageCode();


    DumpExportReferenceNaturalLanguageBuilder& WithName(BString value);
    DumpExportReferenceNaturalLanguageBuilder& WithoutName();


    DumpExportReferenceNaturalLanguageBuilder& WithScriptCode(BString value);
    DumpExportReferenceNaturalLanguageBuilder& WithoutScriptCode();



private:
    void _InitFromSource();
    void _Init(const DumpExportReferenceNaturalLanguage* source);

private:
    uint16 fHasValueBitmask;
    DumpExportReferenceNaturalLanguageRef fSourceRef;

    BString fCode;
    BString fCountryCode;
    bool fHasData;
    bool fHasLocalizationMessages;
    bool fIsPopular;
    BString fLanguageCode;
    BString fName;
    BString fScriptCode;

};

#include "ValidationFailure.h"


class DumpExportReferencePkgCategory : public BArchivable, public BReferenceable
{
friend class DumpExportReferencePkgCategoryBuilder;

public:
    DumpExportReferencePkgCategory();
    DumpExportReferencePkgCategory(const BMessage* message);
    virtual ~DumpExportReferencePkgCategory();

    bool operator==(const DumpExportReferencePkgCategory& other) const;
    bool operator!=(const DumpExportReferencePkgCategory& other) const;


    const BString& Code() const;


    bool IsSetCode() const;
    status_t IsValidCode(ValidationFailures* failures) const;
    status_t IsValidCode() const;

    const BString& Name() const;


    bool IsSetName() const;
    status_t IsValidName(ValidationFailures* failures) const;
    status_t IsValidName() const;


    status_t IsValid() const;
    status_t IsValid(ValidationFailures* failures) const;

    status_t Archive(BMessage* into, bool deep = true) const;

private:

    void _SetCode(const BString& value);

    void _UnsetCode();


    void _SetName(const BString& value);

    void _UnsetName();



public:
    static const uint16 kCodeBitmask;
    static const uint16 kNameBitmask;

    static const char* kCodePropertyName;
    static const char* kNamePropertyName;

private:
    uint16 fHasValueBitmask;
    BString fCode;
    BString fName;

};


typedef BReference<DumpExportReferencePkgCategory> DumpExportReferencePkgCategoryRef;


class DumpExportReferencePkgCategoryBuilder
{
public:
    DumpExportReferencePkgCategoryBuilder();
    DumpExportReferencePkgCategoryBuilder(const DumpExportReferencePkgCategoryRef& source);
    DumpExportReferencePkgCategoryBuilder(const DumpExportReferencePkgCategory* source);
    virtual ~DumpExportReferencePkgCategoryBuilder();

    DumpExportReferencePkgCategoryBuilder& Clear();
    DumpExportReferencePkgCategoryRef BuildRef();


    DumpExportReferencePkgCategoryBuilder& WithCode(BString value);
    DumpExportReferencePkgCategoryBuilder& WithoutCode();


    DumpExportReferencePkgCategoryBuilder& WithName(BString value);
    DumpExportReferencePkgCategoryBuilder& WithoutName();



private:
    void _InitFromSource();
    void _Init(const DumpExportReferencePkgCategory* source);

private:
    uint16 fHasValueBitmask;
    DumpExportReferencePkgCategoryRef fSourceRef;

    BString fCode;
    BString fName;

};

#include "ValidationFailure.h"


class DumpExportReferenceUserRatingStability : public BArchivable, public BReferenceable
{
friend class DumpExportReferenceUserRatingStabilityBuilder;

public:
    DumpExportReferenceUserRatingStability();
    DumpExportReferenceUserRatingStability(const BMessage* message);
    virtual ~DumpExportReferenceUserRatingStability();

    bool operator==(const DumpExportReferenceUserRatingStability& other) const;
    bool operator!=(const DumpExportReferenceUserRatingStability& other) const;


    const BString& Code() const;


    bool IsSetCode() const;
    status_t IsValidCode(ValidationFailures* failures) const;
    status_t IsValidCode() const;

    const BString& Name() const;


    bool IsSetName() const;
    status_t IsValidName(ValidationFailures* failures) const;
    status_t IsValidName() const;

    int64 Ordering() const;


    bool IsSetOrdering() const;
    status_t IsValidOrdering(ValidationFailures* failures) const;
    status_t IsValidOrdering() const;


    status_t IsValid() const;
    status_t IsValid(ValidationFailures* failures) const;

    status_t Archive(BMessage* into, bool deep = true) const;

private:

    void _SetCode(const BString& value);

    void _UnsetCode();


    void _SetName(const BString& value);

    void _UnsetName();


    void _SetOrdering(int64 value);

    void _UnsetOrdering();



public:
    static const uint16 kCodeBitmask;
    static const uint16 kNameBitmask;
    static const uint16 kOrderingBitmask;

    static const char* kCodePropertyName;
    static const char* kNamePropertyName;
    static const char* kOrderingPropertyName;

private:
    uint16 fHasValueBitmask;
    BString fCode;
    BString fName;
    int64 fOrdering;

};


typedef BReference<DumpExportReferenceUserRatingStability> DumpExportReferenceUserRatingStabilityRef;


class DumpExportReferenceUserRatingStabilityBuilder
{
public:
    DumpExportReferenceUserRatingStabilityBuilder();
    DumpExportReferenceUserRatingStabilityBuilder(const DumpExportReferenceUserRatingStabilityRef& source);
    DumpExportReferenceUserRatingStabilityBuilder(const DumpExportReferenceUserRatingStability* source);
    virtual ~DumpExportReferenceUserRatingStabilityBuilder();

    DumpExportReferenceUserRatingStabilityBuilder& Clear();
    DumpExportReferenceUserRatingStabilityRef BuildRef();


    DumpExportReferenceUserRatingStabilityBuilder& WithCode(BString value);
    DumpExportReferenceUserRatingStabilityBuilder& WithoutCode();


    DumpExportReferenceUserRatingStabilityBuilder& WithName(BString value);
    DumpExportReferenceUserRatingStabilityBuilder& WithoutName();


    DumpExportReferenceUserRatingStabilityBuilder& WithOrdering(int64 value);
    DumpExportReferenceUserRatingStabilityBuilder& WithoutOrdering();



private:
    void _InitFromSource();
    void _Init(const DumpExportReferenceUserRatingStability* source);

private:
    uint16 fHasValueBitmask;
    DumpExportReferenceUserRatingStabilityRef fSourceRef;

    BString fCode;
    BString fName;
    int64 fOrdering;

};

#include "ValidationFailure.h"


class DumpExportReference : public BArchivable, public BReferenceable
{
friend class DumpExportReferenceBuilder;

public:
    DumpExportReference();
    DumpExportReference(const BMessage* message);
    virtual ~DumpExportReference();

    bool operator==(const DumpExportReference& other) const;
    bool operator!=(const DumpExportReference& other) const;


    const std::vector<DumpExportReferenceCountryRef> Countries() const;
    int32 CountCountries() const;
    const DumpExportReferenceCountryRef& CountriesItemAt(int32 index) const;

    bool IsSetCountries() const;
    status_t IsValidCountries(ValidationFailures* failures) const;
    status_t IsValidCountries() const;

    const std::vector<DumpExportReferenceNaturalLanguageRef> NaturalLanguages() const;
    int32 CountNaturalLanguages() const;
    const DumpExportReferenceNaturalLanguageRef& NaturalLanguagesItemAt(int32 index) const;

    bool IsSetNaturalLanguages() const;
    status_t IsValidNaturalLanguages(ValidationFailures* failures) const;
    status_t IsValidNaturalLanguages() const;

    const std::vector<DumpExportReferencePkgCategoryRef> PkgCategories() const;
    int32 CountPkgCategories() const;
    const DumpExportReferencePkgCategoryRef& PkgCategoriesItemAt(int32 index) const;

    bool IsSetPkgCategories() const;
    status_t IsValidPkgCategories(ValidationFailures* failures) const;
    status_t IsValidPkgCategories() const;

    const std::vector<DumpExportReferenceUserRatingStabilityRef> UserRatingStabilities() const;
    int32 CountUserRatingStabilities() const;
    const DumpExportReferenceUserRatingStabilityRef& UserRatingStabilitiesItemAt(int32 index) const;

    bool IsSetUserRatingStabilities() const;
    status_t IsValidUserRatingStabilities(ValidationFailures* failures) const;
    status_t IsValidUserRatingStabilities() const;


    status_t IsValid() const;
    status_t IsValid(ValidationFailures* failures) const;

    status_t Archive(BMessage* into, bool deep = true) const;

private:
   void _SetCountries(const std::vector<DumpExportReferenceCountryRef>& value);
    void _AddToCountries(const DumpExportReferenceCountryRef& value);
    void _UnsetCountries();

   void _SetNaturalLanguages(const std::vector<DumpExportReferenceNaturalLanguageRef>& value);
    void _AddToNaturalLanguages(const DumpExportReferenceNaturalLanguageRef& value);
    void _UnsetNaturalLanguages();

   void _SetPkgCategories(const std::vector<DumpExportReferencePkgCategoryRef>& value);
    void _AddToPkgCategories(const DumpExportReferencePkgCategoryRef& value);
    void _UnsetPkgCategories();

   void _SetUserRatingStabilities(const std::vector<DumpExportReferenceUserRatingStabilityRef>& value);
    void _AddToUserRatingStabilities(const DumpExportReferenceUserRatingStabilityRef& value);
    void _UnsetUserRatingStabilities();



public:
    static const uint16 kCountriesBitmask;
    static const uint16 kNaturalLanguagesBitmask;
    static const uint16 kPkgCategoriesBitmask;
    static const uint16 kUserRatingStabilitiesBitmask;

    static const char* kCountriesPropertyName;
    static const char* kNaturalLanguagesPropertyName;
    static const char* kPkgCategoriesPropertyName;
    static const char* kUserRatingStabilitiesPropertyName;

private:
    uint16 fHasValueBitmask;
    std::vector<DumpExportReferenceCountryRef> fCountries;
    std::vector<DumpExportReferenceNaturalLanguageRef> fNaturalLanguages;
    std::vector<DumpExportReferencePkgCategoryRef> fPkgCategories;
    std::vector<DumpExportReferenceUserRatingStabilityRef> fUserRatingStabilities;

};


typedef BReference<DumpExportReference> DumpExportReferenceRef;


class DumpExportReferenceBuilder
{
public:
    DumpExportReferenceBuilder();
    DumpExportReferenceBuilder(const DumpExportReferenceRef& source);
    DumpExportReferenceBuilder(const DumpExportReference* source);
    virtual ~DumpExportReferenceBuilder();

    DumpExportReferenceBuilder& Clear();
    DumpExportReferenceRef BuildRef();


    DumpExportReferenceBuilder& WithCountries(std::vector<DumpExportReferenceCountryRef> value);
    DumpExportReferenceBuilder& WithoutCountries();
    DumpExportReferenceBuilder& AddToCountries(DumpExportReferenceCountryRef value);


    DumpExportReferenceBuilder& WithNaturalLanguages(std::vector<DumpExportReferenceNaturalLanguageRef> value);
    DumpExportReferenceBuilder& WithoutNaturalLanguages();
    DumpExportReferenceBuilder& AddToNaturalLanguages(DumpExportReferenceNaturalLanguageRef value);


    DumpExportReferenceBuilder& WithPkgCategories(std::vector<DumpExportReferencePkgCategoryRef> value);
    DumpExportReferenceBuilder& WithoutPkgCategories();
    DumpExportReferenceBuilder& AddToPkgCategories(DumpExportReferencePkgCategoryRef value);


    DumpExportReferenceBuilder& WithUserRatingStabilities(std::vector<DumpExportReferenceUserRatingStabilityRef> value);
    DumpExportReferenceBuilder& WithoutUserRatingStabilities();
    DumpExportReferenceBuilder& AddToUserRatingStabilities(DumpExportReferenceUserRatingStabilityRef value);



private:
    void _InitFromSource();
    void _Init(const DumpExportReference* source);

private:
    uint16 fHasValueBitmask;
    DumpExportReferenceRef fSourceRef;

    std::vector<DumpExportReferenceCountryRef> fCountries;
    std::vector<DumpExportReferenceNaturalLanguageRef> fNaturalLanguages;
    std::vector<DumpExportReferencePkgCategoryRef> fPkgCategories;
    std::vector<DumpExportReferenceUserRatingStabilityRef> fUserRatingStabilities;

};

#endif // GEN_JSON_SCHEMA_MODEL__DUMPEXPORTREFERENCEMODEL_H