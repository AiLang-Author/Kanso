/*
 * Generated Listener Object for DumpExportReferenceJsonListener.cpp
 */

#include "DumpExportReferenceJsonListener.h"

#include <ObjectList.h>

#include <stdio.h>

// #pragma mark - private interfaces for the stacked listeners


/*! This class is the top level of the stacked listeners.  The stack structure
    is maintained in a linked list and sub-classes implement specific behaviors
    depending where in the parse tree the stacked listener is working at.
*/
class _AbstractStackedDumpExportReferenceJsonListener : public BJsonEventListener {
public:
    _AbstractStackedDumpExportReferenceJsonListener(
        AbstractMainDumpExportReferenceJsonListener* mainListener,
        _AbstractStackedDumpExportReferenceJsonListener* parent);
    ~_AbstractStackedDumpExportReferenceJsonListener();

    void HandleError(status_t status, int32 line, const char* message);
    void Complete();

    status_t ErrorStatus();

    _AbstractStackedDumpExportReferenceJsonListener* Parent();

    virtual bool WillPop();

    virtual void Clear();

protected:
    AbstractMainDumpExportReferenceJsonListener* fMainListener;

    virtual bool Pop();

    void Push(_AbstractStackedDumpExportReferenceJsonListener* stackedListener);

private:
    _AbstractStackedDumpExportReferenceJsonListener* fParent;
};


/*! This implementation of the listener will consume data from the array and
    discard it.
*/
class _GeneralNoOpArrayStackedDumpExportReferenceJsonListener : public _AbstractStackedDumpExportReferenceJsonListener {
public:
    _GeneralNoOpArrayStackedDumpExportReferenceJsonListener(
        AbstractMainDumpExportReferenceJsonListener* mainListener,
        _AbstractStackedDumpExportReferenceJsonListener* parent);
    ~_GeneralNoOpArrayStackedDumpExportReferenceJsonListener();

    bool Handle(const BJsonEvent& event);
};


class _GeneralNoOpObjectStackedDumpExportReferenceJsonListener : public _AbstractStackedDumpExportReferenceJsonListener {
public:
    _GeneralNoOpObjectStackedDumpExportReferenceJsonListener(
        AbstractMainDumpExportReferenceJsonListener* mainListener,
        _AbstractStackedDumpExportReferenceJsonListener* parent);
    ~_GeneralNoOpObjectStackedDumpExportReferenceJsonListener();

    bool Handle(const BJsonEvent& event);
};


/*! Sometimes attributes of objects are able to be arrays of strings.  This
    listener will parse and return the array of strings.
*/

class _StringListStackedDumpExportReferenceJsonListener : public _AbstractStackedDumpExportReferenceJsonListener {
public:
    _StringListStackedDumpExportReferenceJsonListener(
        bool (*callback)(void* context, const std::vector<BString>& values),
        void* callbackContext,
        AbstractMainDumpExportReferenceJsonListener* mainListener,
        _AbstractStackedDumpExportReferenceJsonListener* parent);
    ~_StringListStackedDumpExportReferenceJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

protected:
    bool Pop();

protected:
    std::vector<BString> fAccumulator;
    bool (*fCallback)(void* context, const std::vector<BString>& values);
    void* fCallbackContext;
};


class _DumpExportReferenceCountryStackedDumpExportReferenceJsonListener : public _AbstractStackedDumpExportReferenceJsonListener {
public:
    _DumpExportReferenceCountryStackedDumpExportReferenceJsonListener(
        bool (*callback)(void* context, const DumpExportReferenceCountryRef ref),
        void* callbackContext,
        AbstractMainDumpExportReferenceJsonListener* mainListener,
        _AbstractStackedDumpExportReferenceJsonListener* parent);
    ~_DumpExportReferenceCountryStackedDumpExportReferenceJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();



protected:
    bool Pop();

protected:
    DumpExportReferenceCountryBuilder fBuilder;
    uint16 fNextItemBitmask;
    bool (*fCallback)(void* context, const DumpExportReferenceCountryRef ref);
    void* fCallbackContext;
};

class _DumpExportReferenceCountryListStackedDumpExportReferenceJsonListener : public _AbstractStackedDumpExportReferenceJsonListener {
public:
    _DumpExportReferenceCountryListStackedDumpExportReferenceJsonListener(
        bool (*callback)(void* context, const std::vector<DumpExportReferenceCountryRef>& values),
        void* callbackContext,
        AbstractMainDumpExportReferenceJsonListener* mainListener,
        _AbstractStackedDumpExportReferenceJsonListener* parent);
    ~_DumpExportReferenceCountryListStackedDumpExportReferenceJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

    static bool AddItemCallback(void* target, const DumpExportReferenceCountryRef value);

protected:
    bool Pop();

private:
    std::vector<DumpExportReferenceCountryRef> fAccumulator;
    bool (*fCallback)(void* context, const std::vector<DumpExportReferenceCountryRef>& values);
    void* fCallbackContext;
};


class _DumpExportReferenceNaturalLanguageStackedDumpExportReferenceJsonListener : public _AbstractStackedDumpExportReferenceJsonListener {
public:
    _DumpExportReferenceNaturalLanguageStackedDumpExportReferenceJsonListener(
        bool (*callback)(void* context, const DumpExportReferenceNaturalLanguageRef ref),
        void* callbackContext,
        AbstractMainDumpExportReferenceJsonListener* mainListener,
        _AbstractStackedDumpExportReferenceJsonListener* parent);
    ~_DumpExportReferenceNaturalLanguageStackedDumpExportReferenceJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();



protected:
    bool Pop();

protected:
    DumpExportReferenceNaturalLanguageBuilder fBuilder;
    uint16 fNextItemBitmask;
    bool (*fCallback)(void* context, const DumpExportReferenceNaturalLanguageRef ref);
    void* fCallbackContext;
};

class _DumpExportReferenceNaturalLanguageListStackedDumpExportReferenceJsonListener : public _AbstractStackedDumpExportReferenceJsonListener {
public:
    _DumpExportReferenceNaturalLanguageListStackedDumpExportReferenceJsonListener(
        bool (*callback)(void* context, const std::vector<DumpExportReferenceNaturalLanguageRef>& values),
        void* callbackContext,
        AbstractMainDumpExportReferenceJsonListener* mainListener,
        _AbstractStackedDumpExportReferenceJsonListener* parent);
    ~_DumpExportReferenceNaturalLanguageListStackedDumpExportReferenceJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

    static bool AddItemCallback(void* target, const DumpExportReferenceNaturalLanguageRef value);

protected:
    bool Pop();

private:
    std::vector<DumpExportReferenceNaturalLanguageRef> fAccumulator;
    bool (*fCallback)(void* context, const std::vector<DumpExportReferenceNaturalLanguageRef>& values);
    void* fCallbackContext;
};


class _DumpExportReferencePkgCategoryStackedDumpExportReferenceJsonListener : public _AbstractStackedDumpExportReferenceJsonListener {
public:
    _DumpExportReferencePkgCategoryStackedDumpExportReferenceJsonListener(
        bool (*callback)(void* context, const DumpExportReferencePkgCategoryRef ref),
        void* callbackContext,
        AbstractMainDumpExportReferenceJsonListener* mainListener,
        _AbstractStackedDumpExportReferenceJsonListener* parent);
    ~_DumpExportReferencePkgCategoryStackedDumpExportReferenceJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();



protected:
    bool Pop();

protected:
    DumpExportReferencePkgCategoryBuilder fBuilder;
    uint16 fNextItemBitmask;
    bool (*fCallback)(void* context, const DumpExportReferencePkgCategoryRef ref);
    void* fCallbackContext;
};

class _DumpExportReferencePkgCategoryListStackedDumpExportReferenceJsonListener : public _AbstractStackedDumpExportReferenceJsonListener {
public:
    _DumpExportReferencePkgCategoryListStackedDumpExportReferenceJsonListener(
        bool (*callback)(void* context, const std::vector<DumpExportReferencePkgCategoryRef>& values),
        void* callbackContext,
        AbstractMainDumpExportReferenceJsonListener* mainListener,
        _AbstractStackedDumpExportReferenceJsonListener* parent);
    ~_DumpExportReferencePkgCategoryListStackedDumpExportReferenceJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

    static bool AddItemCallback(void* target, const DumpExportReferencePkgCategoryRef value);

protected:
    bool Pop();

private:
    std::vector<DumpExportReferencePkgCategoryRef> fAccumulator;
    bool (*fCallback)(void* context, const std::vector<DumpExportReferencePkgCategoryRef>& values);
    void* fCallbackContext;
};


class _DumpExportReferenceUserRatingStabilityStackedDumpExportReferenceJsonListener : public _AbstractStackedDumpExportReferenceJsonListener {
public:
    _DumpExportReferenceUserRatingStabilityStackedDumpExportReferenceJsonListener(
        bool (*callback)(void* context, const DumpExportReferenceUserRatingStabilityRef ref),
        void* callbackContext,
        AbstractMainDumpExportReferenceJsonListener* mainListener,
        _AbstractStackedDumpExportReferenceJsonListener* parent);
    ~_DumpExportReferenceUserRatingStabilityStackedDumpExportReferenceJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();



protected:
    bool Pop();

protected:
    DumpExportReferenceUserRatingStabilityBuilder fBuilder;
    uint16 fNextItemBitmask;
    bool (*fCallback)(void* context, const DumpExportReferenceUserRatingStabilityRef ref);
    void* fCallbackContext;
};

class _DumpExportReferenceUserRatingStabilityListStackedDumpExportReferenceJsonListener : public _AbstractStackedDumpExportReferenceJsonListener {
public:
    _DumpExportReferenceUserRatingStabilityListStackedDumpExportReferenceJsonListener(
        bool (*callback)(void* context, const std::vector<DumpExportReferenceUserRatingStabilityRef>& values),
        void* callbackContext,
        AbstractMainDumpExportReferenceJsonListener* mainListener,
        _AbstractStackedDumpExportReferenceJsonListener* parent);
    ~_DumpExportReferenceUserRatingStabilityListStackedDumpExportReferenceJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

    static bool AddItemCallback(void* target, const DumpExportReferenceUserRatingStabilityRef value);

protected:
    bool Pop();

private:
    std::vector<DumpExportReferenceUserRatingStabilityRef> fAccumulator;
    bool (*fCallback)(void* context, const std::vector<DumpExportReferenceUserRatingStabilityRef>& values);
    void* fCallbackContext;
};


class _DumpExportReferenceStackedDumpExportReferenceJsonListener : public _AbstractStackedDumpExportReferenceJsonListener {
public:
    _DumpExportReferenceStackedDumpExportReferenceJsonListener(
        bool (*callback)(void* context, const DumpExportReferenceRef ref),
        void* callbackContext,
        AbstractMainDumpExportReferenceJsonListener* mainListener,
        _AbstractStackedDumpExportReferenceJsonListener* parent);
    ~_DumpExportReferenceStackedDumpExportReferenceJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

    static bool WithCountriesCallback(void* context, const std::vector<DumpExportReferenceCountryRef>& value);
    static bool WithNaturalLanguagesCallback(void* context, const std::vector<DumpExportReferenceNaturalLanguageRef>& value);
    static bool WithPkgCategoriesCallback(void* context, const std::vector<DumpExportReferencePkgCategoryRef>& value);
    static bool WithUserRatingStabilitiesCallback(void* context, const std::vector<DumpExportReferenceUserRatingStabilityRef>& value);


protected:
    bool Pop();

protected:
    DumpExportReferenceBuilder fBuilder;
    uint16 fNextItemBitmask;
    bool (*fCallback)(void* context, const DumpExportReferenceRef ref);
    void* fCallbackContext;
};

class _DumpExportReferenceListStackedDumpExportReferenceJsonListener : public _AbstractStackedDumpExportReferenceJsonListener {
public:
    _DumpExportReferenceListStackedDumpExportReferenceJsonListener(
        bool (*callback)(void* context, const std::vector<DumpExportReferenceRef>& values),
        void* callbackContext,
        AbstractMainDumpExportReferenceJsonListener* mainListener,
        _AbstractStackedDumpExportReferenceJsonListener* parent);
    ~_DumpExportReferenceListStackedDumpExportReferenceJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

    static bool AddItemCallback(void* target, const DumpExportReferenceRef value);

protected:
    bool Pop();

private:
    std::vector<DumpExportReferenceRef> fAccumulator;
    bool (*fCallback)(void* context, const std::vector<DumpExportReferenceRef>& values);
    void* fCallbackContext;
};



class _BulkContainerStackedDumpExportReferenceJsonListener : public _AbstractStackedDumpExportReferenceJsonListener {
public:
    _BulkContainerStackedDumpExportReferenceJsonListener(
        AbstractMainDumpExportReferenceJsonListener* mainListener,
        _AbstractStackedDumpExportReferenceJsonListener* parent,
        DumpExportReferenceListener* itemListener);
    ~_BulkContainerStackedDumpExportReferenceJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

private:
    bool fNextItemIsItems;
    DumpExportReferenceListener* fItemListener;
};


class _BulkContainerItemsStackedDumpExportReferenceJsonListener : public _AbstractStackedDumpExportReferenceJsonListener {
public:
    _BulkContainerItemsStackedDumpExportReferenceJsonListener(
        AbstractMainDumpExportReferenceJsonListener* mainListener,
        _AbstractStackedDumpExportReferenceJsonListener* parent,
        DumpExportReferenceListener* itemListener);
    ~_BulkContainerItemsStackedDumpExportReferenceJsonListener();

    bool Handle(const BJsonEvent& event);
    bool WillPop();

    static bool NotifyListenerCallback(void* context, const DumpExportReferenceRef value);

private:
    DumpExportReferenceListener* fItemListener;
};


// #pragma mark - implementations for the stacked listeners


_AbstractStackedDumpExportReferenceJsonListener::_AbstractStackedDumpExportReferenceJsonListener (
    AbstractMainDumpExportReferenceJsonListener* mainListener,
    _AbstractStackedDumpExportReferenceJsonListener* parent)
{
    fMainListener = mainListener;
    fParent = parent;
}


_AbstractStackedDumpExportReferenceJsonListener::~_AbstractStackedDumpExportReferenceJsonListener()
{
}


void
_AbstractStackedDumpExportReferenceJsonListener::HandleError(status_t status, int32 line, const char* message)
{
    fMainListener->HandleError(status, line, message);
}


void
_AbstractStackedDumpExportReferenceJsonListener::Complete()
{
   fMainListener->Complete();
}


status_t
_AbstractStackedDumpExportReferenceJsonListener::ErrorStatus()
{
    return fMainListener->ErrorStatus();
}


_AbstractStackedDumpExportReferenceJsonListener*
_AbstractStackedDumpExportReferenceJsonListener::Parent()
{
    return fParent;
}


void
_AbstractStackedDumpExportReferenceJsonListener::Push(_AbstractStackedDumpExportReferenceJsonListener* stackedListener)
{
    fMainListener->SetStackedListener(stackedListener);
}


bool
_AbstractStackedDumpExportReferenceJsonListener::WillPop()
{
    return true;
}


bool
_AbstractStackedDumpExportReferenceJsonListener::Pop()
{
    bool result = WillPop();
    fMainListener->SetStackedListener(fParent);
    return result;
}


void
_AbstractStackedDumpExportReferenceJsonListener::Clear()
{
}


_GeneralNoOpObjectStackedDumpExportReferenceJsonListener::_GeneralNoOpObjectStackedDumpExportReferenceJsonListener(
    AbstractMainDumpExportReferenceJsonListener* mainListener,
    _AbstractStackedDumpExportReferenceJsonListener* parent)
    :
    _AbstractStackedDumpExportReferenceJsonListener(mainListener, parent)
{
}

_GeneralNoOpObjectStackedDumpExportReferenceJsonListener::~_GeneralNoOpObjectStackedDumpExportReferenceJsonListener()
{
}

bool
_GeneralNoOpObjectStackedDumpExportReferenceJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_OBJECT_NAME:
        case B_JSON_NUMBER:
        case B_JSON_STRING:
        case B_JSON_TRUE:
        case B_JSON_FALSE:
        case B_JSON_NULL:
            // ignore
            break;
        case B_JSON_OBJECT_START:
            Push(new _GeneralNoOpObjectStackedDumpExportReferenceJsonListener(fMainListener, this));
            break;
        case B_JSON_ARRAY_START:
            Push(new _GeneralNoOpArrayStackedDumpExportReferenceJsonListener(fMainListener, this));
            break;
        case B_JSON_ARRAY_END:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE, "illegal state - unexpected end of array");
            break;
        case B_JSON_OBJECT_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
    }

    return ErrorStatus() == B_OK;
}

_GeneralNoOpArrayStackedDumpExportReferenceJsonListener::_GeneralNoOpArrayStackedDumpExportReferenceJsonListener(
    AbstractMainDumpExportReferenceJsonListener* mainListener,
    _AbstractStackedDumpExportReferenceJsonListener* parent)
    :
    _AbstractStackedDumpExportReferenceJsonListener(mainListener, parent)
{
}

_GeneralNoOpArrayStackedDumpExportReferenceJsonListener::~_GeneralNoOpArrayStackedDumpExportReferenceJsonListener()
{
}

bool
_GeneralNoOpArrayStackedDumpExportReferenceJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_OBJECT_NAME:
        case B_JSON_NUMBER:
        case B_JSON_STRING:
        case B_JSON_TRUE:
        case B_JSON_FALSE:
        case B_JSON_NULL:
            // ignore
            break;
        case B_JSON_OBJECT_START:
            Push(new _GeneralNoOpObjectStackedDumpExportReferenceJsonListener(fMainListener, this));
            break;
        case B_JSON_ARRAY_START:
            Push(new _GeneralNoOpArrayStackedDumpExportReferenceJsonListener(fMainListener, this));
            break;
        case B_JSON_OBJECT_END:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE, "illegal state - unexpected end of object");
            break;
        case B_JSON_ARRAY_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
    }


    return ErrorStatus() == B_OK;
}

_StringListStackedDumpExportReferenceJsonListener::_StringListStackedDumpExportReferenceJsonListener(
    bool (*callback)(void* context, const std::vector<BString>& values),
    void* callbackContext,
    AbstractMainDumpExportReferenceJsonListener* mainListener,
    _AbstractStackedDumpExportReferenceJsonListener* parent)
    :
    _AbstractStackedDumpExportReferenceJsonListener(mainListener, parent),
    fAccumulator(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_StringListStackedDumpExportReferenceJsonListener::~_StringListStackedDumpExportReferenceJsonListener()
{
}


bool
_StringListStackedDumpExportReferenceJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fAccumulator);
    return _AbstractStackedDumpExportReferenceJsonListener::Pop() && callbackResult;
}


void
_StringListStackedDumpExportReferenceJsonListener::Clear()
{
    _AbstractStackedDumpExportReferenceJsonListener::Clear();
    fAccumulator.clear();
}


bool
_StringListStackedDumpExportReferenceJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        case B_JSON_STRING:
        {
            fAccumulator.push_back(event.Content());
            break;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE,
                "illegal state - unexpected json event parsing a string array");
            break;
    }

    return ErrorStatus() == B_OK;
}


_DumpExportReferenceCountryStackedDumpExportReferenceJsonListener::_DumpExportReferenceCountryStackedDumpExportReferenceJsonListener(
    bool (*callback)(void* context, const DumpExportReferenceCountryRef ref),
    void* callbackContext,
    AbstractMainDumpExportReferenceJsonListener* mainListener,
    _AbstractStackedDumpExportReferenceJsonListener* parent)
    :
    _AbstractStackedDumpExportReferenceJsonListener(mainListener, parent),
    fBuilder(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportReferenceCountryStackedDumpExportReferenceJsonListener::~_DumpExportReferenceCountryStackedDumpExportReferenceJsonListener()
{
}


bool
_DumpExportReferenceCountryStackedDumpExportReferenceJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fBuilder.BuildRef());
    return _AbstractStackedDumpExportReferenceJsonListener::Pop() && callbackResult;
}



void
_DumpExportReferenceCountryStackedDumpExportReferenceJsonListener::Clear()
{
    _AbstractStackedDumpExportReferenceJsonListener::Clear();
    fBuilder.Clear();
    fNextItemBitmask = 0;
}


bool
_DumpExportReferenceCountryStackedDumpExportReferenceJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE, "illegal state - unexpected start of array");
            break;
        case B_JSON_OBJECT_NAME:
            fNextItemBitmask = 0;
            if (0 == strcmp(event.Content(), "code"))
                fNextItemBitmask = DumpExportReferenceCountry::kCodeBitmask;
            if (0 == strcmp(event.Content(), "name"))
                fNextItemBitmask = DumpExportReferenceCountry::kNameBitmask;

            break;
        case B_JSON_OBJECT_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        case B_JSON_STRING:
        {
            if (fNextItemBitmask == DumpExportReferenceCountry::kCodeBitmask)
                fBuilder.WithCode(event.Content());
            if (fNextItemBitmask == DumpExportReferenceCountry::kNameBitmask)
                fBuilder.WithName(event.Content());

            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_TRUE:

            fNextItemBitmask = 0;
            break;
        case B_JSON_FALSE:



            fNextItemBitmask = 0;
            break;
        case B_JSON_NULL:
        {
            if (fNextItemBitmask == DumpExportReferenceCountry::kCodeBitmask)
                fBuilder.WithoutCode();
            if (fNextItemBitmask == DumpExportReferenceCountry::kNameBitmask)
                fBuilder.WithoutName();

            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_NUMBER:
        {





            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_OBJECT_START:
        {

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _GeneralNoOpObjectStackedDumpExportReferenceJsonListener* nextListener
                = new _GeneralNoOpObjectStackedDumpExportReferenceJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_ARRAY_START:
        {

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _AbstractStackedDumpExportReferenceJsonListener* nextListener
                = new _GeneralNoOpArrayStackedDumpExportReferenceJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
    }

    return ErrorStatus() == B_OK;
}


_DumpExportReferenceCountryListStackedDumpExportReferenceJsonListener::_DumpExportReferenceCountryListStackedDumpExportReferenceJsonListener(
    bool (*callback)(void* context, const std::vector<DumpExportReferenceCountryRef>& values),
    void* callbackContext,
    AbstractMainDumpExportReferenceJsonListener* mainListener,
    _AbstractStackedDumpExportReferenceJsonListener* parent)
    :
    _AbstractStackedDumpExportReferenceJsonListener(mainListener, parent),
    fAccumulator(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportReferenceCountryListStackedDumpExportReferenceJsonListener::~_DumpExportReferenceCountryListStackedDumpExportReferenceJsonListener()
{
}


bool
_DumpExportReferenceCountryListStackedDumpExportReferenceJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fAccumulator);
    return _AbstractStackedDumpExportReferenceJsonListener::Pop() && callbackResult;
}


/*static*/ bool
_DumpExportReferenceCountryListStackedDumpExportReferenceJsonListener::AddItemCallback(void* context, const DumpExportReferenceCountryRef value)
{
    std::vector<DumpExportReferenceCountryRef>* accumulator = static_cast<std::vector<DumpExportReferenceCountryRef>*>(context);
    accumulator->push_back(value);
    return true;
}


bool
_DumpExportReferenceCountryListStackedDumpExportReferenceJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        case B_JSON_OBJECT_START:
        {
            _DumpExportReferenceCountryStackedDumpExportReferenceJsonListener* nextListener =
                new _DumpExportReferenceCountryStackedDumpExportReferenceJsonListener(
                    AddItemCallback,
                    &fAccumulator,
                    fMainListener,
                    this);
            Push(nextListener);
            break;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE,
                "illegal state - unexpected json event parsing an array of DumpExportReferenceCountry");
            break;
    }

    return ErrorStatus() == B_OK;
}


void
_DumpExportReferenceCountryListStackedDumpExportReferenceJsonListener::Clear()
{
    _AbstractStackedDumpExportReferenceJsonListener::Clear();
    fAccumulator.clear();
}

_DumpExportReferenceNaturalLanguageStackedDumpExportReferenceJsonListener::_DumpExportReferenceNaturalLanguageStackedDumpExportReferenceJsonListener(
    bool (*callback)(void* context, const DumpExportReferenceNaturalLanguageRef ref),
    void* callbackContext,
    AbstractMainDumpExportReferenceJsonListener* mainListener,
    _AbstractStackedDumpExportReferenceJsonListener* parent)
    :
    _AbstractStackedDumpExportReferenceJsonListener(mainListener, parent),
    fBuilder(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportReferenceNaturalLanguageStackedDumpExportReferenceJsonListener::~_DumpExportReferenceNaturalLanguageStackedDumpExportReferenceJsonListener()
{
}


bool
_DumpExportReferenceNaturalLanguageStackedDumpExportReferenceJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fBuilder.BuildRef());
    return _AbstractStackedDumpExportReferenceJsonListener::Pop() && callbackResult;
}



void
_DumpExportReferenceNaturalLanguageStackedDumpExportReferenceJsonListener::Clear()
{
    _AbstractStackedDumpExportReferenceJsonListener::Clear();
    fBuilder.Clear();
    fNextItemBitmask = 0;
}


bool
_DumpExportReferenceNaturalLanguageStackedDumpExportReferenceJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE, "illegal state - unexpected start of array");
            break;
        case B_JSON_OBJECT_NAME:
            fNextItemBitmask = 0;
            if (0 == strcmp(event.Content(), "code"))
                fNextItemBitmask = DumpExportReferenceNaturalLanguage::kCodeBitmask;
            if (0 == strcmp(event.Content(), "countryCode"))
                fNextItemBitmask = DumpExportReferenceNaturalLanguage::kCountryCodeBitmask;
            if (0 == strcmp(event.Content(), "hasData"))
                fNextItemBitmask = DumpExportReferenceNaturalLanguage::kHasDataBitmask;
            if (0 == strcmp(event.Content(), "hasLocalizationMessages"))
                fNextItemBitmask = DumpExportReferenceNaturalLanguage::kHasLocalizationMessagesBitmask;
            if (0 == strcmp(event.Content(), "isPopular"))
                fNextItemBitmask = DumpExportReferenceNaturalLanguage::kIsPopularBitmask;
            if (0 == strcmp(event.Content(), "languageCode"))
                fNextItemBitmask = DumpExportReferenceNaturalLanguage::kLanguageCodeBitmask;
            if (0 == strcmp(event.Content(), "name"))
                fNextItemBitmask = DumpExportReferenceNaturalLanguage::kNameBitmask;
            if (0 == strcmp(event.Content(), "scriptCode"))
                fNextItemBitmask = DumpExportReferenceNaturalLanguage::kScriptCodeBitmask;

            break;
        case B_JSON_OBJECT_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        case B_JSON_STRING:
        {
            if (fNextItemBitmask == DumpExportReferenceNaturalLanguage::kCodeBitmask)
                fBuilder.WithCode(event.Content());
            if (fNextItemBitmask == DumpExportReferenceNaturalLanguage::kCountryCodeBitmask)
                fBuilder.WithCountryCode(event.Content());
            if (fNextItemBitmask == DumpExportReferenceNaturalLanguage::kLanguageCodeBitmask)
                fBuilder.WithLanguageCode(event.Content());
            if (fNextItemBitmask == DumpExportReferenceNaturalLanguage::kNameBitmask)
                fBuilder.WithName(event.Content());
            if (fNextItemBitmask == DumpExportReferenceNaturalLanguage::kScriptCodeBitmask)
                fBuilder.WithScriptCode(event.Content());

            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_TRUE:
            if (fNextItemBitmask == DumpExportReferenceNaturalLanguage::kHasDataBitmask)
                fBuilder.WithHasData(true);
            if (fNextItemBitmask == DumpExportReferenceNaturalLanguage::kHasLocalizationMessagesBitmask)
                fBuilder.WithHasLocalizationMessages(true);
            if (fNextItemBitmask == DumpExportReferenceNaturalLanguage::kIsPopularBitmask)
                fBuilder.WithIsPopular(true);

            fNextItemBitmask = 0;
            break;
        case B_JSON_FALSE:


            if (fNextItemBitmask == DumpExportReferenceNaturalLanguage::kHasDataBitmask)
                fBuilder.WithHasData(false);

            if (fNextItemBitmask == DumpExportReferenceNaturalLanguage::kHasLocalizationMessagesBitmask)
                fBuilder.WithHasLocalizationMessages(false);

            if (fNextItemBitmask == DumpExportReferenceNaturalLanguage::kIsPopularBitmask)
                fBuilder.WithIsPopular(false);





            fNextItemBitmask = 0;
            break;
        case B_JSON_NULL:
        {
            if (fNextItemBitmask == DumpExportReferenceNaturalLanguage::kCodeBitmask)
                fBuilder.WithoutCode();
            if (fNextItemBitmask == DumpExportReferenceNaturalLanguage::kCountryCodeBitmask)
                fBuilder.WithoutCountryCode();
            if (fNextItemBitmask == DumpExportReferenceNaturalLanguage::kHasDataBitmask)
                fBuilder.WithoutHasData();
            if (fNextItemBitmask == DumpExportReferenceNaturalLanguage::kHasLocalizationMessagesBitmask)
                fBuilder.WithoutHasLocalizationMessages();
            if (fNextItemBitmask == DumpExportReferenceNaturalLanguage::kIsPopularBitmask)
                fBuilder.WithoutIsPopular();
            if (fNextItemBitmask == DumpExportReferenceNaturalLanguage::kLanguageCodeBitmask)
                fBuilder.WithoutLanguageCode();
            if (fNextItemBitmask == DumpExportReferenceNaturalLanguage::kNameBitmask)
                fBuilder.WithoutName();
            if (fNextItemBitmask == DumpExportReferenceNaturalLanguage::kScriptCodeBitmask)
                fBuilder.WithoutScriptCode();

            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_NUMBER:
        {

















            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_OBJECT_START:
        {

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _GeneralNoOpObjectStackedDumpExportReferenceJsonListener* nextListener
                = new _GeneralNoOpObjectStackedDumpExportReferenceJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_ARRAY_START:
        {

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _AbstractStackedDumpExportReferenceJsonListener* nextListener
                = new _GeneralNoOpArrayStackedDumpExportReferenceJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
    }

    return ErrorStatus() == B_OK;
}


_DumpExportReferenceNaturalLanguageListStackedDumpExportReferenceJsonListener::_DumpExportReferenceNaturalLanguageListStackedDumpExportReferenceJsonListener(
    bool (*callback)(void* context, const std::vector<DumpExportReferenceNaturalLanguageRef>& values),
    void* callbackContext,
    AbstractMainDumpExportReferenceJsonListener* mainListener,
    _AbstractStackedDumpExportReferenceJsonListener* parent)
    :
    _AbstractStackedDumpExportReferenceJsonListener(mainListener, parent),
    fAccumulator(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportReferenceNaturalLanguageListStackedDumpExportReferenceJsonListener::~_DumpExportReferenceNaturalLanguageListStackedDumpExportReferenceJsonListener()
{
}


bool
_DumpExportReferenceNaturalLanguageListStackedDumpExportReferenceJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fAccumulator);
    return _AbstractStackedDumpExportReferenceJsonListener::Pop() && callbackResult;
}


/*static*/ bool
_DumpExportReferenceNaturalLanguageListStackedDumpExportReferenceJsonListener::AddItemCallback(void* context, const DumpExportReferenceNaturalLanguageRef value)
{
    std::vector<DumpExportReferenceNaturalLanguageRef>* accumulator = static_cast<std::vector<DumpExportReferenceNaturalLanguageRef>*>(context);
    accumulator->push_back(value);
    return true;
}


bool
_DumpExportReferenceNaturalLanguageListStackedDumpExportReferenceJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        case B_JSON_OBJECT_START:
        {
            _DumpExportReferenceNaturalLanguageStackedDumpExportReferenceJsonListener* nextListener =
                new _DumpExportReferenceNaturalLanguageStackedDumpExportReferenceJsonListener(
                    AddItemCallback,
                    &fAccumulator,
                    fMainListener,
                    this);
            Push(nextListener);
            break;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE,
                "illegal state - unexpected json event parsing an array of DumpExportReferenceNaturalLanguage");
            break;
    }

    return ErrorStatus() == B_OK;
}


void
_DumpExportReferenceNaturalLanguageListStackedDumpExportReferenceJsonListener::Clear()
{
    _AbstractStackedDumpExportReferenceJsonListener::Clear();
    fAccumulator.clear();
}

_DumpExportReferencePkgCategoryStackedDumpExportReferenceJsonListener::_DumpExportReferencePkgCategoryStackedDumpExportReferenceJsonListener(
    bool (*callback)(void* context, const DumpExportReferencePkgCategoryRef ref),
    void* callbackContext,
    AbstractMainDumpExportReferenceJsonListener* mainListener,
    _AbstractStackedDumpExportReferenceJsonListener* parent)
    :
    _AbstractStackedDumpExportReferenceJsonListener(mainListener, parent),
    fBuilder(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportReferencePkgCategoryStackedDumpExportReferenceJsonListener::~_DumpExportReferencePkgCategoryStackedDumpExportReferenceJsonListener()
{
}


bool
_DumpExportReferencePkgCategoryStackedDumpExportReferenceJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fBuilder.BuildRef());
    return _AbstractStackedDumpExportReferenceJsonListener::Pop() && callbackResult;
}



void
_DumpExportReferencePkgCategoryStackedDumpExportReferenceJsonListener::Clear()
{
    _AbstractStackedDumpExportReferenceJsonListener::Clear();
    fBuilder.Clear();
    fNextItemBitmask = 0;
}


bool
_DumpExportReferencePkgCategoryStackedDumpExportReferenceJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE, "illegal state - unexpected start of array");
            break;
        case B_JSON_OBJECT_NAME:
            fNextItemBitmask = 0;
            if (0 == strcmp(event.Content(), "code"))
                fNextItemBitmask = DumpExportReferencePkgCategory::kCodeBitmask;
            if (0 == strcmp(event.Content(), "name"))
                fNextItemBitmask = DumpExportReferencePkgCategory::kNameBitmask;

            break;
        case B_JSON_OBJECT_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        case B_JSON_STRING:
        {
            if (fNextItemBitmask == DumpExportReferencePkgCategory::kCodeBitmask)
                fBuilder.WithCode(event.Content());
            if (fNextItemBitmask == DumpExportReferencePkgCategory::kNameBitmask)
                fBuilder.WithName(event.Content());

            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_TRUE:

            fNextItemBitmask = 0;
            break;
        case B_JSON_FALSE:



            fNextItemBitmask = 0;
            break;
        case B_JSON_NULL:
        {
            if (fNextItemBitmask == DumpExportReferencePkgCategory::kCodeBitmask)
                fBuilder.WithoutCode();
            if (fNextItemBitmask == DumpExportReferencePkgCategory::kNameBitmask)
                fBuilder.WithoutName();

            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_NUMBER:
        {





            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_OBJECT_START:
        {

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _GeneralNoOpObjectStackedDumpExportReferenceJsonListener* nextListener
                = new _GeneralNoOpObjectStackedDumpExportReferenceJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_ARRAY_START:
        {

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _AbstractStackedDumpExportReferenceJsonListener* nextListener
                = new _GeneralNoOpArrayStackedDumpExportReferenceJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
    }

    return ErrorStatus() == B_OK;
}


_DumpExportReferencePkgCategoryListStackedDumpExportReferenceJsonListener::_DumpExportReferencePkgCategoryListStackedDumpExportReferenceJsonListener(
    bool (*callback)(void* context, const std::vector<DumpExportReferencePkgCategoryRef>& values),
    void* callbackContext,
    AbstractMainDumpExportReferenceJsonListener* mainListener,
    _AbstractStackedDumpExportReferenceJsonListener* parent)
    :
    _AbstractStackedDumpExportReferenceJsonListener(mainListener, parent),
    fAccumulator(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportReferencePkgCategoryListStackedDumpExportReferenceJsonListener::~_DumpExportReferencePkgCategoryListStackedDumpExportReferenceJsonListener()
{
}


bool
_DumpExportReferencePkgCategoryListStackedDumpExportReferenceJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fAccumulator);
    return _AbstractStackedDumpExportReferenceJsonListener::Pop() && callbackResult;
}


/*static*/ bool
_DumpExportReferencePkgCategoryListStackedDumpExportReferenceJsonListener::AddItemCallback(void* context, const DumpExportReferencePkgCategoryRef value)
{
    std::vector<DumpExportReferencePkgCategoryRef>* accumulator = static_cast<std::vector<DumpExportReferencePkgCategoryRef>*>(context);
    accumulator->push_back(value);
    return true;
}


bool
_DumpExportReferencePkgCategoryListStackedDumpExportReferenceJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        case B_JSON_OBJECT_START:
        {
            _DumpExportReferencePkgCategoryStackedDumpExportReferenceJsonListener* nextListener =
                new _DumpExportReferencePkgCategoryStackedDumpExportReferenceJsonListener(
                    AddItemCallback,
                    &fAccumulator,
                    fMainListener,
                    this);
            Push(nextListener);
            break;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE,
                "illegal state - unexpected json event parsing an array of DumpExportReferencePkgCategory");
            break;
    }

    return ErrorStatus() == B_OK;
}


void
_DumpExportReferencePkgCategoryListStackedDumpExportReferenceJsonListener::Clear()
{
    _AbstractStackedDumpExportReferenceJsonListener::Clear();
    fAccumulator.clear();
}

_DumpExportReferenceUserRatingStabilityStackedDumpExportReferenceJsonListener::_DumpExportReferenceUserRatingStabilityStackedDumpExportReferenceJsonListener(
    bool (*callback)(void* context, const DumpExportReferenceUserRatingStabilityRef ref),
    void* callbackContext,
    AbstractMainDumpExportReferenceJsonListener* mainListener,
    _AbstractStackedDumpExportReferenceJsonListener* parent)
    :
    _AbstractStackedDumpExportReferenceJsonListener(mainListener, parent),
    fBuilder(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportReferenceUserRatingStabilityStackedDumpExportReferenceJsonListener::~_DumpExportReferenceUserRatingStabilityStackedDumpExportReferenceJsonListener()
{
}


bool
_DumpExportReferenceUserRatingStabilityStackedDumpExportReferenceJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fBuilder.BuildRef());
    return _AbstractStackedDumpExportReferenceJsonListener::Pop() && callbackResult;
}



void
_DumpExportReferenceUserRatingStabilityStackedDumpExportReferenceJsonListener::Clear()
{
    _AbstractStackedDumpExportReferenceJsonListener::Clear();
    fBuilder.Clear();
    fNextItemBitmask = 0;
}


bool
_DumpExportReferenceUserRatingStabilityStackedDumpExportReferenceJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE, "illegal state - unexpected start of array");
            break;
        case B_JSON_OBJECT_NAME:
            fNextItemBitmask = 0;
            if (0 == strcmp(event.Content(), "code"))
                fNextItemBitmask = DumpExportReferenceUserRatingStability::kCodeBitmask;
            if (0 == strcmp(event.Content(), "name"))
                fNextItemBitmask = DumpExportReferenceUserRatingStability::kNameBitmask;
            if (0 == strcmp(event.Content(), "ordering"))
                fNextItemBitmask = DumpExportReferenceUserRatingStability::kOrderingBitmask;

            break;
        case B_JSON_OBJECT_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        case B_JSON_STRING:
        {
            if (fNextItemBitmask == DumpExportReferenceUserRatingStability::kCodeBitmask)
                fBuilder.WithCode(event.Content());
            if (fNextItemBitmask == DumpExportReferenceUserRatingStability::kNameBitmask)
                fBuilder.WithName(event.Content());

            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_TRUE:

            fNextItemBitmask = 0;
            break;
        case B_JSON_FALSE:




            fNextItemBitmask = 0;
            break;
        case B_JSON_NULL:
        {
            if (fNextItemBitmask == DumpExportReferenceUserRatingStability::kCodeBitmask)
                fBuilder.WithoutCode();
            if (fNextItemBitmask == DumpExportReferenceUserRatingStability::kNameBitmask)
                fBuilder.WithoutName();
            if (fNextItemBitmask == DumpExportReferenceUserRatingStability::kOrderingBitmask)
                fBuilder.WithoutOrdering();

            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_NUMBER:
        {




            if (fNextItemBitmask == DumpExportReferenceUserRatingStability::kOrderingBitmask)
                fBuilder.WithOrdering(event.ContentInteger());



            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_OBJECT_START:
        {

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _GeneralNoOpObjectStackedDumpExportReferenceJsonListener* nextListener
                = new _GeneralNoOpObjectStackedDumpExportReferenceJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_ARRAY_START:
        {

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _AbstractStackedDumpExportReferenceJsonListener* nextListener
                = new _GeneralNoOpArrayStackedDumpExportReferenceJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
    }

    return ErrorStatus() == B_OK;
}


_DumpExportReferenceUserRatingStabilityListStackedDumpExportReferenceJsonListener::_DumpExportReferenceUserRatingStabilityListStackedDumpExportReferenceJsonListener(
    bool (*callback)(void* context, const std::vector<DumpExportReferenceUserRatingStabilityRef>& values),
    void* callbackContext,
    AbstractMainDumpExportReferenceJsonListener* mainListener,
    _AbstractStackedDumpExportReferenceJsonListener* parent)
    :
    _AbstractStackedDumpExportReferenceJsonListener(mainListener, parent),
    fAccumulator(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportReferenceUserRatingStabilityListStackedDumpExportReferenceJsonListener::~_DumpExportReferenceUserRatingStabilityListStackedDumpExportReferenceJsonListener()
{
}


bool
_DumpExportReferenceUserRatingStabilityListStackedDumpExportReferenceJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fAccumulator);
    return _AbstractStackedDumpExportReferenceJsonListener::Pop() && callbackResult;
}


/*static*/ bool
_DumpExportReferenceUserRatingStabilityListStackedDumpExportReferenceJsonListener::AddItemCallback(void* context, const DumpExportReferenceUserRatingStabilityRef value)
{
    std::vector<DumpExportReferenceUserRatingStabilityRef>* accumulator = static_cast<std::vector<DumpExportReferenceUserRatingStabilityRef>*>(context);
    accumulator->push_back(value);
    return true;
}


bool
_DumpExportReferenceUserRatingStabilityListStackedDumpExportReferenceJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        case B_JSON_OBJECT_START:
        {
            _DumpExportReferenceUserRatingStabilityStackedDumpExportReferenceJsonListener* nextListener =
                new _DumpExportReferenceUserRatingStabilityStackedDumpExportReferenceJsonListener(
                    AddItemCallback,
                    &fAccumulator,
                    fMainListener,
                    this);
            Push(nextListener);
            break;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE,
                "illegal state - unexpected json event parsing an array of DumpExportReferenceUserRatingStability");
            break;
    }

    return ErrorStatus() == B_OK;
}


void
_DumpExportReferenceUserRatingStabilityListStackedDumpExportReferenceJsonListener::Clear()
{
    _AbstractStackedDumpExportReferenceJsonListener::Clear();
    fAccumulator.clear();
}

_DumpExportReferenceStackedDumpExportReferenceJsonListener::_DumpExportReferenceStackedDumpExportReferenceJsonListener(
    bool (*callback)(void* context, const DumpExportReferenceRef ref),
    void* callbackContext,
    AbstractMainDumpExportReferenceJsonListener* mainListener,
    _AbstractStackedDumpExportReferenceJsonListener* parent)
    :
    _AbstractStackedDumpExportReferenceJsonListener(mainListener, parent),
    fBuilder(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportReferenceStackedDumpExportReferenceJsonListener::~_DumpExportReferenceStackedDumpExportReferenceJsonListener()
{
}


bool
_DumpExportReferenceStackedDumpExportReferenceJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fBuilder.BuildRef());
    return _AbstractStackedDumpExportReferenceJsonListener::Pop() && callbackResult;
}
/*static*/ bool
_DumpExportReferenceStackedDumpExportReferenceJsonListener::WithCountriesCallback(void* context, const std::vector<DumpExportReferenceCountryRef>& value)
{
    DumpExportReferenceBuilder* builder = static_cast<DumpExportReferenceBuilder*>(context);
    builder->WithCountries(value);
    return true;
}
/*static*/ bool
_DumpExportReferenceStackedDumpExportReferenceJsonListener::WithNaturalLanguagesCallback(void* context, const std::vector<DumpExportReferenceNaturalLanguageRef>& value)
{
    DumpExportReferenceBuilder* builder = static_cast<DumpExportReferenceBuilder*>(context);
    builder->WithNaturalLanguages(value);
    return true;
}
/*static*/ bool
_DumpExportReferenceStackedDumpExportReferenceJsonListener::WithPkgCategoriesCallback(void* context, const std::vector<DumpExportReferencePkgCategoryRef>& value)
{
    DumpExportReferenceBuilder* builder = static_cast<DumpExportReferenceBuilder*>(context);
    builder->WithPkgCategories(value);
    return true;
}
/*static*/ bool
_DumpExportReferenceStackedDumpExportReferenceJsonListener::WithUserRatingStabilitiesCallback(void* context, const std::vector<DumpExportReferenceUserRatingStabilityRef>& value)
{
    DumpExportReferenceBuilder* builder = static_cast<DumpExportReferenceBuilder*>(context);
    builder->WithUserRatingStabilities(value);
    return true;
}



void
_DumpExportReferenceStackedDumpExportReferenceJsonListener::Clear()
{
    _AbstractStackedDumpExportReferenceJsonListener::Clear();
    fBuilder.Clear();
    fNextItemBitmask = 0;
}


bool
_DumpExportReferenceStackedDumpExportReferenceJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE, "illegal state - unexpected start of array");
            break;
        case B_JSON_OBJECT_NAME:
            fNextItemBitmask = 0;
            if (0 == strcmp(event.Content(), "countries"))
                fNextItemBitmask = DumpExportReference::kCountriesBitmask;
            if (0 == strcmp(event.Content(), "naturalLanguages"))
                fNextItemBitmask = DumpExportReference::kNaturalLanguagesBitmask;
            if (0 == strcmp(event.Content(), "pkgCategories"))
                fNextItemBitmask = DumpExportReference::kPkgCategoriesBitmask;
            if (0 == strcmp(event.Content(), "userRatingStabilities"))
                fNextItemBitmask = DumpExportReference::kUserRatingStabilitiesBitmask;

            break;
        case B_JSON_OBJECT_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        case B_JSON_STRING:
        {

            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_TRUE:

            fNextItemBitmask = 0;
            break;
        case B_JSON_FALSE:





            fNextItemBitmask = 0;
            break;
        case B_JSON_NULL:
        {

            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_NUMBER:
        {









            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_OBJECT_START:
        {

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _GeneralNoOpObjectStackedDumpExportReferenceJsonListener* nextListener
                = new _GeneralNoOpObjectStackedDumpExportReferenceJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_ARRAY_START:
        {
            if (fNextItemBitmask == DumpExportReference::kCountriesBitmask) {
                
                _DumpExportReferenceCountryListStackedDumpExportReferenceJsonListener* nextListener =
                    new _DumpExportReferenceCountryListStackedDumpExportReferenceJsonListener(
                        _DumpExportReferenceStackedDumpExportReferenceJsonListener::WithCountriesCallback,
                        &fBuilder,
                        fMainListener,
                        this);
                
                Push(nextListener);
                fNextItemBitmask = 0;
                break;
            }
            if (fNextItemBitmask == DumpExportReference::kNaturalLanguagesBitmask) {
                
                _DumpExportReferenceNaturalLanguageListStackedDumpExportReferenceJsonListener* nextListener =
                    new _DumpExportReferenceNaturalLanguageListStackedDumpExportReferenceJsonListener(
                        _DumpExportReferenceStackedDumpExportReferenceJsonListener::WithNaturalLanguagesCallback,
                        &fBuilder,
                        fMainListener,
                        this);
                
                Push(nextListener);
                fNextItemBitmask = 0;
                break;
            }
            if (fNextItemBitmask == DumpExportReference::kPkgCategoriesBitmask) {
                
                _DumpExportReferencePkgCategoryListStackedDumpExportReferenceJsonListener* nextListener =
                    new _DumpExportReferencePkgCategoryListStackedDumpExportReferenceJsonListener(
                        _DumpExportReferenceStackedDumpExportReferenceJsonListener::WithPkgCategoriesCallback,
                        &fBuilder,
                        fMainListener,
                        this);
                
                Push(nextListener);
                fNextItemBitmask = 0;
                break;
            }
            if (fNextItemBitmask == DumpExportReference::kUserRatingStabilitiesBitmask) {
                
                _DumpExportReferenceUserRatingStabilityListStackedDumpExportReferenceJsonListener* nextListener =
                    new _DumpExportReferenceUserRatingStabilityListStackedDumpExportReferenceJsonListener(
                        _DumpExportReferenceStackedDumpExportReferenceJsonListener::WithUserRatingStabilitiesCallback,
                        &fBuilder,
                        fMainListener,
                        this);
                
                Push(nextListener);
                fNextItemBitmask = 0;
                break;
            }

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _AbstractStackedDumpExportReferenceJsonListener* nextListener
                = new _GeneralNoOpArrayStackedDumpExportReferenceJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
    }

    return ErrorStatus() == B_OK;
}


_DumpExportReferenceListStackedDumpExportReferenceJsonListener::_DumpExportReferenceListStackedDumpExportReferenceJsonListener(
    bool (*callback)(void* context, const std::vector<DumpExportReferenceRef>& values),
    void* callbackContext,
    AbstractMainDumpExportReferenceJsonListener* mainListener,
    _AbstractStackedDumpExportReferenceJsonListener* parent)
    :
    _AbstractStackedDumpExportReferenceJsonListener(mainListener, parent),
    fAccumulator(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportReferenceListStackedDumpExportReferenceJsonListener::~_DumpExportReferenceListStackedDumpExportReferenceJsonListener()
{
}


bool
_DumpExportReferenceListStackedDumpExportReferenceJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fAccumulator);
    return _AbstractStackedDumpExportReferenceJsonListener::Pop() && callbackResult;
}


/*static*/ bool
_DumpExportReferenceListStackedDumpExportReferenceJsonListener::AddItemCallback(void* context, const DumpExportReferenceRef value)
{
    std::vector<DumpExportReferenceRef>* accumulator = static_cast<std::vector<DumpExportReferenceRef>*>(context);
    accumulator->push_back(value);
    return true;
}


bool
_DumpExportReferenceListStackedDumpExportReferenceJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        case B_JSON_OBJECT_START:
        {
            _DumpExportReferenceStackedDumpExportReferenceJsonListener* nextListener =
                new _DumpExportReferenceStackedDumpExportReferenceJsonListener(
                    AddItemCallback,
                    &fAccumulator,
                    fMainListener,
                    this);
            Push(nextListener);
            break;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE,
                "illegal state - unexpected json event parsing an array of DumpExportReference");
            break;
    }

    return ErrorStatus() == B_OK;
}


void
_DumpExportReferenceListStackedDumpExportReferenceJsonListener::Clear()
{
    _AbstractStackedDumpExportReferenceJsonListener::Clear();
    fAccumulator.clear();
}


_BulkContainerStackedDumpExportReferenceJsonListener::_BulkContainerStackedDumpExportReferenceJsonListener(
    AbstractMainDumpExportReferenceJsonListener* mainListener, _AbstractStackedDumpExportReferenceJsonListener* parent,
    DumpExportReferenceListener* itemListener)
:
_AbstractStackedDumpExportReferenceJsonListener(mainListener, parent)
{
    fItemListener = itemListener;
}


_BulkContainerStackedDumpExportReferenceJsonListener::~_BulkContainerStackedDumpExportReferenceJsonListener()
{
}


bool
_BulkContainerStackedDumpExportReferenceJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE, "illegal state - unexpected end of array");
            break;
        case B_JSON_OBJECT_NAME:
            fNextItemIsItems = (0 == strcmp(event.Content(), "items"));
            break;
        case B_JSON_OBJECT_START:
            Push(new _GeneralNoOpObjectStackedDumpExportReferenceJsonListener(fMainListener, this));
            fNextItemIsItems = false;
            break;
        case B_JSON_ARRAY_START:
            if (fNextItemIsItems)
                Push(new _BulkContainerItemsStackedDumpExportReferenceJsonListener(fMainListener, this, fItemListener));
            else
                Push(new _GeneralNoOpArrayStackedDumpExportReferenceJsonListener(fMainListener, this));
            break;
        case B_JSON_OBJECT_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        default:
                // ignore any other fields
            fNextItemIsItems = false;
            break;
    }

    return ErrorStatus() == B_OK;
}


void
_BulkContainerStackedDumpExportReferenceJsonListener::Clear()
{
    _AbstractStackedDumpExportReferenceJsonListener::Clear();
    fNextItemIsItems = false;
}


_BulkContainerItemsStackedDumpExportReferenceJsonListener::_BulkContainerItemsStackedDumpExportReferenceJsonListener(
    AbstractMainDumpExportReferenceJsonListener* mainListener, _AbstractStackedDumpExportReferenceJsonListener* parent,
    DumpExportReferenceListener* itemListener)
    :
    _AbstractStackedDumpExportReferenceJsonListener(mainListener, parent),
    fItemListener(itemListener)
{
}


_BulkContainerItemsStackedDumpExportReferenceJsonListener::~_BulkContainerItemsStackedDumpExportReferenceJsonListener()
{
}


bool
_BulkContainerItemsStackedDumpExportReferenceJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_OBJECT_START:
            Push(new _DumpExportReferenceStackedDumpExportReferenceJsonListener(
                _BulkContainerItemsStackedDumpExportReferenceJsonListener::NotifyListenerCallback,
                fItemListener,
                fMainListener,
                this
            ));
            break;
        case B_JSON_ARRAY_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE, "illegal state - unexpected json event");
            break;
    }

    return ErrorStatus() == B_OK;
}


/*static*/ bool
_BulkContainerItemsStackedDumpExportReferenceJsonListener::NotifyListenerCallback(void* context, const DumpExportReferenceRef value)
{
    DumpExportReferenceListener* listener = static_cast<DumpExportReferenceListener*>(context);
    return listener->Handle(value);
}


bool
_BulkContainerItemsStackedDumpExportReferenceJsonListener::WillPop()
{
    fItemListener->Complete();
    return true;
}


// #pragma mark - implementations for the main listeners


AbstractMainDumpExportReferenceJsonListener::AbstractMainDumpExportReferenceJsonListener()
{
    fStackedListener = NULL;
    fErrorStatus = B_OK;
}


AbstractMainDumpExportReferenceJsonListener::~AbstractMainDumpExportReferenceJsonListener()
{
}


void
AbstractMainDumpExportReferenceJsonListener::HandleError(status_t status, int32 line, const char* message)
{
    if (message != NULL) {
        fprintf(stderr, "an error has arisen processing json for 'DumpExportReference'; %s\\n", message);
    } else {
        fprintf(stderr, "an error has arisen processing json for 'DumpExportReference'\\n");
    }
    fErrorStatus = status;
}


void
AbstractMainDumpExportReferenceJsonListener::Complete()
{
}


status_t
AbstractMainDumpExportReferenceJsonListener::ErrorStatus()
{
    return fErrorStatus;
}

void
AbstractMainDumpExportReferenceJsonListener::SetStackedListener(
    _AbstractStackedDumpExportReferenceJsonListener* stackedListener)
{
    fStackedListener = stackedListener;
}


SingleDumpExportReferenceJsonListener::SingleDumpExportReferenceJsonListener()
    :
    AbstractMainDumpExportReferenceJsonListener(),
    fResult()
{
}


SingleDumpExportReferenceJsonListener::~SingleDumpExportReferenceJsonListener()
{
}


bool
SingleDumpExportReferenceJsonListener::Handle(const BJsonEvent& event)
{
    if (fErrorStatus != B_OK)
       return false;

    if (fStackedListener != NULL)
        return fStackedListener->Handle(event);

    switch (event.EventType()) {
        case B_JSON_OBJECT_START:
        {
            _DumpExportReferenceStackedDumpExportReferenceJsonListener* nextListener
                = new _DumpExportReferenceStackedDumpExportReferenceJsonListener(
                    SingleDumpExportReferenceJsonListener::WithResultCallback,
                    &fResult,
                    this,
                    NULL);
            SetStackedListener(nextListener);
            break;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE,
                "illegal state - unexpected json event parsing top level for DumpExportReference");
            break;
    }

    return ErrorStatus() == B_OK;
}


/*static*/ bool
SingleDumpExportReferenceJsonListener::WithResultCallback(void* context, const DumpExportReferenceRef value)
{
    DumpExportReferenceRef* ref = static_cast<DumpExportReferenceRef*>(context);
    if (value.IsSet())
        ref->SetTo(value.Get(), false);
    else
        ref->Unset();
    return true;
}


DumpExportReferenceRef
SingleDumpExportReferenceJsonListener::Result()
{
    return fResult;
}


BulkContainerDumpExportReferenceJsonListener::BulkContainerDumpExportReferenceJsonListener(
    DumpExportReferenceListener* itemListener) : AbstractMainDumpExportReferenceJsonListener()
{
    fItemListener = itemListener;
}


BulkContainerDumpExportReferenceJsonListener::~BulkContainerDumpExportReferenceJsonListener()
{
}


bool
BulkContainerDumpExportReferenceJsonListener::Handle(const BJsonEvent& event)
{
    if (fErrorStatus != B_OK)
       return false;

    if (fStackedListener != NULL)
        return fStackedListener->Handle(event);

    switch (event.EventType()) {
        case B_JSON_OBJECT_START:
        {
            _BulkContainerStackedDumpExportReferenceJsonListener* nextListener =
                new _BulkContainerStackedDumpExportReferenceJsonListener(this, NULL, fItemListener);
            SetStackedListener(nextListener);
            return true;
            break;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE,
                "illegal state - unexpected json event parsing top level for _BulkContainerStackedDumpExportReferenceJsonListener");
            break;
    }

    return ErrorStatus() == B_OK;
}