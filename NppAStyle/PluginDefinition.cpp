/***************************************************************
 * Name:        PluginDefinition.cpp
 * Purpose:     PluginDefinition
 * Author:      YWX (wxFortranIndent@163.com)
 * Created:     2015-7-25
 * Copyright:   (c) YWX <wxFortranIndent@163.com>
 *              Portions (c) 2026 Andreas Reichart <andreas.reichart@gmail.com>
 * Licence:     GNU General Public License, version 3
 * Modified:    Dec 2026, NppAStyle fork maintenance (Notepad++ 8.x wchar_t
 *              interface, AStyle 3.6 API); see CHANGELOG.md
 **************************************************************/

//this file is part of notepad++
//Copyright (C)2003 Don HO <donho@altern.org>
//
//This program is free software; you can redistribute it and/or
//modify it under the terms of the GNU General Public License
//as published by the Free Software Foundation; either
//version 2 of the License, or (at your option) any later version.
//
//This program is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.
//
//You should have received a copy of the GNU General Public License
//along with this program; if not, write to the Free Software
//Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#include <stdio.h>
#include <Shlwapi.h>
#include "PluginDefinition.h"
#include "menuCmdID.h"
#include "AboutDlg.h"
#include "NppAStyleOptionDlg.h"
#include "resource.h"
#include "astyle_main.h"
#include <sstream>
#include <tchar.h>
#include <string>
#include <vector>
#include "NppAStyleOption.h"

#pragma comment(lib,"shlwapi.lib")
#pragma comment(lib,"AStyleLib.lib")

// Plugin name (declared extern in PluginDefinition.h, defined once here)
const wchar_t* NPP_PLUGIN_NAME = L"NppAStyle";

// The plugin data that Notepad++ needs
FuncItem funcItem[nbFunc];

// The data of Notepad++ that you can use in your plugin commands
NppData nppData;
HINSTANCE hModule;

// dialog
AboutDlg aboutDlg;
AboutDlg readmeDlg( true );
NppAStyleOptionDlg astyleOptionDlg;

// option data
TCHAR NppAStyleConfigFilePath[MAX_PATH];
NppAStyleOptionSet astyleOptionSet;


TCHAR *initNppAStyleConfigFilePath( bool isInit )
{
	if( isInit == false )
	{
		return( NppAStyleConfigFilePath );
	}

	::SendMessage( nppData._nppHandle, NPPM_GETPLUGINSCONFIGDIR, MAX_PATH, ( LPARAM )NppAStyleConfigFilePath );
	if( ::PathFileExists( NppAStyleConfigFilePath ) == FALSE )
	{
		::CreateDirectory( NppAStyleConfigFilePath, NULL );
	}

	_sntprintf( NppAStyleConfigFilePath, MAX_PATH, TEXT( "%s\\%s.ini" ), NppAStyleConfigFilePath, NPP_PLUGIN_NAME );

	return( NppAStyleConfigFilePath );
}



// Initialize your plugin data here
// It will be called while plugin loading
void pluginInit( HANDLE hModule )
{
	::hModule = ( HINSTANCE )hModule;
}


//Clean up your plugin commands allocation (if any)
void commandMenuCleanUp();

// Here you can do the clean up, save the parameters (if any) for the next session
void pluginCleanUp()
{
	commandMenuCleanUp();
}


void formatCode();
void formatSelection();
void openOptionDlg();
void openAboutDlg();
void openReadMeDlg();

// Initialization of your plugin commands
// You should fill your plugins commands here
void commandMenuInit()
{
	//--------------------------------------------//
	//-- STEP 3. CUSTOMIZE YOUR PLUGIN COMMANDS --//
	//--------------------------------------------//
	// with function :
	// setCommand(int index,                      // zero based number to indicate the order of command
	//            TCHAR *commandName,             // the command name that you want to see in plugin menu
	//            PFUNCPLUGINCMD functionPointer, // the symbol of function (function pointer) associated with this command. The body should be defined below. See Step 4.
	//            ShortcutKey *shortcut,          // optional. Define a shortcut to trigger this command
	//            bool check0nInit                // optional. Make this menu item be checked visually
	//            );

	astyleOptionSet.loadConfigInfo();

	// Shortcut :
	// Following code makes the first command
	// bind to the shortcut Alt-F
	ShortcutKey *shKey = new ShortcutKey;
	shKey->_isAlt = true;
	shKey->_isCtrl = false;
	shKey->_isShift = false;
	shKey->_key = 0x5A; //VK_Z

	setCommand( 0, TEXT( "Format Code" ), formatCode, shKey, false );
	setCommand( 1, TEXT( "Format Selection" ), formatSelection, NULL, false );
	setCommand( 2, TEXT( "Options ..." ), openOptionDlg, NULL, false );
	// Notepad++ turns a menu entry with a NULL function pointer into an
	// MF_SEPARATOR menu line (see PluginsManager::addInMenuFromPMIndex);
	// the name "---" is just the conventional, self-documenting label.
	setCommand( 3, TEXT( "---" ), NULL, NULL, false );
	setCommand( 4, TEXT( "ReadMe ..." ), openReadMeDlg, NULL, false );
	setCommand( 5, TEXT( "About ..." ), openAboutDlg, NULL, false );

	aboutDlg.init( ( HINSTANCE )hModule, nppData );
	readmeDlg.init( ( HINSTANCE )hModule, nppData );
	astyleOptionDlg.init( ( HINSTANCE )hModule, nppData, & astyleOptionSet );
}

// Here you can do the clean up (especially for the shortcut)
void commandMenuCleanUp()
{
	// Don't forget to deallocate your shortcut here
	delete funcItem[0]._pShKey;
}


// This function help you to initialize your plugin commands
bool setCommand( size_t index, const wchar_t *cmdName, PFUNCPLUGINCMD pFunc, ShortcutKey *sk, bool check0nInit )
{
	if( index >= nbFunc )
		return false;

	// A NULL pFunc is Notepad++'s separator convention - accept it only for
	// the "---" entry; every real command must have a handler.
	if( !pFunc && 0 != ::lstrcmp( cmdName, TEXT( "---" ) ) )
		return false;

	lstrcpy( funcItem[index]._itemName, cmdName );
	funcItem[index]._pFunc = pFunc;
	funcItem[index]._init2Check = check0nInit;
	funcItem[index]._pShKey = sk;

	return true;
}


//----------------------------------------------//
//-- STEP 4. DEFINE YOUR ASSOCIATED FUNCTIONS --//
//----------------------------------------------//

HWND getNppCurrentScintilla()
{
	int which = 0;
	::SendMessage( nppData._nppHandle, NPPM_GETCURRENTSCINTILLA, 0, ( LPARAM )&which );
	return( ( which == 0 ) ? nppData._scintillaMainHandle : nppData._scintillaSecondHandle );
}

int getNppVersion()
{
	// version is packed as (major << 16) | minor - fits comfortably in int
	return ( int )::SendMessage( nppData._nppHandle, NPPM_GETNPPVERSION, TRUE, 0 );
}

int getNppCurrentLangId()
{
	int langType = 0;
	::SendMessage( nppData._nppHandle, NPPM_GETCURRENTLANGTYPE, 0, ( LPARAM )&langType );
	return langType;
}

static void formatRunProcCallback( const char *in, const char *out, HWND hwin, void * /*ctx*/ )
{
	if( 0 != strcmp( in, out ) )
		::SendMessage( hwin, SCI_SETTEXT, 0, ( LPARAM ) out );
}

// checksum balance of the most recent AStyleCode() run (formatter
// guarantees in/out characters match when formatting only re-arranges);
// checked by formatSelection() before splicing the result back in
static int g_lastChecksumDiff = 0;

void AStyleCode( const char *textBuffer, const NppAStyleOption &m_astyleOption, fpRunProc fpRunProcHandler, HWND hwin, void *ctx )
{
	astyle::ASFormatter formatter;

	m_astyleOption.setFormatterOption( formatter );

	// 0 C, 1 C++, 2 Java, 3 C#, 4 Objective-C, 5 JavaScript
	if( m_astyleOption.languageMode == 0 || m_astyleOption.languageMode == 1 )
	{
		formatter.setCStyle();
		formatter.setModeManuallySet( true );
	}
	else if( m_astyleOption.languageMode == 2 )
	{
		formatter.setJavaStyle();
		formatter.setModeManuallySet( true );
	}
	else if( m_astyleOption.languageMode == 3 )
	{
		formatter.setSharpStyle();
		formatter.setModeManuallySet( true );
	}
	else if( m_astyleOption.languageMode == 4 )
	{
		formatter.setObjCStyle();
		formatter.setModeManuallySet( true );
	}
	else if( m_astyleOption.languageMode == 5 )
	{
		formatter.setJSStyle();
		formatter.setModeManuallySet( true );
	}

	if( m_astyleOption.isSameAsNppCurView )
	{
		bool isUseSpace = false;
		int iTabSize = 4;
		HWND curScintilla = getNppCurrentScintilla();

		isUseSpace = 0 == ::SendMessage( curScintilla, SCI_GETUSETABS, 0, 0 );
		iTabSize = ( int )::SendMessage( curScintilla, SCI_GETTABWIDTH, 0, 0 );

		if( isUseSpace == false )
		{
			formatter.setTabIndentation( iTabSize, false );
		}
		else
		{
			formatter.setSpaceIndentation( iTabSize );
		}
	}

	std::stringstream in( textBuffer );
	astyle::ASStreamIterator<std::stringstream> streamIterator( &in );
	std::ostringstream out;
	formatter.init( &streamIterator );

	while( formatter.hasMoreLines() )
	{
		out << formatter.nextLine();
		if( formatter.hasMoreLines() )
			out << streamIterator.getLastOutputEOL();
		else
		{
			// this can happen if the file if missing a closing bracket and break-blocks is requested
			if( formatter.getIsLineReady() )
			{
				out << streamIterator.getLastOutputEOL();
				out << formatter.nextLine();
			}
		}
	}

	g_lastChecksumDiff = formatter.getChecksumDiff();

	fpRunProcHandler( textBuffer, out.str().c_str(), hwin, ctx );
}


// Common preflight checks for formatCode() and formatSelection():
// maps the document language to an AStyle mode (0 C, 1 C++, 2 Java, 3 C#,
// 4 Objective-C, 5 JavaScript) and returns the matching option set, or NULL
// (after showing a message box) if formatting cannot run on this document.
static const NppAStyleOption *preflightFormatting( int &languageMode )
{
	int langType;
	::SendMessage( nppData._nppHandle, NPPM_GETCURRENTLANGTYPE, 0, ( LPARAM )&langType );

	if( langType == L_C )
	{
		languageMode = 0;
	}
	else if( langType == L_CPP )
	{
		languageMode = 1;
	}
	else if( langType == L_JAVA )
	{
		languageMode = 2;
	}
	else if( langType == L_CS )
	{
		languageMode = 3;
	}
	else if( langType == L_OBJC )
	{
		languageMode = 4;
	}
	else if( langType == L_JAVASCRIPT )
	{
		languageMode = 5;
	}
	else
	{
		::MessageBox( nppData._nppHandle, TEXT( "NppAStyle supports only C, C++, Objective-C, C#, Java and JavaScript documents." ), TEXT( "NppAStyle Message" ), MB_ICONINFORMATION | MB_OK );
		return NULL;
	}

	if( astyleOptionSet.languageAStyleOption[languageMode].formattingStyle == 0 )
	{
		::MessageBox( nppData._nppHandle, TEXT( "No Brace Style is selected for this language.\nOpen \"NppAStyle => Options ...\" and choose a Brace Style first." ), TEXT( "NppAStyle Message" ), MB_ICONINFORMATION | MB_OK );
		return NULL;
	}

	HWND curScintilla = getNppCurrentScintilla();

	bool isReadOnly = 0 != ::SendMessage( curScintilla, SCI_GETREADONLY, 0, 0 );
	if( isReadOnly )
	{
		::MessageBox( nppData._nppHandle, TEXT( "Current document is read-only !" ), TEXT( "NppAStyle Message" ), MB_ICONWARNING | MB_OK );
		return NULL;
	}

	return & astyleOptionSet.languageAStyleOption[languageMode];
}


void formatCode()
{
	int languageMode = 0;
	const NppAStyleOption *m_astyleOption = preflightFormatting( languageMode );
	if( m_astyleOption == NULL )
		return;

	HWND curScintilla = getNppCurrentScintilla();

	// sptr_t is Scintilla's pointer-sized signed type - use it for buffer
	// length and positions so documents > 2 GB cannot silently truncate
	sptr_t textSize = ::SendMessage( curScintilla, SCI_GETLENGTH, 0, 0 );
	textSize += 1;
	char *textBuffer = ( char * )::malloc( ( size_t )textSize );
	if( textBuffer == NULL )
	{
		::MessageBox( nppData._nppHandle, TEXT( "Not enough memory to format this document !" ), TEXT( "NppAStyle Message" ), MB_ICONERROR | MB_OK );
		return;
	}
	::SendMessage( curScintilla, SCI_GETTEXT, ( WPARAM )textSize, ( LPARAM )textBuffer );

	const sptr_t pos_cur = ::SendMessage( curScintilla, SCI_GETCURRENTPOS, 0, 0 );
	const sptr_t lineNumber_cur = ::SendMessage( curScintilla, SCI_LINEFROMPOSITION, ( WPARAM )pos_cur, 0 );

	AStyleCode( textBuffer, * m_astyleOption, formatRunProcCallback, curScintilla, NULL );

	::SendMessage( curScintilla, SCI_GOTOLINE, ( WPARAM )lineNumber_cur, 0 );

	::free( textBuffer );
}


//----------------------------------------------//
//-- STEP 5. FORMAT SELECTION SUPPORT         --//
//----------------------------------------------//

// Artistic Style cannot format part of a file: ASFormatter always formats a
// complete source unit and derives the indentation from the surrounding
// context (the vendored 3.6.29 exposes no begin/end "formatting off" region
// markers, see astyle.h). Format Selection is therefore an approximation:
// the selected lines are wrapped in synthetic scope blocks that reproduce
// the brace depth in front of the selection, formatted, and unwrapped again.
// The depth is only counted lexically, so unusual code before the selection
// (#if/#endif blocks whose braces do not pair up, boundaries splitting a
// comment/string/statement, unbalanced braces) can shift the result by one
// indent level - never corrupt it, and one Undo restores it. AStyle's
// checksum guard below catches fragments it cannot parse at all. This is
// documented for users in readme.txt, section "Limitations of Format
// Selection" - keep both in sync when changing the algorithm.

// Counts the curly-brace nesting level at the end of 'text' with a light
// lexical scan that skips line/block comments, string and character
// literals (with backslash escapes) and backslash line continuations.
// The result drives the indent compensation of formatSelection(); it is
// deliberately approximate for pathological input (unbalanced quotes in
// dead code, preprocessor conditionals that split braces), which can only
// shift the fragment's base indent, never corrupt it.
static int countBraceDepth( const char *text )
{
	int depth = 0;
	for( const char *p = text; *p; ++p )
	{
		const char ch = * p;
		if( ch == '/' && p[1] == '/' )
		{
			while( * ++p && * p != '\n' ) {}
			--p;
		}
		else if( ch == '/' && p[1] == '*' )
		{
			for( p += 2; *p && !(*p == '*' && p[1] == '/'); ++p ) {}
			if( *p )
				p += 2;
		}
		else if( ch == '"' || ch == '\'' )
		{
			const char quote = ch;
			for( ++p; *p && *p != quote; ++p )
			{
				if( *p == '\\' && p[1] )
					++p;
				if( *p == '\n' )
					break; // unterminated literal - give up on this line
			}
		}
		else if( ch == '\\' && ( p[1] == '\n' || ( p[1] == '\r' && p[2] == '\n' ) ) )
		{
			p += ( p[1] == '\r' ) ? 2 : 1; // preprocessor line continuation
		}
		else if( ch == '{' )
			++depth;
		else if( ch == '}' && depth > 0 )
			--depth;
	}
	return depth;
}

// Splits [begin,end) into lines WITHOUT their EOL characters.
static std::vector<std::string> splitLines( const char *begin, const char *end )
{
	std::vector<std::string> lines;
	const char *lineStart = begin;
	for( const char *p = begin; p < end; ++p )
	{
		if( * p == '\n' )
		{
			size_t len = ( size_t )( p - lineStart );
			if( len > 0 && lineStart[len - 1] == '\r' )
				--len;
			lines.push_back( std::string( lineStart, len ) );
			lineStart = p + 1;
		}
	}
	if( lineStart < end )
		lines.push_back( std::string( lineStart, ( size_t )( end - lineStart ) ) );
	return lines;
}

// Callback that splices the formatted fragment back into the document,
// replacing exactly the snapped selection range. 'ctx' describes that
// range plus the wrapper that AStyleCode() was fed; the callback strips
// the synthetic wrapper lines from the formatted output before inserting.
// The caller surrounds the whole replacement with one undo action.
struct SelectionReplaceCtx
{
	sptr_t anchor;          // range start
	sptr_t caret;           // range end
	int depth;              // number of synthetic wrapper blocks
	const std::string *eol; // document EOL for the rejoin
	bool isApplied;         // set once the formatted fragment was spliced in
};

static void formatReplaceSelectionCallback( const char * /*in*/, const char *out, HWND hwin, void *ctx )
{
	SelectionReplaceCtx &replaceCtx = *( SelectionReplaceCtx * )ctx;
	replaceCtx.isApplied = false;

	// safety net: AStyle only ever re-arranges characters (it is checksum
	// safe by design) - if the checksums diverge the fragment was not
	// understood, so leave the document untouched
	if( 0 != g_lastChecksumDiff )
		return;

	// AStyle may re-flow the wrapper (e.g. attach the '{' to 'if(0)'), so
	// strip the first and last 'depth' output lines rather than searching
	// for the marker text.
	const std::vector<std::string> outLines = splitLines( out, out + strlen( out ) );
	if( outLines.size() < ( size_t )replaceCtx.depth * 2 )
		return;

	std::string spliceText;
	for( size_t i = ( size_t )replaceCtx.depth;
	     i + ( size_t )replaceCtx.depth < outLines.size(); ++i )
	{
		if( !spliceText.empty() )
			spliceText += * replaceCtx.eol;
		spliceText += outLines[i];
	}
	// the original range ended on a complete line (incl. its EOL)
	spliceText += * replaceCtx.eol;

	::SendMessage( hwin, SCI_DELETERANGE, ( WPARAM )replaceCtx.anchor, ( LPARAM )( replaceCtx.caret - replaceCtx.anchor ) );
	::SendMessage( hwin, SCI_INSERTTEXT, ( WPARAM )replaceCtx.anchor, ( LPARAM )spliceText.c_str() );
	replaceCtx.isApplied = true;
}

void formatSelection()
{
	int languageMode = 0;
	const NppAStyleOption *m_astyleOption = preflightFormatting( languageMode );
	if( m_astyleOption == NULL )
		return;

	HWND curScintilla = getNppCurrentScintilla();

	// SCI_GETSELECTION* returns the selection with the anchor always
	// before the caret
	const sptr_t selAnchor = ::SendMessage( curScintilla, SCI_GETSELECTIONSTART, 0, 0 );
	const sptr_t selCaret = ::SendMessage( curScintilla, SCI_GETSELECTIONEND, 0, 0 );
	if( selAnchor >= selCaret )
	{
		::MessageBox( nppData._nppHandle, TEXT( "No text is selected.\nSelect the code you want to format, or use \"NppAStyle => Format Code\" to format the whole document." ), TEXT( "NppAStyle Message" ), MB_ICONINFORMATION | MB_OK );
		return;
	}

	// Snap the selection to whole lines (AStyle works line-oriented and a
	// mid-line fragment is syntactically ambiguous); the whole text up to
	// the selection end must fit into a char-indexed buffer.
	const sptr_t rangeStart = ::SendMessage( curScintilla, SCI_POSITIONFROMLINE,
		( WPARAM )::SendMessage( curScintilla, SCI_LINEFROMPOSITION, ( WPARAM )selAnchor, 0 ), 0 );
	sptr_t lineEnd = ::SendMessage( curScintilla, SCI_GETLINEENDPOSITION,
		( WPARAM )::SendMessage( curScintilla, SCI_LINEFROMPOSITION, ( WPARAM )selCaret, 0 ), 0 );
	const sptr_t docLength = ::SendMessage( curScintilla, SCI_GETLENGTH, 0, 0 );
	lineEnd += 1; // include the line's EOL, so the fragment ends on a complete line
	if( lineEnd > docLength )
		lineEnd = docLength;

	const sptr_t prefixLength = rangeStart;
	const sptr_t rangeLength = lineEnd - rangeStart;

	const size_t allocSize = ( size_t )prefixLength + ( size_t )rangeLength + 1;
	char *textBuffer = ( char * )::malloc( allocSize );
	if( textBuffer == NULL )
	{
		::MessageBox( nppData._nppHandle, TEXT( "Not enough memory to format this document !" ), TEXT( "NppAStyle Message" ), MB_ICONERROR | MB_OK );
		return;
	}

	// SCI_GETTEXT is NUL-terminated, so prefixLength bytes are the exact
	// text before the selection
	::SendMessage( curScintilla, SCI_GETTEXT, ( WPARAM )allocSize, ( LPARAM )textBuffer );
	const std::string fragment( textBuffer + prefixLength, ( size_t )rangeLength );

	// Indent compensation: AStyle would format the fragment as top-level
	// code and strip the outer nesting. Wrap it in a dummy block per brace
	// level the fragment has at the selection start and let the callback
	// strip the wrapper from the formatted result again.
	const int depth = countBraceDepth( textBuffer );
	::free( textBuffer );

	if( depth > 32 )
	{
		// absurd nesting (most likely unbalanced braces before the
		// selection) - refuse instead of producing garbage
		::MessageBox( nppData._nppHandle, TEXT( "Cannot determine the indentation level before the selection.\nUse \"NppAStyle => Format Code\" to format the whole document instead." ), TEXT( "NppAStyle Message" ), MB_ICONWARNING | MB_OK );
		return;
	}

	// keep the document's EOL style for the wrapper and the rejoin
	const std::string eol = ( fragment.find( "\r\n" ) != std::string::npos ) ? "\r\n" : "\n";

	std::string wrapped = fragment;
	for( int i = 0; i < depth; ++i )
		wrapped = "if(0)" + eol + "{" + eol + wrapped;

	SelectionReplaceCtx replaceCtx = { rangeStart, lineEnd, depth, & eol, false };

	// group delete + insert as a single undo step and keep the formatted
	// range selected (AGENTS.md issue #4 for this command)
	::SendMessage( curScintilla, SCI_BEGINUNDOACTION, 0, 0 );
	AStyleCode( wrapped.c_str(), * m_astyleOption, formatReplaceSelectionCallback, curScintilla, & replaceCtx );
	::SendMessage( curScintilla, SCI_ENDUNDOACTION, 0, 0 );

	if( ! replaceCtx.isApplied )
	{
		// the checksum guard (or the wrapper strip) rejected the fragment -
		// tell the user instead of doing nothing silently
		::MessageBox( nppData._nppHandle, TEXT( "The selected fragment could not be formatted.\nThe document was left unchanged.\n\nAStyle formats complete source units, not arbitrary parts of a file - see \"NppAStyle => ReadMe ...\" (Limitations of Format Selection). Use \"NppAStyle => Format Code\" to format the whole document." ), TEXT( "NppAStyle Message" ), MB_ICONWARNING | MB_OK );
		return;
	}

	const sptr_t newLength = ::SendMessage( curScintilla, SCI_GETLENGTH, 0, 0 );
	const sptr_t newCaret = newLength - ( docLength - lineEnd );
	if( newCaret >= rangeStart )
		::SendMessage( curScintilla, SCI_SETSEL, ( WPARAM )rangeStart, ( WPARAM )newCaret );
}

void openOptionDlg()
{
	astyleOptionDlg.doDialog();
}

void openReadMeDlg()
{
	readmeDlg.doDialog();
}

void openAboutDlg()
{
	aboutDlg.doDialog();
}
