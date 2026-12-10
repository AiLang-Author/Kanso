#ifndef PREFS_WINDOW_H
#define PREFS_WINDOW_H

#include <Messenger.h>
#include <Rect.h>
#include <View.h>
#include <Window.h>
#include <Bitmap.h>
#include <Button.h>
#include <TextControl.h>
#include <CheckBox.h>
#include <StringView.h>
#include <Slider.h>

#include "ColorButton.h"
#include "PrefsListView.h"
#include "Prefs.h"

class BitmapView : public BView
{
	public:
		BitmapView(BRect frame, BBitmap *bitmap);
		virtual				~BitmapView();
		
		virtual void		Draw(BRect updateRect);
			
	private:
		BBitmap				*m_bitmap;
};

class PrefsWindow : public BWindow
{
	public:
		PrefsWindow(BRect frame, BMessenger *messenger, BView *texBar);
		virtual				~PrefsWindow();
		
		virtual void		MessageReceived(BMessage* msg);
		virtual void				Quit();
		
	private:	
		BView				*constructGeneralBox(BRect frame);
		BView				*constructCommandBox(BRect frame);
		BView				*constructColorBox(BRect frame);
		BView				*constructToolbarBox(BRect frame);
		void				ResetToDefaults(uint32 resetFlag);
		BMessage*			GetPrefsMessage(BString prefsID);
		
	private:
		BMessage			initialPreferences;
		BMessenger			*m_msgr;
		BView				*m_texBar;
		BView				*m_parent;						
		
		bool				m_colorPrefsChanged,
							m_fontSizeChanged,
							m_toolbarChanged
							;
};

#endif

