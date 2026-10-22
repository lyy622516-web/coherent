
// Domestic_Board_6c.h : main header file for the PROJECT_NAME application
//

#pragma once

#ifndef __AFXWIN_H__
	#error "include 'stdafx.h' before including this file for PCH"
#endif

#include "resource.h"		// main symbols


// CDomestic_Board_6cApp:
// See Domestic_Board_6c.cpp for the implementation of this class
//

class CDomestic_Board_6cApp : public CWinApp
{
public:
	CDomestic_Board_6cApp();

// Overrides
public:
	virtual BOOL InitInstance();

// Implementation

	DECLARE_MESSAGE_MAP()
};

extern CDomestic_Board_6cApp theApp;