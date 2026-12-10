#ifndef DOC_VIEW_H
#define DOC_VIEW_H

#include <Rect.h>
#include <Bitmap.h>
#include <View.h>

class DocView : public BView
{
	public:
		DocView(BRect frame);
		virtual				~DocView();
		
		virtual void		Draw(BRect r);
			
	private:
		BBitmap				*m_logo;		
};

#endif
