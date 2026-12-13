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
void pluginInit( HANDLE hMod )
{
	::hModule = ( HINSTANCE )hMod;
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
void undoLastFormatting();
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
	setCommand( 2, TEXT( "Undo Last Formatting" ), undoLastFormatting, NULL, false );
	setCommand( 3, TEXT( "Options ..." ), openOptionDlg, NULL, false );
	// Notepad++ turns a menu entry with a NULL function pointer into an
	// MF_SEPARATOR menu line (see PluginsManager::addInMenuFromPMIndex);
	// the name "---" is just the conventional, self-documenting label.
	setCommand( 4, TEXT( "---" ), NULL, NULL, false );
	setCommand( 5, TEXT( "ReadMe ..." ), openReadMeDlg, NULL, false );
	setCommand( 6, TEXT( "About ..." ), openAboutDlg, NULL, false );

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

/**
 * @brief SCI_SETTEXT callback for whole-file formatting.
 *
 * Replaces the document text only when the formatter produced a
 * different result (no-op runs leave undo/selection untouched).
 *
 * @param in   original document text (NUL terminated)
 * @param out  formatted document text (NUL terminated)
 * @param hwin Scintilla view of the document
 * @param ctx  unused (NULL) - full-file runs need no splice context
 */
static void formatRunProcCallback( const char *in, const char *out, HWND hwin, void * /*ctx*/ )
{
	if( 0 != strcmp( in, out ) )
		::SendMessage( hwin, SCI_SETTEXT, 0, ( LPARAM ) out );
}

// checksum balance of the most recent AStyleCode() run (formatter
// guarantees in/out characters match when formatting only re-arranges);
// checked by formatSelection() before splicing the result back in
static int g_lastChecksumDiff = 0;

/// A position in the pre-formatting document, kept for relocation into
/// the formatted text (see mapFullFormatPos()).
struct FullFormatPos
{
	sptr_t pos;            ///< position in the original document
	const char *oldText;   ///< NUL terminated original document text (borrowed)
};

/**
 * @brief Counts whitespace characters in the first @p count bytes.
 * @param text  character buffer
 * @param count number of leading bytes to examine
 * @returns number of ' ', '\\t', '\\r' and '\\n' bytes
 */
static size_t wsCount( const char *text, size_t count )
{
	size_t n = 0;
	for( size_t i = 0; i < count; ++i )
		if( text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\n' )
			++n;
	return n;
}

/**
 * @brief True for the bytes treated as whitespace by the position mapper.
 * @param ch byte to classify
 * @returns true for ' ', '\\t', '\\r', '\\n'
 */
static bool isWsChar( char ch )
{
	return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
}

/**
 * @brief Fetches the whole text of a Scintilla view.
 * @param curScintilla target Scintilla control
 * @returns the document text (may contain any bytes; length = size())
 */
static std::string getScintillaText( HWND curScintilla )
{
	const sptr_t len = ::SendMessage( curScintilla, SCI_GETLENGTH, 0, 0 );
	std::vector<char> buf( ( size_t ) len + 1, '\0' );
	::SendMessage( curScintilla, SCI_GETTEXT, ( WPARAM ) len + 1, ( LPARAM ) buf.data() );
	return std::string( buf.data(), ( size_t ) len );
}

/**
 * @brief Maps a pre-formatting document position onto the formatted text.
 *
 * AStyle is checksum-safe by design: the sequence of NON-whitespace
 * characters is identical in input and output. The position is therefore
 * mapped by its rank in that non-whitespace stream instead of by
 * line/column - line numbers mean nothing after a re-format that inserts
 * or removes lines. A caret inside a whitespace gap keeps its relative
 * spot inside the (possibly re-sized) gap.
 *
 * Contract verified by tests/algorithm/test_format_position_map.py.
 *
 * @param fp       position plus borrowed pre-formatting text
 * @param newText  current (formatted) document text
 * @returns position in @p newText, clamped to [0, newText.size()]
 */
static sptr_t mapFullFormatPos( const FullFormatPos &fp, const std::string &newText )
{
	const char *oldText = fp.oldText;
	const size_t oldLen = strlen( oldText );
	const size_t newLen = newText.size();
	const char *newTextP = newText.c_str();
	const sptr_t pos = fp.pos < 0 ? 0 : ( fp.pos > ( sptr_t ) oldLen ? ( sptr_t ) oldLen : fp.pos );

	// rank = non-ws chars strictly before pos; the surrounding ws runs
	size_t q = ( size_t ) pos;
	while( q > 0 && isWsChar( oldText[q - 1] ) )
		--q;
	size_t p = ( size_t ) pos;
	while( p < oldLen && isWsChar( oldText[p] ) )
		++p;
	const size_t rank = q - wsCount( oldText, q );   // non-ws chars before pos
	const size_t m = ( size_t ) pos - q;   // ws run left of pos (all ws)
	const size_t k = p - ( size_t ) pos;   // ws run right of pos (all ws)

	// position of the non-ws char with the given rank in newText,
	// or newLen when the text holds fewer code chars than 'rank'
	auto charAtRank = [newTextP, newLen]( size_t wanted ) -> size_t
	{
		size_t nonWs = 0;
		for( size_t i = 0; i < newLen; ++i )
		{
			if( ! isWsChar( newTextP[i] ) )
			{
				if( nonWs == wanted )
					return i;
				++nonWs;
			}
		}
		return newLen;
	};

	if( p < oldLen )
	{
		if( m == 0 )
		{
			// caret directly after a code char (or at doc start): follow
			// that char's copy, so line splitting of the char keeps the
			// caret glued to it
			if( rank == 0 )
				return ( sptr_t ) charAtRank( 0 );
			const size_t C = charAtRank( rank - 1 );
			return C >= newLen ? ( sptr_t ) newLen : ( sptr_t ) C + 1;
		}
		// caret inside a ws gap: locate the copy of the next code char
		// (rank) and keep the relative spot in the (re-sized) gap
		const size_t P = charAtRank( rank );
		if( P >= newLen )
			return ( sptr_t ) newLen;
		size_t Q = P;
		while( Q > 0 && isWsChar( newTextP[Q - 1] ) )
			--Q;
		const size_t K = P - Q;                    // ws run left of the copy
		return ( sptr_t )( P - ( K * m ) / ( m + k ) );
	}

	// pos is at/after the last non-ws character (trailing ws or EOF):
	// follow the copy of the LAST non-ws character instead
	if( q == 0 )
		return 0;                                  // empty / ws-only document
	const size_t C = charAtRank( rank - 1 );
	if( C >= newLen )
		return ( sptr_t ) newLen;                  // new text has fewer code chars
	return ( sptr_t ) C + 1;                       // directly after the copy
}

/**
 * @brief Runs Artistic Style over a text and hands the result to a callback.
 *
 * Builds an ASFormatter from @p m_astyleOption (per-language mode, plus
 * optional tab/tab-width sync with the current Notepad++ view), pumps the
 * text through an ASStreamIterator and invokes the handler with input and
 * output. Records the formatter's checksum balance in g_lastChecksumDiff.
 *
 * @param textBuffer           source text (NUL terminated)
 * @param m_astyleOption       option set for the active language
 * @param fpRunProcHandler     receives (in, out, window, ctx)
 * @param hwin                 window handle passed through to the handler
 * @param ctx                  callback-specific context (may be NULL)
 */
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
		// N++ tab model -> AStyle indentation mode (issue #7):
		// "Insert tabs"   -> indent=tab     (tabs for indentation,
		//                                    spaces for alignment)
		// "Insert spaces" -> indent=spaces
		// SCI_GETINDENT (Scintilla's "use tabs to indent" flag) is not set
		// by the Notepad++ tab settings dialog and would contradict the
		// visible "Insert tabs/spaces" radio, so it is deliberately not
		// consulted here; the tab width always comes from SCI_GETTABWIDTH.
		const HWND curScintilla = getNppCurrentScintilla();

		const bool isUseTabs = 0 != ::SendMessage( curScintilla, SCI_GETUSETABS, 0, 0 );
		const int iTabSize = ( int )::SendMessage( curScintilla, SCI_GETTABWIDTH, 0, 0 );

		if( isUseTabs )
			formatter.setTabIndentation( iTabSize, false );
		else
			formatter.setSpaceIndentation( iTabSize );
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


/**
 * @brief Common preflight checks for formatCode() and formatSelection().
 *
 * Maps the document language to an AStyle mode (0 C, 1 C++, 2 Java,
 * 3 C#, 4 Objective-C, 5 JavaScript), rejects unsupported languages,
 * missing brace-style selection and read-only documents with a message
 * box.
 *
 * @param languageMode out-param: the selected AStyle mode (only valid on success)
 * @returns the per-language option set, or NULL if formatting cannot run
 */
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


/**
 * @brief Undoes the most recent undoable action with caret-staying behavior.
 *
 * Scintilla's own undo moves the caret to the change and selects the
 * restored range (and can coalesce several user actions into one step).
 * A NppAStyle formatting run is always a single undo action, so this
 * command: remembers caret and selection, performs the undo, and puts
 * the caret back at the position it was on when the command was invoked
 * (old text shown selected only when the caret sat inside the restored
 * range). This keeps the N++ Edit => Undo behavior untouched.
 */
void undoLastFormatting()
{
	HWND curScintilla = getNppCurrentScintilla();

	const bool canUndo = 0 != ::SendMessage( curScintilla, SCI_CANUNDO, 0, 0 );
	if( ! canUndo )
	{
		::MessageBox( nppData._nppHandle, TEXT( "There is nothing to undo in the current document." ), TEXT( "NppAStyle Message" ), MB_ICONINFORMATION | MB_OK );
		return;
	}

	const sptr_t oldStart = ::SendMessage( curScintilla, SCI_GETSELECTIONSTART, 0, 0 );
	const sptr_t oldEnd = ::SendMessage( curScintilla, SCI_GETSELECTIONEND, 0, 0 );
	const sptr_t oldCaret = ::SendMessage( curScintilla, SCI_GETCURRENTPOS, 0, 0 );

	::SendMessage( curScintilla, SCI_UNDO, 0, 0 );

	// the restored (old) range after the undo - Scintilla selects it
	const sptr_t changeStart = ::SendMessage( curScintilla, SCI_GETSELECTIONSTART, 0, 0 );
	const sptr_t changeEnd = ::SendMessage( curScintilla, SCI_GETSELECTIONEND, 0, 0 );

	const sptr_t docLength = ::SendMessage( curScintilla, SCI_GETLENGTH, 0, 0 );
	const auto clamp = [docLength]( sptr_t p ) -> sptr_t
	{
		if( p < 0 )
			return 0;
		return p > docLength ? docLength : p;
	};

	if( oldCaret >= changeStart && oldCaret <= changeEnd )
	{
		// the caret sat inside the (now restored) old text: show the
		// restored range as a selection instead of an invisible caret
		::SendMessage( curScintilla, SCI_SETSEL, ( WPARAM ) changeStart, ( WPARAM ) changeEnd );
	}
	else
	{
		const sptr_t newStart = clamp( oldStart );
		sptr_t newEnd = clamp( oldEnd );
		if( newEnd < newStart )
			newEnd = newStart;
		::SendMessage( curScintilla, SCI_SETSEL, ( WPARAM ) newStart, ( WPARAM ) newEnd );
	}
	::SendMessage( curScintilla, SCI_SCROLLCARET, 0, 0 );
}

/**
 * @brief Formats the whole document of the active Scintilla view.
 *
 * Replaces the document in one undo action and restores caret and
 * selection afterwards by non-whitespace rank mapping (see
 * mapFullFormatPos).
 */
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

	// Remember caret and selection for the replacement below - the whole
	// document is swapped out by SCI_SETTEXT, so plain positions would be
	// meaningless afterwards; FullFormatPos relocates via the non-ws rank
	const sptr_t currentPos = ::SendMessage( curScintilla, SCI_GETCURRENTPOS, 0, 0 );
	const sptr_t selectionAnchor = ::SendMessage( curScintilla, SCI_GETSELECTIONSTART, 0, 0 );
	const sptr_t selectionCaret = ::SendMessage( curScintilla, SCI_GETSELECTIONEND, 0, 0 );
	const bool hadSelection = selectionAnchor < selectionCaret;
	FullFormatPos caretPos = { currentPos, textBuffer };
	FullFormatPos selStartPos = { selectionAnchor, textBuffer };
	FullFormatPos selEndPos = { selectionCaret, textBuffer };

	// one undo action for the whole replacement, so a single Ctrl+Z
	// restores the pre-formatting state (and unrelated typing stays)
	::SendMessage( curScintilla, SCI_BEGINUNDOACTION, 0, 0 );
	AStyleCode( textBuffer, * m_astyleOption, formatRunProcCallback, curScintilla, NULL );
	::SendMessage( curScintilla, SCI_ENDUNDOACTION, 0, 0 );

	// restore caret / selection on the formatted text
	const std::string newText = getScintillaText( curScintilla );
	if( newText != textBuffer )
	{
		if( hadSelection )
		{
			const sptr_t newSelStart = mapFullFormatPos( selStartPos, newText );
			sptr_t newSelEnd = mapFullFormatPos( selEndPos, newText );
			if( newSelEnd < newSelStart )
				newSelEnd = newSelStart;
			::SendMessage( curScintilla, SCI_SETSEL, ( WPARAM ) newSelStart, ( WPARAM ) newSelEnd );
		}
		else
		{
			const sptr_t newPos = mapFullFormatPos( caretPos, newText );
			::SendMessage( curScintilla, SCI_SETSEL, ( WPARAM ) newPos, ( WPARAM ) newPos );
		}
		// keep the caret visible without jumping elsewhere
		::SendMessage( curScintilla, SCI_SCROLLCARET, 0, 0 );
	}

	::free( textBuffer );
}

/**
 * @brief Counts the curly-brace nesting level at the end of @p text.
 *
 * Light lexical scan that skips line/block comments, string and character
 * literals (with backslash escapes) and backslash line continuations.
 * The result drives the indent compensation of formatSelection(); it is
 * deliberately approximate for pathological input (unbalanced quotes in
 * dead code, preprocessor conditionals that split braces), which can only
 * shift the fragment's base indent, never corrupt it.
 *
 * @param text NUL terminated text preceding the selection
 * @returns brace depth (&ge; 0)
 */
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

/**
 * @brief Splits [@p begin, @p end) into lines WITHOUT their EOL characters.
 * @param begin first byte of the range
 * @param end   one past the last byte of the range
 * @returns the lines in order (a trailing incomplete line is included)
 */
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

/// Range plus wrapper info that lets formatReplaceSelectionCallback()
/// splice a formatted fragment back over the snapped selection.
struct SelectionReplaceCtx
{
	sptr_t anchor;          ///< range start
	sptr_t caret;           ///< range end
	int depth;              ///< number of synthetic wrapper blocks
	const std::string *eol; ///< document EOL for the rejoin
	bool isApplied;         ///< set once the formatted fragment was spliced in
};

/**
 * @brief Callback splicing the formatted fragment back into the document.
 *
 * Replaces exactly the snapped selection range described by @p ctx;
 * strips the synthetic wrapper lines from the formatted output first
 * (AStyle may re-flow the wrapper, so the first/last @c depth lines are
 * removed rather than marker text searched). The checksum guard rejects
 * fragments AStyle did not understand, leaving the document untouched.
 * The caller surrounds the replacement with one undo action.
 *
 * @param in   unused (wrapped input)
 * @param out  formatted wrapped fragment (NUL terminated)
 * @param hwin Scintilla view of the document
 * @param ctx  SelectionReplaceCtx* describing the splice range
 */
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

//----------------------------------------------//
//-- FORMAT SELECTION SUPPORT                 --//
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

/**
 * @brief Formats only the lines touched by the current selection.
 *
 * The selection is snapped to whole lines, the brace depth before it is
 * reproduced with synthetic "if(0) {" wrapper blocks, the fragment is
 * formatted through the same AStyleCode() path, the wrappers are stripped
 * and the result is spliced back in one undo action (see
 * formatReplaceSelectionCallback and the limitations note above
 * countBraceDepth()). Shows a message box when the fragment is rejected.
 */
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
	// range selected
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
