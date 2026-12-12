/***************************************************************
 * Name:        AboutDlg.cpp
 * Purpose:     Class AboutDlg
 * Author:      YWX (wxFortranIndent@163.com)
 * Created:     2015-7-25
 * Copyright:   (c) YWX <wxFortranIndent@163.com>
 *              Portions (c) 2026 Andreas Reichart <andreas.reichart@gmail.com>
 * Licence:     GNU General Public License, version 3
 * Modified:    Dec 2026, NppAStyle fork maintenance (About dialog renders a
 *              runtime-composed header plus the about.txt text resource via
 *              Scintilla); see CHANGELOG.md
 **************************************************************/

#include "PluginDefinition.h"
#include "AboutDlg.h"
#include "NppAStyleVersion.h"
#include "resource.h"
#include <cstdio>
#include <string>


// Builds the dynamic header of the About dialog from the version macros in
// NppAStyleVersion.h - the single source of truth for versions, dates, hashes
// and contributors. The static prose lives in about.txt (READMEDATA resource).
static std::string buildAboutHeader()
{
	std::string about;
	char line[ 512 ];

	::sprintf( line, "%s - %s\r\n", NPPASTYLE_NAME_STRING, NPPASTYLE_FULLNAME_STRING );
	about += line;
	about += "================================================\r\n\r\n";

	::sprintf( line, "Release:      %s  (%s)\r\n", NPPASTYLE_CONTR_RELEASE_STRING, NPPASTYLE_CONTR_RELEASEDATE );
	about += line;
	::sprintf( line, "Maintainer:   %s\r\n", NPPASTYLE_CONTRIBUTOR );
	about += line;
	about += "Website:      https://github.com/andreasreichart/NppAStyle\r\n\r\n";

	about += "Based on\r\n";
	about += "--------\r\n";
	::sprintf(line, "Fork of:              github.com/ywx/NppAStyle\r\n");
	about += line;
	::sprintf(line, "Base version:         %s (%s) @ %s\r\n", NPPASTYLE_VERSION_STRING, NPPASTYLE_VERSION_RELEASEDATE, NPPASTYLE_YWX_FORK_HASH);
	about += line;
	::sprintf(line, "Author:               %s <%s>\r\n", NPPASTYLE_AUTHOR_STRING, NPPASTYLE_VERSION_AUTHOR_MAIL);
	about += line;
	::sprintf(line, "Formatter Library:    Artistic Style - Version %s @ %s\r\n", ASTYLE_VERSION_CODE, ASTYLE_VERSION_HASH);
	about += line;
//	::sprintf( line, "AStyle source commit: %s\r\n", ASTYLE_VERSION_HASH );
//	about += line;

	return about;
}


void AboutDlg::doDialog()
{
	if( !isCreated() )
	{
		if( m_isReadMeDlg )
		{
			create( IDD_README_DLG );
		}
		else
		{
			create( IDD_ABOUT_DLG );
		}
	}

	goToCenter();
}


INT_PTR CALLBACK AboutDlg::run_dlgProc( UINT Message, WPARAM wParam, LPARAM lParam )
{
	switch( Message )
	{
		case WM_INITDIALOG :
			{
				int resId  = m_isReadMeDlg ? txt_Readme : txt_About;
				int ctrlId = m_isReadMeDlg ? IDC_TXT_README : IDC_TXT_ABOUT;

				HRSRC hRsrc = ::FindResource( _hInst , MAKEINTRESOURCE(resId), (LPCTSTR) TEXT("READMEDATA") );
				if( 0 == hRsrc )
				{
					::MessageBox( _nppData._nppHandle, TEXT("Error cannot Find text resource!!!"), TEXT("NppAStyle Message"), MB_ICONSTOP | MB_OK );
					return TRUE;
				}

				HGLOBAL hGlobal = ::LoadResource( _hInst, hRsrc );
				if( 0 == hGlobal )
				{
					::MessageBox( _nppData._nppHandle, TEXT("Error cannot Load text resource!!!"), TEXT("NppAStyle Message"), MB_ICONSTOP | MB_OK );
					return TRUE;
				}

				char * pData = ( char * ) ::LockResource( hGlobal );
				if( pData == 0 )
				{
					::MessageBox( _nppData._nppHandle, TEXT("Error cannot Lock text resource!!!"), TEXT("NppAStyle Message"), MB_ICONSTOP | MB_OK );
					return TRUE;
				}

				// for the About dialog, compose the dynamic header from the
				// version macros and prepend it to the static about.txt text
				std::string text;
				if( !m_isReadMeDlg )
					text = buildAboutHeader() + std::string( pData );
				else
					text = std::string( pData );

				HWND hWndCtrl = ::GetDlgItem( _hSelf, ctrlId );
				::SendMessage( hWndCtrl, SCI_SETCODEPAGE, SC_CP_UTF8, 0 );
				::SendMessage( hWndCtrl, SCI_STYLESETSIZE, STYLE_DEFAULT, 9 );
				::SendMessage( hWndCtrl, SCI_STYLESETFONT, STYLE_DEFAULT, (LPARAM) "Courier New" );
				::SendMessage( hWndCtrl, SCI_SETMARGINWIDTHN, 1, 0 );
				::SendMessage( hWndCtrl, SCI_USEPOPUP, 0, 0 );
				::SendMessage( hWndCtrl, SCI_SETWRAPMODE, SC_WRAP_WORD, 0 );
				::SendMessage( hWndCtrl, SCI_SETREADONLY, 0, 0 );
				::SendMessage( hWndCtrl, SCI_SETTEXT, 0, ( LPARAM ) text.c_str() );
				::SendMessage( hWndCtrl, SCI_SETREADONLY, 1, 0 );
				return TRUE;
			}
			break;
		case WM_COMMAND :
			{
				switch( wParam )
				{
					case IDOK :
					case IDCANCEL :
						{
							display( FALSE );
							return TRUE;
						}
						break;
					default :
						break;
				}
			}
			break;
		default :
			break;
	}
	return FALSE;
}

