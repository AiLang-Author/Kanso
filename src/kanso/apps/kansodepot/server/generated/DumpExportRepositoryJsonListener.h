/*
 * Generated Listener Object for DumpExportRepositoryJsonListener.h
 */

#ifndef GEN_JSON_SCHEMA_PARSER__DUMPEXPORTREPOSITORYJSONLISTENER_H
#define GEN_JSON_SCHEMA_PARSER__DUMPEXPORTREPOSITORYJSONLISTENER_H

#include <JsonEventListener.h>

#include "DumpExportRepositoryModel.h"


class _AbstractStackedDumpExportRepositoryJsonListener;


class AbstractMainDumpExportRepositoryJsonListener : public BJsonEventListener {
friend class _AbstractStackedDumpExportRepositoryJsonListener;
public:
    AbstractMainDumpExportRepositoryJsonListener();
    virtual ~AbstractMainDumpExportRepositoryJsonListener();

    void HandleError(status_t status, int32 line, const char* message);
    void Complete();
    status_t ErrorStatus();

protected:
    void SetStackedListener(
        _AbstractStackedDumpExportRepositoryJsonListener* listener);

protected:
    status_t fErrorStatus;
    _AbstractStackedDumpExportRepositoryJsonListener* fStackedListener;
};


/*! Use this listener when you want to parse some JSON data that contains
    just a single instance of DumpExportRepository.
*/
class SingleDumpExportRepositoryJsonListener
    : public AbstractMainDumpExportRepositoryJsonListener {
friend class AbstractStackedDumpExportRepositoryJsonListener;
public:
    SingleDumpExportRepositoryJsonListener();
    virtual ~SingleDumpExportRepositoryJsonListener();

    bool Handle(const BJsonEvent& event);
    DumpExportRepositoryRef Result();

    static bool WithResultCallback(void*, const DumpExportRepositoryRef value);

private:
    DumpExportRepositoryRef fResult;
};


/*! Concrete sub-classes of this class are able to respond to each
    DumpExportRepository instance as
    it is parsed from the bulk container.  When the stream is
    finished, the Complete() method is invoked.
*/
class DumpExportRepositoryListener {
public:
    virtual bool Handle(DumpExportRepositoryRef item) = 0;
    virtual void Complete() = 0;
};


/*! Use this listener, together with an instance of a concrete
    subclass of DumpExportRepositoryListener
    in order to parse the JSON data in a specific "bulk
    container" format.  Each time that an instance of
    DumpExportRepository
    is parsed, the instance item listener will be invoked.
*/
class BulkContainerDumpExportRepositoryJsonListener
    : public AbstractMainDumpExportRepositoryJsonListener {
friend class AbstractStackedDumpExportRepositoryJsonListener;
public:
    BulkContainerDumpExportRepositoryJsonListener(
        DumpExportRepositoryListener* itemListener);
    ~BulkContainerDumpExportRepositoryJsonListener();

    bool Handle(const BJsonEvent& event);

private:
    DumpExportRepositoryListener* fItemListener;
};

#endif // GEN_JSON_SCHEMA_PARSER__DUMPEXPORTREPOSITORYJSONLISTENER_H