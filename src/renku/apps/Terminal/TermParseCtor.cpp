#include "TermParse.h"

#include <string.h>


TermParse::TermParse(int fd)
	:
	fCurrentGL(0),
	fCurrentGR(0),
	fSavedGL(0),
	fSavedGR(0),
	fFd(fd),
	fParseThread(-1),
	fReaderThread(-1),
	fReaderSem(-1),
	fReaderLocker(-1),
	fReaderPause(),
	fStopHook(NULL),
	fBufferPosition(0),
	fReadBufferSize(0),
	fParserBufferSize(0),
	fParserBufferOffset(0),
	fBuffer(NULL),
	fQuitting(true)
{
	for (int i = 0; i < 4; i++) {
		fCharacterSets[i] = NULL;
		fSavedCharacterSets[i] = NULL;
	}
	memset(fReadBuffer, 0, READ_BUF_SIZE);
	memset(fParserBuffer, 0, ESC_PARSER_BUFFER_SIZE);
}


TermParse::~TermParse()
{
	// Indirect so constructing a Shell does not reference StopThreads.
	// StartThreads installs the hook.
	if (fStopHook != NULL)
		fStopHook(this);
}
