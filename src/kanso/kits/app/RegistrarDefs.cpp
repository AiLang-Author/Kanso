/*
 * Copyright 2001-2015, Haiku.
 * Distributed under the terms of the MIT License.
 *
 * Authors:
 *		Ingo Weinhold (bonefish@users.sf.net)
 */


//! API classes - registrar interface.


#include <AppMisc.h>
#include <RegistrarDefs.h>


namespace BPrivate {


// The real registrar port name. The libbe-test prefix was the non-Kanso
// branch; Kanso is the OS, not that test harness.
const char* kRAppLooperPortName = "rAppLooperPort";


}	// namespace BPrivate
