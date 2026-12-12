/***************************************************************
 * Name:        NppAStyleOptionDlg.h
 * Purpose:     declaration of NppAStyleOptionDlg
 * Author:      YWX (wxFortranIndent@163.com)
 * Created:     2015-7-31
 * Copyright:   (c) YWX <wxFortranIndent@163.com>
 * Licence:     GNU General Public License, version 3
 **************************************************************/

#ifndef _NPP_ASTYLE_OPTION_DLG_H_
#define _NPP_ASTYLE_OPTION_DLG_H_

#include "StaticDialog.h"
#include "PluginInterface.h"
#include "NppAStyleOption.h"

class NppAStyleOptionDlg : public StaticDialog
{
	enum enumIndexOptionSet { indexBraceModifyOptions, indexIndentationOptions, indexPaddingOptions, indexFormattingOptions, indexObjectiveCOptions, indexOptionSet_Len };

public:
	NppAStyleOptionDlg() : StaticDialog(), astyleOptionSet( NULL ), m_astyleOption( NULL ), m_isBackupValid( false ), m_languageMode( 0 ), m_indexOptionSet( 0 ) {};
	~NppAStyleOptionDlg();

	void init( HINSTANCE hInst, NppData nppData, NppAStyleOptionSet *pAstyleOptionSet )
	{
		_nppData = nppData;
		astyleOptionSet = pAstyleOptionSet;
		m_textPreviewCode = 0;
		Window::init( hInst, nppData._nppHandle );
	};

	void doDialog();

	inline HWND GetDlgItem( const UINT id ) { return ::GetDlgItem( _hSelf, id ); }
	inline INT_PTR SendDlgItemMessage( const UINT id, UINT Msg, WPARAM wParam, LPARAM lParam )
	{
		return ::SendDlgItemMessage( _hSelf, id, Msg, wParam, lParam );
	}

protected :
	virtual INT_PTR CALLBACK run_dlgProc( UINT message, WPARAM wParam, LPARAM lParam );
	void optionImportExport( bool isImport );

	INT_PTR CALLBACK DlgOptionProc( UINT Message, WPARAM wParam, LPARAM lParam );

	void initDlgOptionControl();
	void showDlgOptionControl();
	void showDlgControlRange( const UINT idStart, const UINT idEnd, const bool isShow, const bool isEnable = true );
	void initDlgComboList();
	void initPreviewCtrl();
	void initDlgControl();
	void updateDlgTabsetting();
	void updateDlgLangSetting( bool isUpdateGUI );
	void updateDlgPreviewText();
	// copies the controls' state of the currently displayed language back
	// into the shared option set, so switching languages or pressing OK
	// never drops edits made for another language
	void commitDlgOptionChanges();
	// reverts all six language option sets to the snapshot taken in
	// doDialog() (used by Cancel and by the window close button)
	void restoreOptionSetBackup();

private:
	/* Handles */
	NppData _nppData;

	NppAStyleOptionSet *astyleOptionSet;
	NppAStyleOption *m_astyleOption;
	const char *m_textPreviewCode;

	// snapshot of all six language option sets taken when the dialog opens;
	// OK persists the live set, Cancel restores this one so in-memory edits
	// are discarded together with the INI write
	NppAStyleOptionSet m_optionSetBackup;
	bool m_isBackupValid;

	int m_languageMode;

	int m_indexOptionSet;
};

#endif // _NPP_ASTYLE_OPTION_DLG_H_
