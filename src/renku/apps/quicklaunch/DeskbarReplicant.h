/*
 * Copyright 2009, Haiku, Inc. All Rights Reserved.
 * Distributed under the terms of the MIT License.
 *
 * Authors:
 *		Michael Weirauch, dev@m-phasis.de
 */
#ifndef DESKBAR_REPLICANT_H
#define DESKBAR_REPLICANT_H


#include <Entry.h>
#include <ObjectList.h>
#include <View.h>


class DeskbarReplicant : public BView {
	public:
						DeskbarReplicant(BRect frame, int32 resizingMode);
						DeskbarReplicant(BMessage* archive);
		virtual 		~DeskbarReplicant();

		static			DeskbarReplicant* Instantiate(BMessage* archive);
		virtual	status_t Archive(BMessage* archive, bool deep = true) const;

		void			AboutRequested();
		virtual	void	AttachedToWindow();

		virtual	void	Draw(BRect updateRect);

		virtual	void	MessageReceived(BMessage* msg);
		virtual	void	MouseDown(BPoint where);

	private:
		void			_Init();
#if B_HAIKU_VERSION > B_HAIKU_VERSION_1_BETA_5
	BObjectList<entry_ref, true>*	_GetFavoriteList();
#else
	BObjectList<entry_ref>*	_GetFavoriteList();
#endif
		BBitmap*		fIcon;
};

#endif	// DESKBAR_REPLICANT_H
