#include "Shell.h"

#include "TermParse.h"
#include "TerminalBuffer.h"


status_t
Shell::AttachBuffer(TerminalBuffer* buffer)
{
	if (fAttached)
		return B_ERROR;

	fAttached = true;

	return fTermParse->StartThreads(buffer);
}


void
Shell::DetachBuffer()
{
	if (fAttached) {
		fTermParse->StopThreads();
		fAttached = false;
	}
}
