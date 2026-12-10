#ifndef BETEX_H
#define BETEX_H

#include <Message.h>
#include <Application.h>
#include <Alert.h>
#include <Path.h>
#include "MainWindow.h"

class BeTeX : public BApplication
{
	public:
		BeTeX();
		virtual				~BeTeX();
		
		virtual void		AboutRequested();
		virtual void		RefsReceived(BMessage* message);
		virtual bool		QuitRequested();
	
	private:
		MainWindow			*m_mainWindow;
		BAlert				*m_aboutBetex;
		BPath				m_prefsPath;		
};

#endif 
