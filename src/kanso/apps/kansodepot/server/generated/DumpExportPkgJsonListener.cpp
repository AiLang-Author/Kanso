/*
 * Generated Listener Object for DumpExportPkgJsonListener.cpp
 */

#include "DumpExportPkgJsonListener.h"

#include <ObjectList.h>

#include <stdio.h>

// #pragma mark - private interfaces for the stacked listeners


/*! This class is the top level of the stacked listeners.  The stack structure
    is maintained in a linked list and sub-classes implement specific behaviors
    depending where in the parse tree the stacked listener is working at.
*/
class _AbstractStackedDumpExportPkgJsonListener : public BJsonEventListener {
public:
    _AbstractStackedDumpExportPkgJsonListener(
        AbstractMainDumpExportPkgJsonListener* mainListener,
        _AbstractStackedDumpExportPkgJsonListener* parent);
    ~_AbstractStackedDumpExportPkgJsonListener();

    void HandleError(status_t status, int32 line, const char* message);
    void Complete();

    status_t ErrorStatus();

    _AbstractStackedDumpExportPkgJsonListener* Parent();

    virtual bool WillPop();

    virtual void Clear();

protected:
    AbstractMainDumpExportPkgJsonListener* fMainListener;

    virtual bool Pop();

    void Push(_AbstractStackedDumpExportPkgJsonListener* stackedListener);

private:
    _AbstractStackedDumpExportPkgJsonListener* fParent;
};


/*! This implementation of the listener will consume data from the array and
    discard it.
*/
class _GeneralNoOpArrayStackedDumpExportPkgJsonListener : public _AbstractStackedDumpExportPkgJsonListener {
public:
    _GeneralNoOpArrayStackedDumpExportPkgJsonListener(
        AbstractMainDumpExportPkgJsonListener* mainListener,
        _AbstractStackedDumpExportPkgJsonListener* parent);
    ~_GeneralNoOpArrayStackedDumpExportPkgJsonListener();

    bool Handle(const BJsonEvent& event);
};


class _GeneralNoOpObjectStackedDumpExportPkgJsonListener : public _AbstractStackedDumpExportPkgJsonListener {
public:
    _GeneralNoOpObjectStackedDumpExportPkgJsonListener(
        AbstractMainDumpExportPkgJsonListener* mainListener,
        _AbstractStackedDumpExportPkgJsonListener* parent);
    ~_GeneralNoOpObjectStackedDumpExportPkgJsonListener();

    bool Handle(const BJsonEvent& event);
};


/*! Sometimes attributes of objects are able to be arrays of strings.  This
    listener will parse and return the array of strings.
*/

class _StringListStackedDumpExportPkgJsonListener : public _AbstractStackedDumpExportPkgJsonListener {
public:
    _StringListStackedDumpExportPkgJsonListener(
        bool (*callback)(void* context, const std::vector<BString>& values),
        void* callbackContext,
        AbstractMainDumpExportPkgJsonListener* mainListener,
        _AbstractStackedDumpExportPkgJsonListener* parent);
    ~_StringListStackedDumpExportPkgJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

protected:
    bool Pop();

protected:
    std::vector<BString> fAccumulator;
    bool (*fCallback)(void* context, const std::vector<BString>& values);
    void* fCallbackContext;
};


class _DumpExportPkgCategoryStackedDumpExportPkgJsonListener : public _AbstractStackedDumpExportPkgJsonListener {
public:
    _DumpExportPkgCategoryStackedDumpExportPkgJsonListener(
        bool (*callback)(void* context, const DumpExportPkgCategoryRef ref),
        void* callbackContext,
        AbstractMainDumpExportPkgJsonListener* mainListener,
        _AbstractStackedDumpExportPkgJsonListener* parent);
    ~_DumpExportPkgCategoryStackedDumpExportPkgJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();



protected:
    bool Pop();

protected:
    DumpExportPkgCategoryBuilder fBuilder;
    uint16 fNextItemBitmask;
    bool (*fCallback)(void* context, const DumpExportPkgCategoryRef ref);
    void* fCallbackContext;
};

class _DumpExportPkgCategoryListStackedDumpExportPkgJsonListener : public _AbstractStackedDumpExportPkgJsonListener {
public:
    _DumpExportPkgCategoryListStackedDumpExportPkgJsonListener(
        bool (*callback)(void* context, const std::vector<DumpExportPkgCategoryRef>& values),
        void* callbackContext,
        AbstractMainDumpExportPkgJsonListener* mainListener,
        _AbstractStackedDumpExportPkgJsonListener* parent);
    ~_DumpExportPkgCategoryListStackedDumpExportPkgJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

    static bool AddItemCallback(void* target, const DumpExportPkgCategoryRef value);

protected:
    bool Pop();

private:
    std::vector<DumpExportPkgCategoryRef> fAccumulator;
    bool (*fCallback)(void* context, const std::vector<DumpExportPkgCategoryRef>& values);
    void* fCallbackContext;
};


class _DumpExportPkgScreenshotStackedDumpExportPkgJsonListener : public _AbstractStackedDumpExportPkgJsonListener {
public:
    _DumpExportPkgScreenshotStackedDumpExportPkgJsonListener(
        bool (*callback)(void* context, const DumpExportPkgScreenshotRef ref),
        void* callbackContext,
        AbstractMainDumpExportPkgJsonListener* mainListener,
        _AbstractStackedDumpExportPkgJsonListener* parent);
    ~_DumpExportPkgScreenshotStackedDumpExportPkgJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();



protected:
    bool Pop();

protected:
    DumpExportPkgScreenshotBuilder fBuilder;
    uint16 fNextItemBitmask;
    bool (*fCallback)(void* context, const DumpExportPkgScreenshotRef ref);
    void* fCallbackContext;
};

class _DumpExportPkgScreenshotListStackedDumpExportPkgJsonListener : public _AbstractStackedDumpExportPkgJsonListener {
public:
    _DumpExportPkgScreenshotListStackedDumpExportPkgJsonListener(
        bool (*callback)(void* context, const std::vector<DumpExportPkgScreenshotRef>& values),
        void* callbackContext,
        AbstractMainDumpExportPkgJsonListener* mainListener,
        _AbstractStackedDumpExportPkgJsonListener* parent);
    ~_DumpExportPkgScreenshotListStackedDumpExportPkgJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

    static bool AddItemCallback(void* target, const DumpExportPkgScreenshotRef value);

protected:
    bool Pop();

private:
    std::vector<DumpExportPkgScreenshotRef> fAccumulator;
    bool (*fCallback)(void* context, const std::vector<DumpExportPkgScreenshotRef>& values);
    void* fCallbackContext;
};


class _DumpExportPkgVersionStackedDumpExportPkgJsonListener : public _AbstractStackedDumpExportPkgJsonListener {
public:
    _DumpExportPkgVersionStackedDumpExportPkgJsonListener(
        bool (*callback)(void* context, const DumpExportPkgVersionRef ref),
        void* callbackContext,
        AbstractMainDumpExportPkgJsonListener* mainListener,
        _AbstractStackedDumpExportPkgJsonListener* parent);
    ~_DumpExportPkgVersionStackedDumpExportPkgJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();



protected:
    bool Pop();

protected:
    DumpExportPkgVersionBuilder fBuilder;
    uint16 fNextItemBitmask;
    bool (*fCallback)(void* context, const DumpExportPkgVersionRef ref);
    void* fCallbackContext;
};

class _DumpExportPkgVersionListStackedDumpExportPkgJsonListener : public _AbstractStackedDumpExportPkgJsonListener {
public:
    _DumpExportPkgVersionListStackedDumpExportPkgJsonListener(
        bool (*callback)(void* context, const std::vector<DumpExportPkgVersionRef>& values),
        void* callbackContext,
        AbstractMainDumpExportPkgJsonListener* mainListener,
        _AbstractStackedDumpExportPkgJsonListener* parent);
    ~_DumpExportPkgVersionListStackedDumpExportPkgJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

    static bool AddItemCallback(void* target, const DumpExportPkgVersionRef value);

protected:
    bool Pop();

private:
    std::vector<DumpExportPkgVersionRef> fAccumulator;
    bool (*fCallback)(void* context, const std::vector<DumpExportPkgVersionRef>& values);
    void* fCallbackContext;
};


class _DumpExportPkgStackedDumpExportPkgJsonListener : public _AbstractStackedDumpExportPkgJsonListener {
public:
    _DumpExportPkgStackedDumpExportPkgJsonListener(
        bool (*callback)(void* context, const DumpExportPkgRef ref),
        void* callbackContext,
        AbstractMainDumpExportPkgJsonListener* mainListener,
        _AbstractStackedDumpExportPkgJsonListener* parent);
    ~_DumpExportPkgStackedDumpExportPkgJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

    static bool WithPkgCategoriesCallback(void* context, const std::vector<DumpExportPkgCategoryRef>& value);
    static bool WithPkgScreenshotsCallback(void* context, const std::vector<DumpExportPkgScreenshotRef>& value);
    static bool WithPkgVersionsCallback(void* context, const std::vector<DumpExportPkgVersionRef>& value);


protected:
    bool Pop();

protected:
    DumpExportPkgBuilder fBuilder;
    uint16 fNextItemBitmask;
    bool (*fCallback)(void* context, const DumpExportPkgRef ref);
    void* fCallbackContext;
};

class _DumpExportPkgListStackedDumpExportPkgJsonListener : public _AbstractStackedDumpExportPkgJsonListener {
public:
    _DumpExportPkgListStackedDumpExportPkgJsonListener(
        bool (*callback)(void* context, const std::vector<DumpExportPkgRef>& values),
        void* callbackContext,
        AbstractMainDumpExportPkgJsonListener* mainListener,
        _AbstractStackedDumpExportPkgJsonListener* parent);
    ~_DumpExportPkgListStackedDumpExportPkgJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

    static bool AddItemCallback(void* target, const DumpExportPkgRef value);

protected:
    bool Pop();

private:
    std::vector<DumpExportPkgRef> fAccumulator;
    bool (*fCallback)(void* context, const std::vector<DumpExportPkgRef>& values);
    void* fCallbackContext;
};



class _BulkContainerStackedDumpExportPkgJsonListener : public _AbstractStackedDumpExportPkgJsonListener {
public:
    _BulkContainerStackedDumpExportPkgJsonListener(
        AbstractMainDumpExportPkgJsonListener* mainListener,
        _AbstractStackedDumpExportPkgJsonListener* parent,
        DumpExportPkgListener* itemListener);
    ~_BulkContainerStackedDumpExportPkgJsonListener();

    bool Handle(const BJsonEvent& event);

    void Clear();

private:
    bool fNextItemIsItems;
    DumpExportPkgListener* fItemListener;
};


class _BulkContainerItemsStackedDumpExportPkgJsonListener : public _AbstractStackedDumpExportPkgJsonListener {
public:
    _BulkContainerItemsStackedDumpExportPkgJsonListener(
        AbstractMainDumpExportPkgJsonListener* mainListener,
        _AbstractStackedDumpExportPkgJsonListener* parent,
        DumpExportPkgListener* itemListener);
    ~_BulkContainerItemsStackedDumpExportPkgJsonListener();

    bool Handle(const BJsonEvent& event);
    bool WillPop();

    static bool NotifyListenerCallback(void* context, const DumpExportPkgRef value);

private:
    DumpExportPkgListener* fItemListener;
};


// #pragma mark - implementations for the stacked listeners


_AbstractStackedDumpExportPkgJsonListener::_AbstractStackedDumpExportPkgJsonListener (
    AbstractMainDumpExportPkgJsonListener* mainListener,
    _AbstractStackedDumpExportPkgJsonListener* parent)
{
    fMainListener = mainListener;
    fParent = parent;
}


_AbstractStackedDumpExportPkgJsonListener::~_AbstractStackedDumpExportPkgJsonListener()
{
}


void
_AbstractStackedDumpExportPkgJsonListener::HandleError(status_t status, int32 line, const char* message)
{
    fMainListener->HandleError(status, line, message);
}


void
_AbstractStackedDumpExportPkgJsonListener::Complete()
{
   fMainListener->Complete();
}


status_t
_AbstractStackedDumpExportPkgJsonListener::ErrorStatus()
{
    return fMainListener->ErrorStatus();
}


_AbstractStackedDumpExportPkgJsonListener*
_AbstractStackedDumpExportPkgJsonListener::Parent()
{
    return fParent;
}


void
_AbstractStackedDumpExportPkgJsonListener::Push(_AbstractStackedDumpExportPkgJsonListener* stackedListener)
{
    fMainListener->SetStackedListener(stackedListener);
}


bool
_AbstractStackedDumpExportPkgJsonListener::WillPop()
{
    return true;
}


bool
_AbstractStackedDumpExportPkgJsonListener::Pop()
{
    bool result = WillPop();
    fMainListener->SetStackedListener(fParent);
    return result;
}


void
_AbstractStackedDumpExportPkgJsonListener::Clear()
{
}


_GeneralNoOpObjectStackedDumpExportPkgJsonListener::_GeneralNoOpObjectStackedDumpExportPkgJsonListener(
    AbstractMainDumpExportPkgJsonListener* mainListener,
    _AbstractStackedDumpExportPkgJsonListener* parent)
    :
    _AbstractStackedDumpExportPkgJsonListener(mainListener, parent)
{
}

_GeneralNoOpObjectStackedDumpExportPkgJsonListener::~_GeneralNoOpObjectStackedDumpExportPkgJsonListener()
{
}

bool
_GeneralNoOpObjectStackedDumpExportPkgJsonListener::Handle(const BJsonEvent& event)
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
            Push(new _GeneralNoOpObjectStackedDumpExportPkgJsonListener(fMainListener, this));
            break;
        case B_JSON_ARRAY_START:
            Push(new _GeneralNoOpArrayStackedDumpExportPkgJsonListener(fMainListener, this));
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

_GeneralNoOpArrayStackedDumpExportPkgJsonListener::_GeneralNoOpArrayStackedDumpExportPkgJsonListener(
    AbstractMainDumpExportPkgJsonListener* mainListener,
    _AbstractStackedDumpExportPkgJsonListener* parent)
    :
    _AbstractStackedDumpExportPkgJsonListener(mainListener, parent)
{
}

_GeneralNoOpArrayStackedDumpExportPkgJsonListener::~_GeneralNoOpArrayStackedDumpExportPkgJsonListener()
{
}

bool
_GeneralNoOpArrayStackedDumpExportPkgJsonListener::Handle(const BJsonEvent& event)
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
            Push(new _GeneralNoOpObjectStackedDumpExportPkgJsonListener(fMainListener, this));
            break;
        case B_JSON_ARRAY_START:
            Push(new _GeneralNoOpArrayStackedDumpExportPkgJsonListener(fMainListener, this));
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

_StringListStackedDumpExportPkgJsonListener::_StringListStackedDumpExportPkgJsonListener(
    bool (*callback)(void* context, const std::vector<BString>& values),
    void* callbackContext,
    AbstractMainDumpExportPkgJsonListener* mainListener,
    _AbstractStackedDumpExportPkgJsonListener* parent)
    :
    _AbstractStackedDumpExportPkgJsonListener(mainListener, parent),
    fAccumulator(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_StringListStackedDumpExportPkgJsonListener::~_StringListStackedDumpExportPkgJsonListener()
{
}


bool
_StringListStackedDumpExportPkgJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fAccumulator);
    return _AbstractStackedDumpExportPkgJsonListener::Pop() && callbackResult;
}


void
_StringListStackedDumpExportPkgJsonListener::Clear()
{
    _AbstractStackedDumpExportPkgJsonListener::Clear();
    fAccumulator.clear();
}


bool
_StringListStackedDumpExportPkgJsonListener::Handle(const BJsonEvent& event)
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


_DumpExportPkgCategoryStackedDumpExportPkgJsonListener::_DumpExportPkgCategoryStackedDumpExportPkgJsonListener(
    bool (*callback)(void* context, const DumpExportPkgCategoryRef ref),
    void* callbackContext,
    AbstractMainDumpExportPkgJsonListener* mainListener,
    _AbstractStackedDumpExportPkgJsonListener* parent)
    :
    _AbstractStackedDumpExportPkgJsonListener(mainListener, parent),
    fBuilder(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportPkgCategoryStackedDumpExportPkgJsonListener::~_DumpExportPkgCategoryStackedDumpExportPkgJsonListener()
{
}


bool
_DumpExportPkgCategoryStackedDumpExportPkgJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fBuilder.BuildRef());
    return _AbstractStackedDumpExportPkgJsonListener::Pop() && callbackResult;
}



void
_DumpExportPkgCategoryStackedDumpExportPkgJsonListener::Clear()
{
    _AbstractStackedDumpExportPkgJsonListener::Clear();
    fBuilder.Clear();
    fNextItemBitmask = 0;
}


bool
_DumpExportPkgCategoryStackedDumpExportPkgJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE, "illegal state - unexpected start of array");
            break;
        case B_JSON_OBJECT_NAME:
            fNextItemBitmask = 0;
            if (0 == strcmp(event.Content(), "code"))
                fNextItemBitmask = DumpExportPkgCategory::kCodeBitmask;

            break;
        case B_JSON_OBJECT_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        case B_JSON_STRING:
        {
            if (fNextItemBitmask == DumpExportPkgCategory::kCodeBitmask)
                fBuilder.WithCode(event.Content());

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
            if (fNextItemBitmask == DumpExportPkgCategory::kCodeBitmask)
                fBuilder.WithoutCode();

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
            _GeneralNoOpObjectStackedDumpExportPkgJsonListener* nextListener
                = new _GeneralNoOpObjectStackedDumpExportPkgJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_ARRAY_START:
        {

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _AbstractStackedDumpExportPkgJsonListener* nextListener
                = new _GeneralNoOpArrayStackedDumpExportPkgJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
    }

    return ErrorStatus() == B_OK;
}


_DumpExportPkgCategoryListStackedDumpExportPkgJsonListener::_DumpExportPkgCategoryListStackedDumpExportPkgJsonListener(
    bool (*callback)(void* context, const std::vector<DumpExportPkgCategoryRef>& values),
    void* callbackContext,
    AbstractMainDumpExportPkgJsonListener* mainListener,
    _AbstractStackedDumpExportPkgJsonListener* parent)
    :
    _AbstractStackedDumpExportPkgJsonListener(mainListener, parent),
    fAccumulator(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportPkgCategoryListStackedDumpExportPkgJsonListener::~_DumpExportPkgCategoryListStackedDumpExportPkgJsonListener()
{
}


bool
_DumpExportPkgCategoryListStackedDumpExportPkgJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fAccumulator);
    return _AbstractStackedDumpExportPkgJsonListener::Pop() && callbackResult;
}


/*static*/ bool
_DumpExportPkgCategoryListStackedDumpExportPkgJsonListener::AddItemCallback(void* context, const DumpExportPkgCategoryRef value)
{
    std::vector<DumpExportPkgCategoryRef>* accumulator = static_cast<std::vector<DumpExportPkgCategoryRef>*>(context);
    accumulator->push_back(value);
    return true;
}


bool
_DumpExportPkgCategoryListStackedDumpExportPkgJsonListener::Handle(const BJsonEvent& event)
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
            _DumpExportPkgCategoryStackedDumpExportPkgJsonListener* nextListener =
                new _DumpExportPkgCategoryStackedDumpExportPkgJsonListener(
                    AddItemCallback,
                    &fAccumulator,
                    fMainListener,
                    this);
            Push(nextListener);
            break;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE,
                "illegal state - unexpected json event parsing an array of DumpExportPkgCategory");
            break;
    }

    return ErrorStatus() == B_OK;
}


void
_DumpExportPkgCategoryListStackedDumpExportPkgJsonListener::Clear()
{
    _AbstractStackedDumpExportPkgJsonListener::Clear();
    fAccumulator.clear();
}

_DumpExportPkgScreenshotStackedDumpExportPkgJsonListener::_DumpExportPkgScreenshotStackedDumpExportPkgJsonListener(
    bool (*callback)(void* context, const DumpExportPkgScreenshotRef ref),
    void* callbackContext,
    AbstractMainDumpExportPkgJsonListener* mainListener,
    _AbstractStackedDumpExportPkgJsonListener* parent)
    :
    _AbstractStackedDumpExportPkgJsonListener(mainListener, parent),
    fBuilder(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportPkgScreenshotStackedDumpExportPkgJsonListener::~_DumpExportPkgScreenshotStackedDumpExportPkgJsonListener()
{
}


bool
_DumpExportPkgScreenshotStackedDumpExportPkgJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fBuilder.BuildRef());
    return _AbstractStackedDumpExportPkgJsonListener::Pop() && callbackResult;
}



void
_DumpExportPkgScreenshotStackedDumpExportPkgJsonListener::Clear()
{
    _AbstractStackedDumpExportPkgJsonListener::Clear();
    fBuilder.Clear();
    fNextItemBitmask = 0;
}


bool
_DumpExportPkgScreenshotStackedDumpExportPkgJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE, "illegal state - unexpected start of array");
            break;
        case B_JSON_OBJECT_NAME:
            fNextItemBitmask = 0;
            if (0 == strcmp(event.Content(), "code"))
                fNextItemBitmask = DumpExportPkgScreenshot::kCodeBitmask;
            if (0 == strcmp(event.Content(), "height"))
                fNextItemBitmask = DumpExportPkgScreenshot::kHeightBitmask;
            if (0 == strcmp(event.Content(), "length"))
                fNextItemBitmask = DumpExportPkgScreenshot::kLengthBitmask;
            if (0 == strcmp(event.Content(), "ordering"))
                fNextItemBitmask = DumpExportPkgScreenshot::kOrderingBitmask;
            if (0 == strcmp(event.Content(), "width"))
                fNextItemBitmask = DumpExportPkgScreenshot::kWidthBitmask;

            break;
        case B_JSON_OBJECT_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        case B_JSON_STRING:
        {
            if (fNextItemBitmask == DumpExportPkgScreenshot::kCodeBitmask)
                fBuilder.WithCode(event.Content());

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
            if (fNextItemBitmask == DumpExportPkgScreenshot::kCodeBitmask)
                fBuilder.WithoutCode();
            if (fNextItemBitmask == DumpExportPkgScreenshot::kHeightBitmask)
                fBuilder.WithoutHeight();
            if (fNextItemBitmask == DumpExportPkgScreenshot::kLengthBitmask)
                fBuilder.WithoutLength();
            if (fNextItemBitmask == DumpExportPkgScreenshot::kOrderingBitmask)
                fBuilder.WithoutOrdering();
            if (fNextItemBitmask == DumpExportPkgScreenshot::kWidthBitmask)
                fBuilder.WithoutWidth();

            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_NUMBER:
        {


            if (fNextItemBitmask == DumpExportPkgScreenshot::kHeightBitmask)
                fBuilder.WithHeight(event.ContentInteger());


            if (fNextItemBitmask == DumpExportPkgScreenshot::kLengthBitmask)
                fBuilder.WithLength(event.ContentInteger());


            if (fNextItemBitmask == DumpExportPkgScreenshot::kOrderingBitmask)
                fBuilder.WithOrdering(event.ContentInteger());


            if (fNextItemBitmask == DumpExportPkgScreenshot::kWidthBitmask)
                fBuilder.WithWidth(event.ContentInteger());



            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_OBJECT_START:
        {

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _GeneralNoOpObjectStackedDumpExportPkgJsonListener* nextListener
                = new _GeneralNoOpObjectStackedDumpExportPkgJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_ARRAY_START:
        {

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _AbstractStackedDumpExportPkgJsonListener* nextListener
                = new _GeneralNoOpArrayStackedDumpExportPkgJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
    }

    return ErrorStatus() == B_OK;
}


_DumpExportPkgScreenshotListStackedDumpExportPkgJsonListener::_DumpExportPkgScreenshotListStackedDumpExportPkgJsonListener(
    bool (*callback)(void* context, const std::vector<DumpExportPkgScreenshotRef>& values),
    void* callbackContext,
    AbstractMainDumpExportPkgJsonListener* mainListener,
    _AbstractStackedDumpExportPkgJsonListener* parent)
    :
    _AbstractStackedDumpExportPkgJsonListener(mainListener, parent),
    fAccumulator(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportPkgScreenshotListStackedDumpExportPkgJsonListener::~_DumpExportPkgScreenshotListStackedDumpExportPkgJsonListener()
{
}


bool
_DumpExportPkgScreenshotListStackedDumpExportPkgJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fAccumulator);
    return _AbstractStackedDumpExportPkgJsonListener::Pop() && callbackResult;
}


/*static*/ bool
_DumpExportPkgScreenshotListStackedDumpExportPkgJsonListener::AddItemCallback(void* context, const DumpExportPkgScreenshotRef value)
{
    std::vector<DumpExportPkgScreenshotRef>* accumulator = static_cast<std::vector<DumpExportPkgScreenshotRef>*>(context);
    accumulator->push_back(value);
    return true;
}


bool
_DumpExportPkgScreenshotListStackedDumpExportPkgJsonListener::Handle(const BJsonEvent& event)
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
            _DumpExportPkgScreenshotStackedDumpExportPkgJsonListener* nextListener =
                new _DumpExportPkgScreenshotStackedDumpExportPkgJsonListener(
                    AddItemCallback,
                    &fAccumulator,
                    fMainListener,
                    this);
            Push(nextListener);
            break;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE,
                "illegal state - unexpected json event parsing an array of DumpExportPkgScreenshot");
            break;
    }

    return ErrorStatus() == B_OK;
}


void
_DumpExportPkgScreenshotListStackedDumpExportPkgJsonListener::Clear()
{
    _AbstractStackedDumpExportPkgJsonListener::Clear();
    fAccumulator.clear();
}

_DumpExportPkgVersionStackedDumpExportPkgJsonListener::_DumpExportPkgVersionStackedDumpExportPkgJsonListener(
    bool (*callback)(void* context, const DumpExportPkgVersionRef ref),
    void* callbackContext,
    AbstractMainDumpExportPkgJsonListener* mainListener,
    _AbstractStackedDumpExportPkgJsonListener* parent)
    :
    _AbstractStackedDumpExportPkgJsonListener(mainListener, parent),
    fBuilder(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportPkgVersionStackedDumpExportPkgJsonListener::~_DumpExportPkgVersionStackedDumpExportPkgJsonListener()
{
}


bool
_DumpExportPkgVersionStackedDumpExportPkgJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fBuilder.BuildRef());
    return _AbstractStackedDumpExportPkgJsonListener::Pop() && callbackResult;
}



void
_DumpExportPkgVersionStackedDumpExportPkgJsonListener::Clear()
{
    _AbstractStackedDumpExportPkgJsonListener::Clear();
    fBuilder.Clear();
    fNextItemBitmask = 0;
}


bool
_DumpExportPkgVersionStackedDumpExportPkgJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE, "illegal state - unexpected start of array");
            break;
        case B_JSON_OBJECT_NAME:
            fNextItemBitmask = 0;
            if (0 == strcmp(event.Content(), "architectureCode"))
                fNextItemBitmask = DumpExportPkgVersion::kArchitectureCodeBitmask;
            if (0 == strcmp(event.Content(), "createTimestamp"))
                fNextItemBitmask = DumpExportPkgVersion::kCreateTimestampBitmask;
            if (0 == strcmp(event.Content(), "description"))
                fNextItemBitmask = DumpExportPkgVersion::kDescriptionBitmask;
            if (0 == strcmp(event.Content(), "major"))
                fNextItemBitmask = DumpExportPkgVersion::kMajorBitmask;
            if (0 == strcmp(event.Content(), "micro"))
                fNextItemBitmask = DumpExportPkgVersion::kMicroBitmask;
            if (0 == strcmp(event.Content(), "minor"))
                fNextItemBitmask = DumpExportPkgVersion::kMinorBitmask;
            if (0 == strcmp(event.Content(), "modifyTimestamp"))
                fNextItemBitmask = DumpExportPkgVersion::kModifyTimestampBitmask;
            if (0 == strcmp(event.Content(), "payloadLength"))
                fNextItemBitmask = DumpExportPkgVersion::kPayloadLengthBitmask;
            if (0 == strcmp(event.Content(), "preRelease"))
                fNextItemBitmask = DumpExportPkgVersion::kPreReleaseBitmask;
            if (0 == strcmp(event.Content(), "revision"))
                fNextItemBitmask = DumpExportPkgVersion::kRevisionBitmask;
            if (0 == strcmp(event.Content(), "summary"))
                fNextItemBitmask = DumpExportPkgVersion::kSummaryBitmask;
            if (0 == strcmp(event.Content(), "title"))
                fNextItemBitmask = DumpExportPkgVersion::kTitleBitmask;

            break;
        case B_JSON_OBJECT_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        case B_JSON_STRING:
        {
            if (fNextItemBitmask == DumpExportPkgVersion::kArchitectureCodeBitmask)
                fBuilder.WithArchitectureCode(event.Content());
            if (fNextItemBitmask == DumpExportPkgVersion::kDescriptionBitmask)
                fBuilder.WithDescription(event.Content());
            if (fNextItemBitmask == DumpExportPkgVersion::kMajorBitmask)
                fBuilder.WithMajor(event.Content());
            if (fNextItemBitmask == DumpExportPkgVersion::kMicroBitmask)
                fBuilder.WithMicro(event.Content());
            if (fNextItemBitmask == DumpExportPkgVersion::kMinorBitmask)
                fBuilder.WithMinor(event.Content());
            if (fNextItemBitmask == DumpExportPkgVersion::kPreReleaseBitmask)
                fBuilder.WithPreRelease(event.Content());
            if (fNextItemBitmask == DumpExportPkgVersion::kSummaryBitmask)
                fBuilder.WithSummary(event.Content());
            if (fNextItemBitmask == DumpExportPkgVersion::kTitleBitmask)
                fBuilder.WithTitle(event.Content());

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
            if (fNextItemBitmask == DumpExportPkgVersion::kArchitectureCodeBitmask)
                fBuilder.WithoutArchitectureCode();
            if (fNextItemBitmask == DumpExportPkgVersion::kCreateTimestampBitmask)
                fBuilder.WithoutCreateTimestamp();
            if (fNextItemBitmask == DumpExportPkgVersion::kDescriptionBitmask)
                fBuilder.WithoutDescription();
            if (fNextItemBitmask == DumpExportPkgVersion::kMajorBitmask)
                fBuilder.WithoutMajor();
            if (fNextItemBitmask == DumpExportPkgVersion::kMicroBitmask)
                fBuilder.WithoutMicro();
            if (fNextItemBitmask == DumpExportPkgVersion::kMinorBitmask)
                fBuilder.WithoutMinor();
            if (fNextItemBitmask == DumpExportPkgVersion::kModifyTimestampBitmask)
                fBuilder.WithoutModifyTimestamp();
            if (fNextItemBitmask == DumpExportPkgVersion::kPayloadLengthBitmask)
                fBuilder.WithoutPayloadLength();
            if (fNextItemBitmask == DumpExportPkgVersion::kPreReleaseBitmask)
                fBuilder.WithoutPreRelease();
            if (fNextItemBitmask == DumpExportPkgVersion::kRevisionBitmask)
                fBuilder.WithoutRevision();
            if (fNextItemBitmask == DumpExportPkgVersion::kSummaryBitmask)
                fBuilder.WithoutSummary();
            if (fNextItemBitmask == DumpExportPkgVersion::kTitleBitmask)
                fBuilder.WithoutTitle();

            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_NUMBER:
        {


            if (fNextItemBitmask == DumpExportPkgVersion::kCreateTimestampBitmask)
                fBuilder.WithCreateTimestamp(event.ContentInteger());










            if (fNextItemBitmask == DumpExportPkgVersion::kModifyTimestampBitmask)
                fBuilder.WithModifyTimestamp(event.ContentInteger());


            if (fNextItemBitmask == DumpExportPkgVersion::kPayloadLengthBitmask)
                fBuilder.WithPayloadLength(event.ContentInteger());




            if (fNextItemBitmask == DumpExportPkgVersion::kRevisionBitmask)
                fBuilder.WithRevision(event.ContentInteger());







            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_OBJECT_START:
        {

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _GeneralNoOpObjectStackedDumpExportPkgJsonListener* nextListener
                = new _GeneralNoOpObjectStackedDumpExportPkgJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_ARRAY_START:
        {

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _AbstractStackedDumpExportPkgJsonListener* nextListener
                = new _GeneralNoOpArrayStackedDumpExportPkgJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
    }

    return ErrorStatus() == B_OK;
}


_DumpExportPkgVersionListStackedDumpExportPkgJsonListener::_DumpExportPkgVersionListStackedDumpExportPkgJsonListener(
    bool (*callback)(void* context, const std::vector<DumpExportPkgVersionRef>& values),
    void* callbackContext,
    AbstractMainDumpExportPkgJsonListener* mainListener,
    _AbstractStackedDumpExportPkgJsonListener* parent)
    :
    _AbstractStackedDumpExportPkgJsonListener(mainListener, parent),
    fAccumulator(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportPkgVersionListStackedDumpExportPkgJsonListener::~_DumpExportPkgVersionListStackedDumpExportPkgJsonListener()
{
}


bool
_DumpExportPkgVersionListStackedDumpExportPkgJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fAccumulator);
    return _AbstractStackedDumpExportPkgJsonListener::Pop() && callbackResult;
}


/*static*/ bool
_DumpExportPkgVersionListStackedDumpExportPkgJsonListener::AddItemCallback(void* context, const DumpExportPkgVersionRef value)
{
    std::vector<DumpExportPkgVersionRef>* accumulator = static_cast<std::vector<DumpExportPkgVersionRef>*>(context);
    accumulator->push_back(value);
    return true;
}


bool
_DumpExportPkgVersionListStackedDumpExportPkgJsonListener::Handle(const BJsonEvent& event)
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
            _DumpExportPkgVersionStackedDumpExportPkgJsonListener* nextListener =
                new _DumpExportPkgVersionStackedDumpExportPkgJsonListener(
                    AddItemCallback,
                    &fAccumulator,
                    fMainListener,
                    this);
            Push(nextListener);
            break;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE,
                "illegal state - unexpected json event parsing an array of DumpExportPkgVersion");
            break;
    }

    return ErrorStatus() == B_OK;
}


void
_DumpExportPkgVersionListStackedDumpExportPkgJsonListener::Clear()
{
    _AbstractStackedDumpExportPkgJsonListener::Clear();
    fAccumulator.clear();
}

_DumpExportPkgStackedDumpExportPkgJsonListener::_DumpExportPkgStackedDumpExportPkgJsonListener(
    bool (*callback)(void* context, const DumpExportPkgRef ref),
    void* callbackContext,
    AbstractMainDumpExportPkgJsonListener* mainListener,
    _AbstractStackedDumpExportPkgJsonListener* parent)
    :
    _AbstractStackedDumpExportPkgJsonListener(mainListener, parent),
    fBuilder(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportPkgStackedDumpExportPkgJsonListener::~_DumpExportPkgStackedDumpExportPkgJsonListener()
{
}


bool
_DumpExportPkgStackedDumpExportPkgJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fBuilder.BuildRef());
    return _AbstractStackedDumpExportPkgJsonListener::Pop() && callbackResult;
}
/*static*/ bool
_DumpExportPkgStackedDumpExportPkgJsonListener::WithPkgCategoriesCallback(void* context, const std::vector<DumpExportPkgCategoryRef>& value)
{
    DumpExportPkgBuilder* builder = static_cast<DumpExportPkgBuilder*>(context);
    builder->WithPkgCategories(value);
    return true;
}
/*static*/ bool
_DumpExportPkgStackedDumpExportPkgJsonListener::WithPkgScreenshotsCallback(void* context, const std::vector<DumpExportPkgScreenshotRef>& value)
{
    DumpExportPkgBuilder* builder = static_cast<DumpExportPkgBuilder*>(context);
    builder->WithPkgScreenshots(value);
    return true;
}
/*static*/ bool
_DumpExportPkgStackedDumpExportPkgJsonListener::WithPkgVersionsCallback(void* context, const std::vector<DumpExportPkgVersionRef>& value)
{
    DumpExportPkgBuilder* builder = static_cast<DumpExportPkgBuilder*>(context);
    builder->WithPkgVersions(value);
    return true;
}



void
_DumpExportPkgStackedDumpExportPkgJsonListener::Clear()
{
    _AbstractStackedDumpExportPkgJsonListener::Clear();
    fBuilder.Clear();
    fNextItemBitmask = 0;
}


bool
_DumpExportPkgStackedDumpExportPkgJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE, "illegal state - unexpected start of array");
            break;
        case B_JSON_OBJECT_NAME:
            fNextItemBitmask = 0;
            if (0 == strcmp(event.Content(), "createTimestamp"))
                fNextItemBitmask = DumpExportPkg::kCreateTimestampBitmask;
            if (0 == strcmp(event.Content(), "derivedRating"))
                fNextItemBitmask = DumpExportPkg::kDerivedRatingBitmask;
            if (0 == strcmp(event.Content(), "derivedRatingSampleSize"))
                fNextItemBitmask = DumpExportPkg::kDerivedRatingSampleSizeBitmask;
            if (0 == strcmp(event.Content(), "hasChangelog"))
                fNextItemBitmask = DumpExportPkg::kHasChangelogBitmask;
            if (0 == strcmp(event.Content(), "isDesktop"))
                fNextItemBitmask = DumpExportPkg::kIsDesktopBitmask;
            if (0 == strcmp(event.Content(), "isNativeDesktop"))
                fNextItemBitmask = DumpExportPkg::kIsNativeDesktopBitmask;
            if (0 == strcmp(event.Content(), "modifyTimestamp"))
                fNextItemBitmask = DumpExportPkg::kModifyTimestampBitmask;
            if (0 == strcmp(event.Content(), "name"))
                fNextItemBitmask = DumpExportPkg::kNameBitmask;
            if (0 == strcmp(event.Content(), "pkgCategories"))
                fNextItemBitmask = DumpExportPkg::kPkgCategoriesBitmask;
            if (0 == strcmp(event.Content(), "pkgScreenshots"))
                fNextItemBitmask = DumpExportPkg::kPkgScreenshotsBitmask;
            if (0 == strcmp(event.Content(), "pkgVersions"))
                fNextItemBitmask = DumpExportPkg::kPkgVersionsBitmask;
            if (0 == strcmp(event.Content(), "prominenceOrdering"))
                fNextItemBitmask = DumpExportPkg::kProminenceOrderingBitmask;

            break;
        case B_JSON_OBJECT_END:
        {
            bool status = Pop() && (ErrorStatus() == B_OK);
            delete this;
            return status;
        }
        case B_JSON_STRING:
        {
            if (fNextItemBitmask == DumpExportPkg::kNameBitmask)
                fBuilder.WithName(event.Content());

            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_TRUE:
            if (fNextItemBitmask == DumpExportPkg::kHasChangelogBitmask)
                fBuilder.WithHasChangelog(true);
            if (fNextItemBitmask == DumpExportPkg::kIsDesktopBitmask)
                fBuilder.WithIsDesktop(true);
            if (fNextItemBitmask == DumpExportPkg::kIsNativeDesktopBitmask)
                fBuilder.WithIsNativeDesktop(true);

            fNextItemBitmask = 0;
            break;
        case B_JSON_FALSE:



            if (fNextItemBitmask == DumpExportPkg::kHasChangelogBitmask)
                fBuilder.WithHasChangelog(false);

            if (fNextItemBitmask == DumpExportPkg::kIsDesktopBitmask)
                fBuilder.WithIsDesktop(false);

            if (fNextItemBitmask == DumpExportPkg::kIsNativeDesktopBitmask)
                fBuilder.WithIsNativeDesktop(false);








            fNextItemBitmask = 0;
            break;
        case B_JSON_NULL:
        {
            if (fNextItemBitmask == DumpExportPkg::kCreateTimestampBitmask)
                fBuilder.WithoutCreateTimestamp();
            if (fNextItemBitmask == DumpExportPkg::kDerivedRatingBitmask)
                fBuilder.WithoutDerivedRating();
            if (fNextItemBitmask == DumpExportPkg::kDerivedRatingSampleSizeBitmask)
                fBuilder.WithoutDerivedRatingSampleSize();
            if (fNextItemBitmask == DumpExportPkg::kHasChangelogBitmask)
                fBuilder.WithoutHasChangelog();
            if (fNextItemBitmask == DumpExportPkg::kIsDesktopBitmask)
                fBuilder.WithoutIsDesktop();
            if (fNextItemBitmask == DumpExportPkg::kIsNativeDesktopBitmask)
                fBuilder.WithoutIsNativeDesktop();
            if (fNextItemBitmask == DumpExportPkg::kModifyTimestampBitmask)
                fBuilder.WithoutModifyTimestamp();
            if (fNextItemBitmask == DumpExportPkg::kNameBitmask)
                fBuilder.WithoutName();
            if (fNextItemBitmask == DumpExportPkg::kProminenceOrderingBitmask)
                fBuilder.WithoutProminenceOrdering();

            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_NUMBER:
        {
            if (fNextItemBitmask == DumpExportPkg::kCreateTimestampBitmask)
                fBuilder.WithCreateTimestamp(event.ContentInteger());



            if (fNextItemBitmask == DumpExportPkg::kDerivedRatingBitmask)
                fBuilder.WithDerivedRating(event.ContentDouble());

            if (fNextItemBitmask == DumpExportPkg::kDerivedRatingSampleSizeBitmask)
                fBuilder.WithDerivedRatingSampleSize(event.ContentInteger());








            if (fNextItemBitmask == DumpExportPkg::kModifyTimestampBitmask)
                fBuilder.WithModifyTimestamp(event.ContentInteger());










            if (fNextItemBitmask == DumpExportPkg::kProminenceOrderingBitmask)
                fBuilder.WithProminenceOrdering(event.ContentInteger());



            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_OBJECT_START:
        {

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _GeneralNoOpObjectStackedDumpExportPkgJsonListener* nextListener
                = new _GeneralNoOpObjectStackedDumpExportPkgJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
        case B_JSON_ARRAY_START:
        {
            if (fNextItemBitmask == DumpExportPkg::kPkgCategoriesBitmask) {
                
                _DumpExportPkgCategoryListStackedDumpExportPkgJsonListener* nextListener =
                    new _DumpExportPkgCategoryListStackedDumpExportPkgJsonListener(
                        _DumpExportPkgStackedDumpExportPkgJsonListener::WithPkgCategoriesCallback,
                        &fBuilder,
                        fMainListener,
                        this);
                
                Push(nextListener);
                fNextItemBitmask = 0;
                break;
            }
            if (fNextItemBitmask == DumpExportPkg::kPkgScreenshotsBitmask) {
                
                _DumpExportPkgScreenshotListStackedDumpExportPkgJsonListener* nextListener =
                    new _DumpExportPkgScreenshotListStackedDumpExportPkgJsonListener(
                        _DumpExportPkgStackedDumpExportPkgJsonListener::WithPkgScreenshotsCallback,
                        &fBuilder,
                        fMainListener,
                        this);
                
                Push(nextListener);
                fNextItemBitmask = 0;
                break;
            }
            if (fNextItemBitmask == DumpExportPkg::kPkgVersionsBitmask) {
                
                _DumpExportPkgVersionListStackedDumpExportPkgJsonListener* nextListener =
                    new _DumpExportPkgVersionListStackedDumpExportPkgJsonListener(
                        _DumpExportPkgStackedDumpExportPkgJsonListener::WithPkgVersionsCallback,
                        &fBuilder,
                        fMainListener,
                        this);
                
                Push(nextListener);
                fNextItemBitmask = 0;
                break;
            }

            // a general consumer that will clear any spurious data that was not
            // part of the schema. This is important for schema evolution.
            _AbstractStackedDumpExportPkgJsonListener* nextListener
                = new _GeneralNoOpArrayStackedDumpExportPkgJsonListener(fMainListener, this);
            Push(nextListener);
            fNextItemBitmask = 0;
            break;
        }
    }

    return ErrorStatus() == B_OK;
}


_DumpExportPkgListStackedDumpExportPkgJsonListener::_DumpExportPkgListStackedDumpExportPkgJsonListener(
    bool (*callback)(void* context, const std::vector<DumpExportPkgRef>& values),
    void* callbackContext,
    AbstractMainDumpExportPkgJsonListener* mainListener,
    _AbstractStackedDumpExportPkgJsonListener* parent)
    :
    _AbstractStackedDumpExportPkgJsonListener(mainListener, parent),
    fAccumulator(),
    fCallback(callback),
    fCallbackContext(callbackContext)
{
}


_DumpExportPkgListStackedDumpExportPkgJsonListener::~_DumpExportPkgListStackedDumpExportPkgJsonListener()
{
}


bool
_DumpExportPkgListStackedDumpExportPkgJsonListener::Pop()
{
    bool callbackResult = fCallback(fCallbackContext, fAccumulator);
    return _AbstractStackedDumpExportPkgJsonListener::Pop() && callbackResult;
}


/*static*/ bool
_DumpExportPkgListStackedDumpExportPkgJsonListener::AddItemCallback(void* context, const DumpExportPkgRef value)
{
    std::vector<DumpExportPkgRef>* accumulator = static_cast<std::vector<DumpExportPkgRef>*>(context);
    accumulator->push_back(value);
    return true;
}


bool
_DumpExportPkgListStackedDumpExportPkgJsonListener::Handle(const BJsonEvent& event)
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
            _DumpExportPkgStackedDumpExportPkgJsonListener* nextListener =
                new _DumpExportPkgStackedDumpExportPkgJsonListener(
                    AddItemCallback,
                    &fAccumulator,
                    fMainListener,
                    this);
            Push(nextListener);
            break;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE,
                "illegal state - unexpected json event parsing an array of DumpExportPkg");
            break;
    }

    return ErrorStatus() == B_OK;
}


void
_DumpExportPkgListStackedDumpExportPkgJsonListener::Clear()
{
    _AbstractStackedDumpExportPkgJsonListener::Clear();
    fAccumulator.clear();
}


_BulkContainerStackedDumpExportPkgJsonListener::_BulkContainerStackedDumpExportPkgJsonListener(
    AbstractMainDumpExportPkgJsonListener* mainListener, _AbstractStackedDumpExportPkgJsonListener* parent,
    DumpExportPkgListener* itemListener)
:
_AbstractStackedDumpExportPkgJsonListener(mainListener, parent)
{
    fItemListener = itemListener;
}


_BulkContainerStackedDumpExportPkgJsonListener::~_BulkContainerStackedDumpExportPkgJsonListener()
{
}


bool
_BulkContainerStackedDumpExportPkgJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_ARRAY_END:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE, "illegal state - unexpected end of array");
            break;
        case B_JSON_OBJECT_NAME:
            fNextItemIsItems = (0 == strcmp(event.Content(), "items"));
            break;
        case B_JSON_OBJECT_START:
            Push(new _GeneralNoOpObjectStackedDumpExportPkgJsonListener(fMainListener, this));
            fNextItemIsItems = false;
            break;
        case B_JSON_ARRAY_START:
            if (fNextItemIsItems)
                Push(new _BulkContainerItemsStackedDumpExportPkgJsonListener(fMainListener, this, fItemListener));
            else
                Push(new _GeneralNoOpArrayStackedDumpExportPkgJsonListener(fMainListener, this));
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
_BulkContainerStackedDumpExportPkgJsonListener::Clear()
{
    _AbstractStackedDumpExportPkgJsonListener::Clear();
    fNextItemIsItems = false;
}


_BulkContainerItemsStackedDumpExportPkgJsonListener::_BulkContainerItemsStackedDumpExportPkgJsonListener(
    AbstractMainDumpExportPkgJsonListener* mainListener, _AbstractStackedDumpExportPkgJsonListener* parent,
    DumpExportPkgListener* itemListener)
    :
    _AbstractStackedDumpExportPkgJsonListener(mainListener, parent),
    fItemListener(itemListener)
{
}


_BulkContainerItemsStackedDumpExportPkgJsonListener::~_BulkContainerItemsStackedDumpExportPkgJsonListener()
{
}


bool
_BulkContainerItemsStackedDumpExportPkgJsonListener::Handle(const BJsonEvent& event)
{
    switch (event.EventType()) {
        case B_JSON_OBJECT_START:
            Push(new _DumpExportPkgStackedDumpExportPkgJsonListener(
                _BulkContainerItemsStackedDumpExportPkgJsonListener::NotifyListenerCallback,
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
_BulkContainerItemsStackedDumpExportPkgJsonListener::NotifyListenerCallback(void* context, const DumpExportPkgRef value)
{
    DumpExportPkgListener* listener = static_cast<DumpExportPkgListener*>(context);
    return listener->Handle(value);
}


bool
_BulkContainerItemsStackedDumpExportPkgJsonListener::WillPop()
{
    fItemListener->Complete();
    return true;
}


// #pragma mark - implementations for the main listeners


AbstractMainDumpExportPkgJsonListener::AbstractMainDumpExportPkgJsonListener()
{
    fStackedListener = NULL;
    fErrorStatus = B_OK;
}


AbstractMainDumpExportPkgJsonListener::~AbstractMainDumpExportPkgJsonListener()
{
}


void
AbstractMainDumpExportPkgJsonListener::HandleError(status_t status, int32 line, const char* message)
{
    if (message != NULL) {
        fprintf(stderr, "an error has arisen processing json for 'DumpExportPkg'; %s\\n", message);
    } else {
        fprintf(stderr, "an error has arisen processing json for 'DumpExportPkg'\\n");
    }
    fErrorStatus = status;
}


void
AbstractMainDumpExportPkgJsonListener::Complete()
{
}


status_t
AbstractMainDumpExportPkgJsonListener::ErrorStatus()
{
    return fErrorStatus;
}

void
AbstractMainDumpExportPkgJsonListener::SetStackedListener(
    _AbstractStackedDumpExportPkgJsonListener* stackedListener)
{
    fStackedListener = stackedListener;
}


SingleDumpExportPkgJsonListener::SingleDumpExportPkgJsonListener()
    :
    AbstractMainDumpExportPkgJsonListener(),
    fResult()
{
}


SingleDumpExportPkgJsonListener::~SingleDumpExportPkgJsonListener()
{
}


bool
SingleDumpExportPkgJsonListener::Handle(const BJsonEvent& event)
{
    if (fErrorStatus != B_OK)
       return false;

    if (fStackedListener != NULL)
        return fStackedListener->Handle(event);

    switch (event.EventType()) {
        case B_JSON_OBJECT_START:
        {
            _DumpExportPkgStackedDumpExportPkgJsonListener* nextListener
                = new _DumpExportPkgStackedDumpExportPkgJsonListener(
                    SingleDumpExportPkgJsonListener::WithResultCallback,
                    &fResult,
                    this,
                    NULL);
            SetStackedListener(nextListener);
            break;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE,
                "illegal state - unexpected json event parsing top level for DumpExportPkg");
            break;
    }

    return ErrorStatus() == B_OK;
}


/*static*/ bool
SingleDumpExportPkgJsonListener::WithResultCallback(void* context, const DumpExportPkgRef value)
{
    DumpExportPkgRef* ref = static_cast<DumpExportPkgRef*>(context);
    if (value.IsSet())
        ref->SetTo(value.Get(), false);
    else
        ref->Unset();
    return true;
}


DumpExportPkgRef
SingleDumpExportPkgJsonListener::Result()
{
    return fResult;
}


BulkContainerDumpExportPkgJsonListener::BulkContainerDumpExportPkgJsonListener(
    DumpExportPkgListener* itemListener) : AbstractMainDumpExportPkgJsonListener()
{
    fItemListener = itemListener;
}


BulkContainerDumpExportPkgJsonListener::~BulkContainerDumpExportPkgJsonListener()
{
}


bool
BulkContainerDumpExportPkgJsonListener::Handle(const BJsonEvent& event)
{
    if (fErrorStatus != B_OK)
       return false;

    if (fStackedListener != NULL)
        return fStackedListener->Handle(event);

    switch (event.EventType()) {
        case B_JSON_OBJECT_START:
        {
            _BulkContainerStackedDumpExportPkgJsonListener* nextListener =
                new _BulkContainerStackedDumpExportPkgJsonListener(this, NULL, fItemListener);
            SetStackedListener(nextListener);
            return true;
            break;
        }
        default:
            HandleError(B_NOT_ALLOWED, JSON_EVENT_LISTENER_ANY_LINE,
                "illegal state - unexpected json event parsing top level for _BulkContainerStackedDumpExportPkgJsonListener");
            break;
    }

    return ErrorStatus() == B_OK;
}