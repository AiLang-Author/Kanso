/*****************************************************************
 * Copyright (c) 2005 Tim de Jong, Brent Miszalski				 *
 *							       								 *
 * All rights reserved.											 *
 * Distributed under the terms of the MIT License.               *
 *****************************************************************/
#ifndef TEX_FILE_FILTER_H
#define TEX_FILE_FILTER_H

#include <NodeInfo.h>
#include <Entry.h>
#include <Node.h>
#include <FilePanel.h>

/** A simple text file filter for BeTeX
 */
class TexFileFilter : public BRefFilter 
{
	public:
		TexFileFilter();
		virtual bool				Filter(const entry_ref* ref, BNode* node, struct stat_beos* st, const char* filetype);
};

#endif 


