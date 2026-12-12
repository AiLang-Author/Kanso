/*
 * Generated Listener Object for DumpExportRepositoryJsonListener.cpp
 */

#include "DumpExportRepositoryJsonListener.h"

#include <ObjectList.h>

#include <stdio.h>

// #pragma mark - private interfaces for the stacked listeners


/*! This class is the top level of the stacked listeners.  The stack structure
    is maintained in a linked list and sub-classes implement specific behaviors
    depending where in the parse tree the stacked listener is working at.
*/
class _AbstractStackedDumpExportRepositoryJsonListener : public BJsonEventListener {
public:
    _AbstractStackedDumpExportRepositoryJsonListener(
        AbstractMainDumpExportRepositoryJsonListener* mainListener,
        _AbstractStackedDumpExportRepositoryJsonListener* parent);
    ~_AbstractStackedDumpExportRepositoryJsonListener();

    void HandleError(status_t status, int32 line, const char* message);
    void Complete();

    status_t ErrorStatus();

    _AbstractStackedDumpExportRepositoryJsonListener* Parent();

    virtual bool WillPop();

    virtual void Clear();

protected:
    AbstractMainDumpExportRepositoryJsonListener* fMainListener;

    virtual bool Pop();

    void Push(_AbstractStackedDumpExportRepositoryJsonListener* stackedListener);

private:
    _AbstractStackedDumpExportRepositoryJsonListener* fParent;
};


/*! This implementation of the listener will consume data from the array and
    discard it.
*/
class _GeneralNoOpArrayStackedDumpExportRepositoryJsonListener : public _AbstractStackedDumpExportRepositoryJsonListener {
public:
    _GeneralNoOpArrayStackedDumpExportRepositoryJsonListener(
        AbstractMainDumpExportRepositoryJsonListener* mainListener,
        _AbstractStackedDumpExportRepositoryJsonListener* parent);
    ~_GeneralNoOpArrayStackedDumpExportRepositoryJsonListener();

    bool Handle(const BJsonEvent& event);
};


class _GeneralNoOpObjectStackedDumpExportRepositoryJsonListener : public _AbstractStackedDumpExportRepositoryJsonListener {
public:
    _GeneralNoOpObjectStackedDumpExportRepositoryJsonListener(
        AbstractMainDumpExportRepositoryJsonListener* mainListener,
        _AbstractStackedDumpExportRepositoryJsonListener* parent);
    ~_GeneralNoOpObjectStackedDumpExportRepositoryJsonListener();

    bool Handle(const BJsonEvent& event);
};


/*! Sometimes attributes of objects are able to be arrays of strings.  This
    listener will parse and return the array of strings.
*/

class _StringListStackedDumpExportRepositoryJsonListener : public _AbstractStackedDumpExportRepositoryJsonListener {
public:
    _StringListStackedDumpExportRepositoryJsonListener(
        bool (*callback)(void* context, const std::vector<BString>& values),
        void* callbackContext,
        AbstractMainDumpExportRepositoryJsonListener* mainListener,
        _AbstractStackedDumpExportRepositoryJsonListener* parent);
    ~_StringListStackedDumpExportRepositoryJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

protected:
    bool Pop();

protected:
    std::vector<BString> fAccumulator;
    bool (*fCallback)(void* context, const std::vector<BString>& values);
    void* fCallbackContext;
};


class _DumpExportRepositorySourceMirrorStackedDumpExportRepositoryJsonListener : public _AbstractStackedDumpExportRepositoryJsonListener {
public:
    _DumpExportRepositorySourceMirrorStackedDumpExportRepositoryJsonListener(
        bool (*callback)(void* context, const DumpExportRepositorySourceMirrorRef ref),
        void* callbackContext,
        AbstractMainDumpExportRepositoryJsonListener* mainListener,
        _AbstractStackedDumpExportRepositoryJsonListener* parent);
    ~_DumpExportRepositorySourceMirrorStackedDumpExportRepositoryJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();



protected:
    bool Pop();

protected:
    DumpExportRepositorySourceMirrorBuilder fBuilder;
    uint16 fNextItemBitmask;
    bool (*fCallback)(void* context, const DumpExportRepositorySourceMirrorRef ref);
    void* fCallbackContext;
};

class _DumpExportRepositorySourceMirrorListStackedDumpExportRepositoryJsonListener : public _AbstractStackedDumpExportRepositoryJsonListener {
public:
    _DumpExportRepositorySourceMirrorListStackedDumpExportRepositoryJsonListener(
        bool (*callback)(void* context, const std::vector<DumpExportRepositorySourceMirrorRef>& values),
        void* callbackContext,
        AbstractMainDumpExportRepositoryJsonListener* mainListener,
        _AbstractStackedDumpExportRepositoryJsonListener* parent);
    ~_DumpExportRepositorySourceMirrorListStackedDumpExportRepositoryJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

    static bool AddItemCallback(void* target, const DumpExportRepositorySourceMirrorRef value);

protected:
    bool Pop();

private:
    std::vector<DumpExportRepositorySourceMirrorRef> fAccumulator;
    bool (*fCallback)(void* context, const std::vector<DumpExportRepositorySourceMirrorRef>& values);
    void* fCallbackContext;
};


class _DumpExportRepositorySourceStackedDumpExportRepositoryJsonListener : public _AbstractStackedDumpExportRepositoryJsonListener {
public:
    _DumpExportRepositorySourceStackedDumpExportRepositoryJsonListener(
        bool (*callback)(void* context, const DumpExportRepositorySourceRef ref),
        void* callbackContext,
        AbstractMainDumpExportRepositoryJsonListener* mainListener,
        _AbstractStackedDumpExportRepositoryJsonListener* parent);
    ~_DumpExportRepositorySourceStackedDumpExportRepositoryJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

    static bool WithExtraIdentifiersCallback(void* context, const std::vector<BString>& value);
    static bool WithRepositorySourceMirrorsCallback(void* context, const std::vector<DumpExportRepositorySourceMirrorRef>& value);


protected:
    bool Pop();

protected:
    DumpExportRepositorySourceBuilder fBuilder;
    uint16 fNextItemBitmask;
    bool (*fCallback)(void* context, const DumpExportRepositorySourceRef ref);
    void* fCallbackContext;
};

class _DumpExportRepositorySourceListStackedDumpExportRepositoryJsonListener : public _AbstractStackedDumpExportRepositoryJsonListener {
public:
    _DumpExportRepositorySourceListStackedDumpExportRepositoryJsonListener(
        bool (*callback)(void* context, const std::vector<DumpExportRepositorySourceRef>& values),
        void* callbackContext,
        AbstractMainDumpExportRepositoryJsonListener* mainListener,
        _AbstractStackedDumpExportRepositoryJsonListener* parent);
    ~_DumpExportRepositorySourceListStackedDumpExportRepositoryJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

    static bool AddItemCallback(void* target, const DumpExportRepositorySourceRef value);

protected:
    bool Pop();

private:
    std::vector<DumpExportRepositorySourceRef> fAccumulator;
    bool (*fCallback)(void* context, const std::vector<DumpExportRepositorySourceRef>& values);
    void* fCallbackContext;
};


class _DumpExportRepositoryStackedDumpExportRepositoryJsonListener : public _AbstractStackedDumpExportRepositoryJsonListener {
public:
    _DumpExportRepositoryStackedDumpExportRepositoryJsonListener(
        bool (*callback)(void* context, const DumpExportRepositoryRef ref),
        void* callbackContext,
        AbstractMainDumpExportRepositoryJsonListener* mainListener,
        _AbstractStackedDumpExportRepositoryJsonListener* parent);
    ~_DumpExportRepositoryStackedDumpExportRepositoryJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

    static bool WithRepositorySourcesCallback(void* context, const std::vector<DumpExportRepositorySourceRef>& value);


protected:
    bool Pop();

protected:
    DumpExportRepositoryBuilder fBuilder;
    uint16 fNextItemBitmask;
    bool (*fCallback)(void* context, const DumpExportRepositoryRef ref);
    void* fCallbackContext;
};

class _DumpExportRepositoryListStackedDumpExportRepositoryJsonListener : public _AbstractStackedDumpExportRepositoryJsonListener {
public:
    _DumpExportRepositoryListStackedDumpExportRepositoryJsonListener(
        bool (*callback)(void* context, const std::vector<DumpExportRepositoryRef>& values),
        void* callbackContext,
        AbstractMainDumpExportRepositoryJsonListener* mainListener,
        _AbstractStackedDumpExportRepositoryJsonListener* parent);
    ~_DumpExportRepositoryListStackedDumpExportRepositoryJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

    static bool AddItemCallback(void* target, const DumpExportRepositoryRef value);

protected:
    bool Pop();

private:
    std::vector<DumpExportRepositoryRef> fAccumulator;
    bool (*fCallback)(void* context, const std::vector<DumpExportRepositoryRef>& values);
    void* fCallbackContext;
};



class _BulkContainerStackedDumpExportRepositoryJsonListener : public _AbstractStackedDumpExportRepositoryJsonListener {
public:
    _BulkContainerStackedDumpExportRepositoryJsonListener(
        AbstractMainDumpExportRepositoryJsonListener* mainListener,
        _AbstractStackedDumpExportRepositoryJsonListener* parent,
        DumpExportRepositoryListener* itemListener);
    ~_BulkContainerStackedDumpExportRepositoryJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

private:
    bool fNextItemIsItems;
    DumpExportRepositoryListener* fItemListener;
};


class _BulkContainerItemsStackedDumpExportRepositoryJsonListener : public _AbstractStackedDumpExportRepositoryJsonListener {
public:
    _BulkContainerItemsStackedDumpExportRepositoryJsonListener(
        AbstractMainDumpExportRepositoryJsonListener* mainListener,
        _AbstractStackedDumpExportRepositoryJsonListener* parent,
        DumpExportRepositoryListener* itemListener);
    ~_BulkContainerItemsStackedDumpExportRepositoryJsonListener();

    bool Handle(const BJsonEvent& event);
    bool WillPop();

    static bool NotifyListenerCallback(void* context, const DumpExportRepositoryRef value);

private:
    DumpExportRepositoryListener* fItemListener;
};


// #pragma mark - implementations for the stacked listeners


_AbstractStackedDumpExportRepositoryJsonListener::_AbstractStackedDumpExportRepositoryJsonListener (
    AbstractMainDumpExportRepositoryJsonListener* mainListener,
    _AbstractStackedDumpExportRepositoryJsonListener* parent)
{
    fMainListener = mainListener;
    fParent = parent;
}


_AbstractStackedDumpExportRepositoryJsonListener::~_AbstractStackedDumpExportRepositoryJsonListener()
{
}


void
_AbstractStackedDumpExportRepositoryJsonListener::HandleError(status_t status, int32 line, const char* message)
{
    fMainListener->HandleError(status, line, message);
}


void
_AbstractStackedDumpExportRepositoryJsonListener::Complete()
{
   fMainListener->Complete();
}


status_t
_AbstractStackedDumpExportRepositoryJsonListener::ErrorStatus()
{
    return fMainListener->ErrorStatus();
}


_AbstractStackedDumpExportRepositoryJsonListener*
_AbstractStackedDumpExportRepositoryJsonListener::Parent()
{
    return fParent;
}


void
_AbstractStackedDumpExportRepositoryJsonListener::Push(_AbstractStackedDumpExportRepositoryJsonListener* stackedListener)
{
    fMainListener->SetStackedListener(stackedListener);
}


bool
_AbstractStackedDumpExportRepositoryJsonListener::WillPop()
{
    return true;
}


bool
_AbstractStackedDumpExportRepositoryJsonListener::Pop()
{
    bool result = WillPop();
    fMainListener->SetStackedListener(fParent);
    return result;
}


void
_AbstractStackedDumpExportRepositoryJsonListener::Clear()
{
}


_GeneralNoOpObjectStackedDumpExportRepositoryJsonListener::_GeneralNoOpObjectStackedDumpExportRepositoryJsonListener(
    AbstractMainDumpExportRepositoryJsonListener* mainListener,
    _AbstractStackedDumpExportRepositoryJsonListener* parent)
    :
    _AbstractStackedDumpExportRepositoryJsonListener(mainListener, parent)
{
}

_GeneralNoOpObjectStackedDumpExportRepositoryJsonListener::~_GeneralNoOpObjectStackedDumpExportRepositoryJsonListener()
{
}

bool
_GeneralNoOpObjectStackedDumpExportRepositoryJsonListener::Handle(const BJsonEvent& event)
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
            Push(new _GeneralNoOpObjectStackedDumpExportRepositoryJsonListener(fMainListener, this));
            break;
        case B_JSON_ARRAY_START:
            Push(new _GeneralNoOpArrayStackedDumpExportRepositoryJsonListener(fMainListener, this));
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

_GeneralNoOpArrayStackedDumpExportRepositoryJsonListener::_GeneralNoOpArrayStackedDumpExportRepositoryJsonListener(
    AbstractMainDumpExportRepositoryJsonListener* mainListener,
    _AbstractStackedDumpExportRepositoryJsonListener* parent)
    :
    _AbstractStackedDumpExportRepositoryJsonListener(mainListener, parent)
{
}

_GeneralNoOpArrayStackedDumpExportRepositoryJsonListener::~_GeneralNoOpArrayStackedDumpExportRepositoryJsonListener()
{
}

bool
_GeneralNoOpArrayStackedDumpExportRepositoryJsonListener::Handle(const BJsonEvent& event)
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
            Push(new _GeneralNoOpObjectStackedDumpExportRepositoryJsonListener(fMainListener, this));
            break;
        case B_JSON_ARRAY_START:
            Push(new _GeneralNoOpArrayStackedDumpExportRepositoryJsonListener(fMainListener, this));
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

_StringListStackedDumpExportRepositoryJsonListener::_StringListStackedDumpExportRepositoryJsonListener(
    bool (*callback)(void* context, const std::vector<BString>& values),
    void* callbackContext,
    AbstractMainDumpExportRepositoryJsonListener* mainListener,
    _AbstractStackedDumpExportRepositoryJsonListener* parent)
    :
    _AbstractStackedDumpExportRepositoryJsonListener(mainListener, parent),
    fAccumulator(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_StringListStackedDumpExportRepositoryJsonListener::~_StringListStackedDumpExportRepositoryJsonListener()
{
}


bool
_StringListStackedDumpExportRepositoryJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fAccumulator);
    return _AbstractStackedDumpExportRepositoryJsonListener::Pop() && callbackResult;
}


void
_StringListStackedDumpExportRepositoryJsonListener::Clear()
{
    _AbstractStackedDumpExportRepositoryJsonListener::Clear();
    fAccumulator.clear();
}


bool
_StringListStackedDumpExportRepositoryJsonListener::Handle(const BJsonEvent& event)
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


_DumpExportRepositorySourceMirrorStackedDumpExportRepositoryJsonListener::_DumpExportRepositorySourceMirrorStackedDumpExportRepositoryJsonListener(
    bool (*callback)(void* context, const DumpExportRepositorySourceMirrorRef ref),
    void* callbackContext,
    AbstractMainDumpExportRepositoryJsonListener* mainListener,
    _AbstractStackedDumpExportRepositoryJsonListener* parent)
    :
    _AbstractStackedDumpExportRepositoryJsonListener(mainListener, parent),
    fBuilder(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportRepositorySourceMirrorStackedDumpExportRepositoryJsonListener::~_DumpExportRepositorySourceMirrorStackedDumpExportRepositoryJsonListener()
{
}


bool
_DumpExportRepositorySourceMirrorStackedDumpExportRepositoryJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fBuilder.BuildRef());
    return _AbstractStackedDumpExportRepositoryJsonListener::Pop() && callbackResult;
}



void
_DumpExportRepositorySourceMirrorStackedDumpExportRepositoryJsonListener::Clear()
{
    _AbstractStackedDumpExportRepositoryJsonListener::Clear();
    fBuilder.Clear();
    fNextItemBitmask = 0;
}


bool
_DumpExportRepositorySourceMirrorStackedDumpExportRepositoryJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE, "illegal state - unexpected start of array");
            break;
        case B_JSON_OBJECT_NAME:
            fNextItemBitmask = 0;
            if (0 == strcmp(event.Content(), "baseUrl"))
                fNextItemBitmask = DumpExportRepositorySourceMirror::kBaseUrlBitmask;
            if (0 == strcmp(event.Content(), "countryCode"))
                fNextItemBitmask = DumpExportRepositorySourceMirror::kCountryCodeBitmask;
            if (0 == strcmp(event.Content(), "description"))
                fNextItemBitmask = DumpExportRepositorySourceMirror::kDescriptionBitmask;
            if (0 == strcmp(event.Content(), "isPrimary"))
                fNextItemBitmask = DumpExportRepositorySourceMirror::kIsPrimaryBitmask;

            break;
        case B_JSON_OBJECT_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        case B_JSON_STRING:
        {
            if (fNextItemBitmask == DumpExportRepositorySourceMirror::kBaseUrlBitmask)
                fBuilder.WithBaseUrl(event.Content());
            if (fNextItemBitmask == DumpExportRepositorySourceMirror::kCountryCodeBitmask)
                fBuilder.WithCountryCode(event.Content());
            if (fNextItemBitmask == DumpExportRepositorySourceMirror::kDescriptionBitmask)
                fBuilder.WithDescription(event.Content());

            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_TRUE:
            if (fNextItemBitmask == DumpExportRepositorySourceMirror::kIsPrimaryBitmask)
                fBuilder.WithIsPrimary(true);

            fNextItemBitmask = 0;
            break;
        case B_JSON_FALSE:



            if (fNextItemBitmask == DumpExportRepositorySourceMirror::kIsPrimaryBitmask)
                fBuilder.WithIsPrimary(false);


            fNextItemBitmask = 0;
            break;
        case B_JSON_NULL:
        {
            if (fNextItemBitmask == DumpExportRepositorySourceMirror::kBaseUrlBitmask)
                fBuilder.WithoutBaseUrl();
            if (fNextItemBitmask == DumpExportRepositorySourceMirror::kCountryCodeBitmask)
                fBuilder.WithoutCountryCode();
            if (fNextItemBitmask == DumpExportRepositorySourceMirror::kDescriptionBitmask)
                fBuilder.WithoutDescription();
            if (fNextItemBitmask == DumpExportRepositorySourceMirror::kIsPrimaryBitmask)
                fBuilder.WithoutIsPrimary();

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
            _GeneralNoOpObjectStackedDumpExportRepositoryJsonListener* nextListener
                = new _GeneralNoOpObjectStackedDumpExportRepositoryJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_ARRAY_START:
        {

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _AbstractStackedDumpExportRepositoryJsonListener* nextListener
                = new _GeneralNoOpArrayStackedDumpExportRepositoryJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
    }

    return ErrorStatus() == B_OK;
}


_DumpExportRepositorySourceMirrorListStackedDumpExportRepositoryJsonListener::_DumpExportRepositorySourceMirrorListStackedDumpExportRepositoryJsonListener(
    bool (*callback)(void* context, const std::vector<DumpExportRepositorySourceMirrorRef>& values),
    void* callbackContext,
    AbstractMainDumpExportRepositoryJsonListener* mainListener,
    _AbstractStackedDumpExportRepositoryJsonListener* parent)
    :
    _AbstractStackedDumpExportRepositoryJsonListener(mainListener, parent),
    fAccumulator(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportRepositorySourceMirrorListStackedDumpExportRepositoryJsonListener::~_DumpExportRepositorySourceMirrorListStackedDumpExportRepositoryJsonListener()
{
}


bool
_DumpExportRepositorySourceMirrorListStackedDumpExportRepositoryJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fAccumulator);
    return _AbstractStackedDumpExportRepositoryJsonListener::Pop() && callbackResult;
}


/*static*/ bool
_DumpExportRepositorySourceMirrorListStackedDumpExportRepositoryJsonListener::AddItemCallback(void* context, const DumpExportRepositorySourceMirrorRef value)
{
    std::vector<DumpExportRepositorySourceMirrorRef>* accumulator = static_cast<std::vector<DumpExportRepositorySourceMirrorRef>*>(context);
    accumulator->push_back(value);
    return true;
}


bool
_DumpExportRepositorySourceMirrorListStackedDumpExportRepositoryJsonListener::Handle(const BJsonEvent& event)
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
            _DumpExportRepositorySourceMirrorStackedDumpExportRepositoryJsonListener* nextListener =
                new _DumpExportRepositorySourceMirrorStackedDumpExportRepositoryJsonListener(
                    AddItemCallback,
                    &fAccumulator,
                    fMainListener,
                    this);
            Push(nextListener);
            break;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE,
                "illegal state - unexpected json event parsing an array of DumpExportRepositorySourceMirror");
            break;
    }

    return ErrorStatus() == B_OK;
}


void
_DumpExportRepositorySourceMirrorListStackedDumpExportRepositoryJsonListener::Clear()
{
    _AbstractStackedDumpExportRepositoryJsonListener::Clear();
    fAccumulator.clear();
}

_DumpExportRepositorySourceStackedDumpExportRepositoryJsonListener::_DumpExportRepositorySourceStackedDumpExportRepositoryJsonListener(
    bool (*callback)(void* context, const DumpExportRepositorySourceRef ref),
    void* callbackContext,
    AbstractMainDumpExportRepositoryJsonListener* mainListener,
    _AbstractStackedDumpExportRepositoryJsonListener* parent)
    :
    _AbstractStackedDumpExportRepositoryJsonListener(mainListener, parent),
    fBuilder(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportRepositorySourceStackedDumpExportRepositoryJsonListener::~_DumpExportRepositorySourceStackedDumpExportRepositoryJsonListener()
{
}


bool
_DumpExportRepositorySourceStackedDumpExportRepositoryJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fBuilder.BuildRef());
    return _AbstractStackedDumpExportRepositoryJsonListener::Pop() && callbackResult;
}
/*static*/ bool
_DumpExportRepositorySourceStackedDumpExportRepositoryJsonListener::WithExtraIdentifiersCallback(void* context, const std::vector<BString>& value)
{
    DumpExportRepositorySourceBuilder* builder = static_cast<DumpExportRepositorySourceBuilder*>(context);
    builder->WithExtraIdentifiers(value);
    return true;
}
/*static*/ bool
_DumpExportRepositorySourceStackedDumpExportRepositoryJsonListener::WithRepositorySourceMirrorsCallback(void* context, const std::vector<DumpExportRepositorySourceMirrorRef>& value)
{
    DumpExportRepositorySourceBuilder* builder = static_cast<DumpExportRepositorySourceBuilder*>(context);
    builder->WithRepositorySourceMirrors(value);
    return true;
}



void
_DumpExportRepositorySourceStackedDumpExportRepositoryJsonListener::Clear()
{
    _AbstractStackedDumpExportRepositoryJsonListener::Clear();
    fBuilder.Clear();
    fNextItemBitmask = 0;
}


bool
_DumpExportRepositorySourceStackedDumpExportRepositoryJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE, "illegal state - unexpected start of array");
            break;
        case B_JSON_OBJECT_NAME:
            fNextItemBitmask = 0;
            if (0 == strcmp(event.Content(), "architectureCode"))
                fNextItemBitmask = DumpExportRepositorySource::kArchitectureCodeBitmask;
            if (0 == strcmp(event.Content(), "code"))
                fNextItemBitmask = DumpExportRepositorySource::kCodeBitmask;
            if (0 == strcmp(event.Content(), "extraIdentifiers"))
                fNextItemBitmask = DumpExportRepositorySource::kExtraIdentifiersBitmask;
            if (0 == strcmp(event.Content(), "identifier"))
                fNextItemBitmask = DumpExportRepositorySource::kIdentifierBitmask;
            if (0 == strcmp(event.Content(), "repoInfoUrl"))
                fNextItemBitmask = DumpExportRepositorySource::kRepoInfoUrlBitmask;
            if (0 == strcmp(event.Content(), "repositorySourceMirrors"))
                fNextItemBitmask = DumpExportRepositorySource::kRepositorySourceMirrorsBitmask;

            break;
        case B_JSON_OBJECT_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        case B_JSON_STRING:
        {
            if (fNextItemBitmask == DumpExportRepositorySource::kArchitectureCodeBitmask)
                fBuilder.WithArchitectureCode(event.Content());
            if (fNextItemBitmask == DumpExportRepositorySource::kCodeBitmask)
                fBuilder.WithCode(event.Content());
            if (fNextItemBitmask == DumpExportRepositorySource::kIdentifierBitmask)
                fBuilder.WithIdentifier(event.Content());
            if (fNextItemBitmask == DumpExportRepositorySource::kRepoInfoUrlBitmask)
                fBuilder.WithRepoInfoUrl(event.Content());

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
            if (fNextItemBitmask == DumpExportRepositorySource::kArchitectureCodeBitmask)
                fBuilder.WithoutArchitectureCode();
            if (fNextItemBitmask == DumpExportRepositorySource::kCodeBitmask)
                fBuilder.WithoutCode();
            if (fNextItemBitmask == DumpExportRepositorySource::kIdentifierBitmask)
                fBuilder.WithoutIdentifier();
            if (fNextItemBitmask == DumpExportRepositorySource::kRepoInfoUrlBitmask)
                fBuilder.WithoutRepoInfoUrl();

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
            _GeneralNoOpObjectStackedDumpExportRepositoryJsonListener* nextListener
                = new _GeneralNoOpObjectStackedDumpExportRepositoryJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_ARRAY_START:
        {
            if (fNextItemBitmask == DumpExportRepositorySource::kExtraIdentifiersBitmask) {
                
                _StringListStackedDumpExportRepositoryJsonListener* nextListener = new _StringListStackedDumpExportRepositoryJsonListener(
                    _DumpExportRepositorySourceStackedDumpExportRepositoryJsonListener::WithExtraIdentifiersCallback,
                    &fBuilder,
                    fMainListener,
                    this);
                
                Push(nextListener);
                fNextItemBitmask = 0;
                break;
            }
            if (fNextItemBitmask == DumpExportRepositorySource::kRepositorySourceMirrorsBitmask) {
                
                _DumpExportRepositorySourceMirrorListStackedDumpExportRepositoryJsonListener* nextListener =
                    new _DumpExportRepositorySourceMirrorListStackedDumpExportRepositoryJsonListener(
                        _DumpExportRepositorySourceStackedDumpExportRepositoryJsonListener::WithRepositorySourceMirrorsCallback,
                        &fBuilder,
                        fMainListener,
                        this);
                
                Push(nextListener);
                fNextItemBitmask = 0;
                break;
            }

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _AbstractStackedDumpExportRepositoryJsonListener* nextListener
                = new _GeneralNoOpArrayStackedDumpExportRepositoryJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
    }

    return ErrorStatus() == B_OK;
}


_DumpExportRepositorySourceListStackedDumpExportRepositoryJsonListener::_DumpExportRepositorySourceListStackedDumpExportRepositoryJsonListener(
    bool (*callback)(void* context, const std::vector<DumpExportRepositorySourceRef>& values),
    void* callbackContext,
    AbstractMainDumpExportRepositoryJsonListener* mainListener,
    _AbstractStackedDumpExportRepositoryJsonListener* parent)
    :
    _AbstractStackedDumpExportRepositoryJsonListener(mainListener, parent),
    fAccumulator(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportRepositorySourceListStackedDumpExportRepositoryJsonListener::~_DumpExportRepositorySourceListStackedDumpExportRepositoryJsonListener()
{
}


bool
_DumpExportRepositorySourceListStackedDumpExportRepositoryJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fAccumulator);
    return _AbstractStackedDumpExportRepositoryJsonListener::Pop() && callbackResult;
}


/*static*/ bool
_DumpExportRepositorySourceListStackedDumpExportRepositoryJsonListener::AddItemCallback(void* context, const DumpExportRepositorySourceRef value)
{
    std::vector<DumpExportRepositorySourceRef>* accumulator = static_cast<std::vector<DumpExportRepositorySourceRef>*>(context);
    accumulator->push_back(value);
    return true;
}


bool
_DumpExportRepositorySourceListStackedDumpExportRepositoryJsonListener::Handle(const BJsonEvent& event)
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
            _DumpExportRepositorySourceStackedDumpExportRepositoryJsonListener* nextListener =
                new _DumpExportRepositorySourceStackedDumpExportRepositoryJsonListener(
                    AddItemCallback,
                    &fAccumulator,
                    fMainListener,
                    this);
            Push(nextListener);
            break;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE,
                "illegal state - unexpected json event parsing an array of DumpExportRepositorySource");
            break;
    }

    return ErrorStatus() == B_OK;
}


void
_DumpExportRepositorySourceListStackedDumpExportRepositoryJsonListener::Clear()
{
    _AbstractStackedDumpExportRepositoryJsonListener::Clear();
    fAccumulator.clear();
}

_DumpExportRepositoryStackedDumpExportRepositoryJsonListener::_DumpExportRepositoryStackedDumpExportRepositoryJsonListener(
    bool (*callback)(void* context, const DumpExportRepositoryRef ref),
    void* callbackContext,
    AbstractMainDumpExportRepositoryJsonListener* mainListener,
    _AbstractStackedDumpExportRepositoryJsonListener* parent)
    :
    _AbstractStackedDumpExportRepositoryJsonListener(mainListener, parent),
    fBuilder(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportRepositoryStackedDumpExportRepositoryJsonListener::~_DumpExportRepositoryStackedDumpExportRepositoryJsonListener()
{
}


bool
_DumpExportRepositoryStackedDumpExportRepositoryJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fBuilder.BuildRef());
    return _AbstractStackedDumpExportRepositoryJsonListener::Pop() && callbackResult;
}
/*static*/ bool
_DumpExportRepositoryStackedDumpExportRepositoryJsonListener::WithRepositorySourcesCallback(void* context, const std::vector<DumpExportRepositorySourceRef>& value)
{
    DumpExportRepositoryBuilder* builder = static_cast<DumpExportRepositoryBuilder*>(context);
    builder->WithRepositorySources(value);
    return true;
}



void
_DumpExportRepositoryStackedDumpExportRepositoryJsonListener::Clear()
{
    _AbstractStackedDumpExportRepositoryJsonListener::Clear();
    fBuilder.Clear();
    fNextItemBitmask = 0;
}


bool
_DumpExportRepositoryStackedDumpExportRepositoryJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE, "illegal state - unexpected start of array");
            break;
        case B_JSON_OBJECT_NAME:
            fNextItemBitmask = 0;
            if (0 == strcmp(event.Content(), "code"))
                fNextItemBitmask = DumpExportRepository::kCodeBitmask;
            if (0 == strcmp(event.Content(), "description"))
                fNextItemBitmask = DumpExportRepository::kDescriptionBitmask;
            if (0 == strcmp(event.Content(), "informationUrl"))
                fNextItemBitmask = DumpExportRepository::kInformationUrlBitmask;
            if (0 == strcmp(event.Content(), "name"))
                fNextItemBitmask = DumpExportRepository::kNameBitmask;
            if (0 == strcmp(event.Content(), "repositorySources"))
                fNextItemBitmask = DumpExportRepository::kRepositorySourcesBitmask;

            break;
        case B_JSON_OBJECT_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        case B_JSON_STRING:
        {
            if (fNextItemBitmask == DumpExportRepository::kCodeBitmask)
                fBuilder.WithCode(event.Content());
            if (fNextItemBitmask == DumpExportRepository::kDescriptionBitmask)
                fBuilder.WithDescription(event.Content());
            if (fNextItemBitmask == DumpExportRepository::kInformationUrlBitmask)
                fBuilder.WithInformationUrl(event.Content());
            if (fNextItemBitmask == DumpExportRepository::kNameBitmask)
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
            if (fNextItemBitmask == DumpExportRepository::kCodeBitmask)
                fBuilder.WithoutCode();
            if (fNextItemBitmask == DumpExportRepository::kDescriptionBitmask)
                fBuilder.WithoutDescription();
            if (fNextItemBitmask == DumpExportRepository::kInformationUrlBitmask)
                fBuilder.WithoutInformationUrl();
            if (fNextItemBitmask == DumpExportRepository::kNameBitmask)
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
            _GeneralNoOpObjectStackedDumpExportRepositoryJsonListener* nextListener
                = new _GeneralNoOpObjectStackedDumpExportRepositoryJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_ARRAY_START:
        {
            if (fNextItemBitmask == DumpExportRepository::kRepositorySourcesBitmask) {
                
                _DumpExportRepositorySourceListStackedDumpExportRepositoryJsonListener* nextListener =
                    new _DumpExportRepositorySourceListStackedDumpExportRepositoryJsonListener(
                        _DumpExportRepositoryStackedDumpExportRepositoryJsonListener::WithRepositorySourcesCallback,
                        &fBuilder,
                        fMainListener,
                        this);
                
                Push(nextListener);
                fNextItemBitmask = 0;
                break;
            }

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _AbstractStackedDumpExportRepositoryJsonListener* nextListener
                = new _GeneralNoOpArrayStackedDumpExportRepositoryJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
    }

    return ErrorStatus() == B_OK;
}


_DumpExportRepositoryListStackedDumpExportRepositoryJsonListener::_DumpExportRepositoryListStackedDumpExportRepositoryJsonListener(
    bool (*callback)(void* context, const std::vector<DumpExportRepositoryRef>& values),
    void* callbackContext,
    AbstractMainDumpExportRepositoryJsonListener* mainListener,
    _AbstractStackedDumpExportRepositoryJsonListener* parent)
    :
    _AbstractStackedDumpExportRepositoryJsonListener(mainListener, parent),
    fAccumulator(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportRepositoryListStackedDumpExportRepositoryJsonListener::~_DumpExportRepositoryListStackedDumpExportRepositoryJsonListener()
{
}


bool
_DumpExportRepositoryListStackedDumpExportRepositoryJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fAccumulator);
    return _AbstractStackedDumpExportRepositoryJsonListener::Pop() && callbackResult;
}


/*static*/ bool
_DumpExportRepositoryListStackedDumpExportRepositoryJsonListener::AddItemCallback(void* context, const DumpExportRepositoryRef value)
{
    std::vector<DumpExportRepositoryRef>* accumulator = static_cast<std::vector<DumpExportRepositoryRef>*>(context);
    accumulator->push_back(value);
    return true;
}


bool
_DumpExportRepositoryListStackedDumpExportRepositoryJsonListener::Handle(const BJsonEvent& event)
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
            _DumpExportRepositoryStackedDumpExportRepositoryJsonListener* nextListener =
                new _DumpExportRepositoryStackedDumpExportRepositoryJsonListener(
                    AddItemCallback,
                    &fAccumulator,
                    fMainListener,
                    this);
            Push(nextListener);
            break;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE,
                "illegal state - unexpected json event parsing an array of DumpExportRepository");
            break;
    }

    return ErrorStatus() == B_OK;
}


void
_DumpExportRepositoryListStackedDumpExportRepositoryJsonListener::Clear()
{
    _AbstractStackedDumpExportRepositoryJsonListener::Clear();
    fAccumulator.clear();
}


_BulkContainerStackedDumpExportRepositoryJsonListener::_BulkContainerStackedDumpExportRepositoryJsonListener(
    AbstractMainDumpExportRepositoryJsonListener* mainListener, _AbstractStackedDumpExportRepositoryJsonListener* parent,
    DumpExportRepositoryListener* itemListener)
:
_AbstractStackedDumpExportRepositoryJsonListener(mainListener, parent)
{
    fItemListener = itemListener;
}


_BulkContainerStackedDumpExportRepositoryJsonListener::~_BulkContainerStackedDumpExportRepositoryJsonListener()
{
}


bool
_BulkContainerStackedDumpExportRepositoryJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE, "illegal state - unexpected end of array");
            break;
        case B_JSON_OBJECT_NAME:
            fNextItemIsItems = (0 == strcmp(event.Content(), "items"));
            break;
        case B_JSON_OBJECT_START:
            Push(new _GeneralNoOpObjectStackedDumpExportRepositoryJsonListener(fMainListener, this));
            fNextItemIsItems = false;
            break;
        case B_JSON_ARRAY_START:
            if (fNextItemIsItems)
                Push(new _BulkContainerItemsStackedDumpExportRepositoryJsonListener(fMainListener, this, fItemListener));
            else
                Push(new _GeneralNoOpArrayStackedDumpExportRepositoryJsonListener(fMainListener, this));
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
_BulkContainerStackedDumpExportRepositoryJsonListener::Clear()
{
    _AbstractStackedDumpExportRepositoryJsonListener::Clear();
    fNextItemIsItems = false;
}


_BulkContainerItemsStackedDumpExportRepositoryJsonListener::_BulkContainerItemsStackedDumpExportRepositoryJsonListener(
    AbstractMainDumpExportRepositoryJsonListener* mainListener, _AbstractStackedDumpExportRepositoryJsonListener* parent,
    DumpExportRepositoryListener* itemListener)
    :
    _AbstractStackedDumpExportRepositoryJsonListener(mainListener, parent),
    fItemListener(itemListener)
{
}


_BulkContainerItemsStackedDumpExportRepositoryJsonListener::~_BulkContainerItemsStackedDumpExportRepositoryJsonListener()
{
}


bool
_BulkContainerItemsStackedDumpExportRepositoryJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_OBJECT_START:
            Push(new _DumpExportRepositoryStackedDumpExportRepositoryJsonListener(
                _BulkContainerItemsStackedDumpExportRepositoryJsonListener::NotifyListenerCallback,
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
_BulkContainerItemsStackedDumpExportRepositoryJsonListener::NotifyListenerCallback(void* context, const DumpExportRepositoryRef value)
{
    DumpExportRepositoryListener* listener = static_cast<DumpExportRepositoryListener*>(context);
    return listener->Handle(value);
}


bool
_BulkContainerItemsStackedDumpExportRepositoryJsonListener::WillPop()
{
    fItemListener->Complete();
    return true;
}


// #pragma mark - implementations for the main listeners


AbstractMainDumpExportRepositoryJsonListener::AbstractMainDumpExportRepositoryJsonListener()
{
    fStackedListener = NULL;
    fErrorStatus = B_OK;
}


AbstractMainDumpExportRepositoryJsonListener::~AbstractMainDumpExportRepositoryJsonListener()
{
}


void
AbstractMainDumpExportRepositoryJsonListener::HandleError(status_t status, int32 line, const char* message)
{
    if (message != NULL) {
        fprintf(stderr, "an error has arisen processing json for 'DumpExportRepository'; %s\\n", message);
    } else {
        fprintf(stderr, "an error has arisen processing json for 'DumpExportRepository'\\n");
    }
    fErrorStatus = status;
}


void
AbstractMainDumpExportRepositoryJsonListener::Complete()
{
}


status_t
AbstractMainDumpExportRepositoryJsonListener::ErrorStatus()
{
    return fErrorStatus;
}

void
AbstractMainDumpExportRepositoryJsonListener::SetStackedListener(
    _AbstractStackedDumpExportRepositoryJsonListener* stackedListener)
{
    fStackedListener = stackedListener;
}


SingleDumpExportRepositoryJsonListener::SingleDumpExportRepositoryJsonListener()
    :
    AbstractMainDumpExportRepositoryJsonListener(),
    fResult()
{
}


SingleDumpExportRepositoryJsonListener::~SingleDumpExportRepositoryJsonListener()
{
}


bool
SingleDumpExportRepositoryJsonListener::Handle(const BJsonEvent& event)
{
    if (fErrorStatus != B_OK)
       return false;

    if (fStackedListener != NULL)
        return fStackedListener->Handle(event);

    switch (event.EventType()) {
        case B_JSON_OBJECT_START:
        {
            _DumpExportRepositoryStackedDumpExportRepositoryJsonListener* nextListener
                = new _DumpExportRepositoryStackedDumpExportRepositoryJsonListener(
                    SingleDumpExportRepositoryJsonListener::WithResultCallback,
                    &fResult,
                    this,
                    NULL);
            SetStackedListener(nextListener);
            break;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE,
                "illegal state - unexpected json event parsing top level for DumpExportRepository");
            break;
    }

    return ErrorStatus() == B_OK;
}


/*static*/ bool
SingleDumpExportRepositoryJsonListener::WithResultCallback(void* context, const DumpExportRepositoryRef value)
{
    DumpExportRepositoryRef* ref = static_cast<DumpExportRepositoryRef*>(context);
    if (value.IsSet())
        ref->SetTo(value.Get(), false);
    else
        ref->Unset();
    return true;
}


DumpExportRepositoryRef
SingleDumpExportRepositoryJsonListener::Result()
{
    return fResult;
}


BulkContainerDumpExportRepositoryJsonListener::BulkContainerDumpExportRepositoryJsonListener(
    DumpExportRepositoryListener* itemListener) : AbstractMainDumpExportRepositoryJsonListener()
{
    fItemListener = itemListener;
}


BulkContainerDumpExportRepositoryJsonListener::~BulkContainerDumpExportRepositoryJsonListener()
{
}


bool
BulkContainerDumpExportRepositoryJsonListener::Handle(const BJsonEvent& event)
{
    if (fErrorStatus != B_OK)
       return false;

    if (fStackedListener != NULL)
        return fStackedListener->Handle(event);

    switch (event.EventType()) {
        case B_JSON_OBJECT_START:
        {
            _BulkContainerStackedDumpExportRepositoryJsonListener* nextListener =
                new _BulkContainerStackedDumpExportRepositoryJsonListener(this, NULL, fItemListener);
            SetStackedListener(nextListener);
            return true;
            break;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE,
                "illegal state - unexpected json event parsing top level for _BulkContainerStackedDumpExportRepositoryJsonListener");
            break;
    }

    return ErrorStatus() == B_OK;
}