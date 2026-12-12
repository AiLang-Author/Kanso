/*
 * Generated Listener Object for DumpExportReferenceJsonListener.h
 */

#ifndef GEN_JSON_SCHEMA_PARSER__DUMPEXPORTREFERENCEJSONLISTENER_H
#define GEN_JSON_SCHEMA_PARSER__DUMPEXPORTREFERENCEJSONLISTENER_H

#include <JsonEventListener.h>

#include "DumpExportReferenceModel.h"


class _AbstractStackedDumpExportReferenceJsonListener;


class AbstractMainDumpExportReferenceJsonListener : public BJsonEventListener {
friend class _AbstractStackedDumpExportReferenceJsonListener;
public:
    AbstractMainDumpExportReferenceJsonListener();
    virtual ~AbstractMainDumpExportReferenceJsonListener();

    void HandleError(status_t status, int32 line, const char* message);
    void Complete();
    status_t ErrorStatus();

protected:
    void SetStackedListener(
        _AbstractStackedDumpExportReferenceJsonListener* listener);

protected:
    status_t fErrorStatus;
    _AbstractStackedDumpExportReferenceJsonListener* fStackedListener;
};


/*! Use this listener when you want to parse some JSON data that contains
    just a single instance of DumpExportReference.
*/
class SingleDumpExportReferenceJsonListener
    : public AbstractMainDumpExportReferenceJsonListener {
friend class AbstractStackedDumpExportReferenceJsonListener;
public:
    SingleDumpExportReferenceJsonListener();
    virtual ~SingleDumpExportReferenceJsonListener();

    bool Handle(const BJsonEvent& event);
    DumpExportReferenceRef Result();

    static bool WithResultCallback(void*, const DumpExportReferenceRef value);

private:
    DumpExportReferenceRef fResult;
};


/*! Concrete sub-classes of this class are able to respond to each
    DumpExportReference instance as
    it is parsed from the bulk container.  When the stream is
    finished, the Complete() method is invoked.
*/
class DumpExportReferenceListener {
public:
    virtual bool Handle(DumpExportReferenceRef item) = 0;
    virtual void Complete() = 0;
};


/*! Use this listener, together with an instance of a concrete
    subclass of DumpExportReferenceListener
    in order to parse the JSON data in a specific "bulk
    container" format.  Each time that an instance of
    DumpExportReference
    is parsed, the instance item listener will be invoked.
*/
class BulkContainerDumpExportReferenceJsonListener
    : public AbstractMainDumpExportReferenceJsonListener {
friend class AbstractStackedDumpExportReferenceJsonListener;
public:
    BulkContainerDumpExportReferenceJsonListener(
        DumpExportReferenceListener* itemListener);
    ~BulkContainerDumpExportReferenceJsonListener();

    bool Handle(const BJsonEvent& event);

private:
    DumpExportReferenceListener* fItemListener;
};

#endif // GEN_JSON_SCHEMA_PARSER__DUMPEXPORTREFERENCEJSONLISTENER_H