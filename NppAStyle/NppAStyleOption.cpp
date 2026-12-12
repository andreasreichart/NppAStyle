/***************************************************************
 * Name:        NppAStyleOption.cpp
 * Purpose:     Struct NppAStyleOption
 * Author:      YWX (wxFortranIndent@163.com)
 * Created:     2015-7-26
 * Copyright:   (c) YWX <wxFortranIndent@163.com>
 *              Portions (c) 2026 Andreas Reichart <andreas.reichart@gmail.com>
 * Licence:     GNU General Public License, version 3
 * Modified:    Dec 2026, NppAStyle fork maintenance (option descriptor table
 *              replaces hand-synced INI code); see CHANGELOG.md
 **************************************************************/

#include <Windows.h>
#include <tchar.h>
#include <string>
#include "astyle.h"
#include "NppAStyleOption.h"

extern TCHAR *initNppAStyleConfigFilePath( bool isInit );

//-----------------------------------------------------------------------------
// Option descriptor tables - the single source of truth for all persisted
// options. Adding a new option takes three steps:
//   1. declare the member in NppAStyleOption.h,
//   2. add one row to the matching table below (INI key, member pointer,
//      default value, and for ints the valid INI range + fallback),
//   3. apply the member in setFormatterOption() and wire the UI control.
// reset(), loadConfigInfo() and saveConfigInfo() are driven by these tables;
// defaults and range checks exist here only once.
//-----------------------------------------------------------------------------

struct BoolOptionDesc
{
	const TCHAR *              key;          // INI value name
	bool NppAStyleOption::*    member;       // member pointer
	bool                       defaultValue; // also used by reset()
};

struct IntOptionDesc
{
	const TCHAR *             key;            // INI value name
	int NppAStyleOption::*    member;         // member pointer
	int                       defaultValue;   // also used by reset()
	int                       minValue;       // valid INI range, inclusive
	int                       maxValue;
	int                       fallbackValue;  // used when the INI value is out of range
};

static const BoolOptionDesc boolOptionTable[] =
{
	// Tab Options
	{ TEXT( "SameAsNppCurView" ),         &NppAStyleOption::isSameAsNppCurView,           true  },
	{ TEXT( "UseSpace" ),                 &NppAStyleOption::isUseSpace,                   false },
	// Brace Modify Options
	{ TEXT( "AttachNamespace" ),          &NppAStyleOption::shouldAttachNamespace,        false },
	{ TEXT( "AttachClass" ),              &NppAStyleOption::shouldAttachClass,            false },
	{ TEXT( "AttachInline" ),             &NppAStyleOption::shouldAttachInline,           false },
	{ TEXT( "AttachExternC" ),            &NppAStyleOption::shouldAttachExternC,          false },
	{ TEXT( "AttachClosingWhile" ),       &NppAStyleOption::shouldAttachClosingWhile,     false },
	// Function Declaration Options
	{ TEXT( "BreakReturnType" ),          &NppAStyleOption::shouldBreakReturnType,        false },
	{ TEXT( "BreakReturnTypeDecl" ),      &NppAStyleOption::shouldBreakReturnTypeDecl,    false },
	// Indentation Options
	{ TEXT( "ClassIndent" ),              &NppAStyleOption::shouldClassIndent,            false },
	{ TEXT( "ModifierIndent" ),           &NppAStyleOption::shouldModifierIndent,         false },
	{ TEXT( "SwitchIndent" ),             &NppAStyleOption::shouldSwitchIndent,           false },
	{ TEXT( "CaseIndent" ),               &NppAStyleOption::shouldCaseIndent,             false },
	{ TEXT( "NamespaceIndent" ),          &NppAStyleOption::shouldNamespaceIndent,        false },
	{ TEXT( "LambdaIndent" ),             &NppAStyleOption::shouldLambdaIndent,           false },
	{ TEXT( "LabelIndent" ),              &NppAStyleOption::shouldLabelIndent,            false },
	{ TEXT( "IndentPreprocBlock" ),       &NppAStyleOption::shouldIndentPreprocBlock,     false },
	{ TEXT( "IndentPreprocConditional" ), &NppAStyleOption::shouldIndentPreprocConditional, false },
	{ TEXT( "IndentPreprocDefine" ),      &NppAStyleOption::shouldIndentPreprocDefine,    false },
	{ TEXT( "IndentCol1Comments" ),       &NppAStyleOption::shouldIndentCol1Comments,     false },
	{ TEXT( "IndentAfterParen" ),         &NppAStyleOption::shouldIndentAfterParen,       false },
	// Padding Options
	{ TEXT( "PadCommas" ),                &NppAStyleOption::shouldPadCommas,              false },
	{ TEXT( "PadOperators" ),             &NppAStyleOption::shouldPadOperators,           false },
	{ TEXT( "PadParensOutside" ),         &NppAStyleOption::shouldPadParensOutside,       false },
	{ TEXT( "PadFirstParen" ),            &NppAStyleOption::shouldPadFirstParen,          false },
	{ TEXT( "PadParensInside" ),          &NppAStyleOption::shouldPadParensInside,        false },
	{ TEXT( "PadBrackets" ),              &NppAStyleOption::shouldPadBrackets,            false },
	{ TEXT( "PadHeader" ),                &NppAStyleOption::shouldPadHeader,              false },
	{ TEXT( "UnPadParens" ),              &NppAStyleOption::shouldUnPadParens,            false },
	{ TEXT( "DeleteEmptyLines" ),         &NppAStyleOption::shouldDeleteEmptyLines,       false },
	{ TEXT( "EmptyLineFill" ),            &NppAStyleOption::shouldEmptyLineFill,          false },
	// Formatting Options
	{ TEXT( "BreakBlocks" ),              &NppAStyleOption::shouldBreakBlocks,            false },
	{ TEXT( "BreakClosingHeaderBlocks" ), &NppAStyleOption::shouldBreakClosingHeaderBlocks, false },
	{ TEXT( "BreakElseIfs" ),             &NppAStyleOption::shouldBreakElseIfs,           false },
	{ TEXT( "AddBraces" ),                &NppAStyleOption::shouldAddBraces,              false },
	{ TEXT( "AddOneLineBraces" ),         &NppAStyleOption::shouldAddOneLineBraces,       false },
	{ TEXT( "RemoveBraces" ),             &NppAStyleOption::shouldRemoveBraces,           false },
	{ TEXT( "BreakOneLineBlocks" ),       &NppAStyleOption::shouldBreakOneLineBlocks,     true  },
	{ TEXT( "BreakOneLineStatements" ),   &NppAStyleOption::shouldBreakOneLineStatements, true  },
	{ TEXT( "BreakClosingHeaderBraces" ), &NppAStyleOption::shouldBreakClosingHeaderBraces, false },
	{ TEXT( "BreakOneLineHeaders" ),      &NppAStyleOption::shouldBreakOneLineHeaders,    false },
	{ TEXT( "CloseTemplates" ),           &NppAStyleOption::shouldCloseTemplates,         false },
	{ TEXT( "StripCommentPrefix" ),       &NppAStyleOption::shouldStripCommentPrefix,     false },
	{ TEXT( "BreakLineAfterLogical" ),    &NppAStyleOption::shouldBreakLineAfterLogical,  false },
	{ TEXT( "SqueezeWhitespace" ),        &NppAStyleOption::shouldSqueezeWhitespace,      false },
	{ TEXT( "EOFNewline" ),               &NppAStyleOption::shouldEOFNewline,             false },
	// Objective-C Options
	{ TEXT( "ObjCAlignMethodColon" ),     &NppAStyleOption::shouldAlignMethodColon,       false },
	{ TEXT( "ObjCPadMethodPrefix" ),      &NppAStyleOption::shouldPadMethodPrefix,        false },
	{ TEXT( "ObjCUnPadMethodPrefix" ),    &NppAStyleOption::shouldUnPadMethodPrefix,      false },
	{ TEXT( "ObjCPadReturnType" ),        &NppAStyleOption::shouldPadReturnType,          false },
	{ TEXT( "ObjCUnPadReturnType" ),      &NppAStyleOption::shouldUnPadReturnType,        false },
	{ TEXT( "ObjCPadParamType" ),         &NppAStyleOption::shouldPadParamType,           false },
	{ TEXT( "ObjCUnPadParamType" ),       &NppAStyleOption::shouldUnPadParamType,         false },
};

static const IntOptionDesc intOptionTable[] =
{
	// key,                       member,                              default,                     min,                          max,                        fallback
	{ TEXT( "BraceStyle" ),            &NppAStyleOption::formattingStyle,        astyle::STYLE_NONE,        astyle::STYLE_NONE,        astyle::STYLE_LISP,        astyle::STYLE_NONE        },
	{ TEXT( "TabSize" ),               &NppAStyleOption::iTabSize,               4,                         2,                           20,                          4                          },
	{ TEXT( "PointerAlignment" ),      &NppAStyleOption::pointerAlignment,       astyle::PTR_ALIGN_NONE,    astyle::PTR_ALIGN_NONE,    astyle::PTR_ALIGN_NAME,    astyle::PTR_ALIGN_NONE    },
	{ TEXT( "ReferenceAlignment" ),    &NppAStyleOption::referenceAlignment,     astyle::REF_SAME_AS_PTR,   astyle::REF_ALIGN_NONE,    astyle::REF_SAME_AS_PTR,   astyle::REF_ALIGN_NONE    },
	{ TEXT( "ContinuationIndent" ),    &NppAStyleOption::continuationIndent,     1,                         0,                           4,                           1                          },
	{ TEXT( "MinConditionalOption" ),  &NppAStyleOption::minConditionalOption,   astyle::MINCOND_TWO,       astyle::MINCOND_ZERO,      astyle::MINCOND_ONEHALF,   astyle::MINCOND_TWO       },
	{ TEXT( "MaxContinuationIndent" ), &NppAStyleOption::maxContinuationIndent,  40,                        40,                          120,                         40                         },
	// 0 means "do not change"; any other value must be 50..200. Out-of-range
	// INI values (including legacy 3.4-era entries that stored -1 for npos)
	// fall back to 0.
	{ TEXT( "MaxCodeLength" ),         &NppAStyleOption::maxCodeLength,          0,                         50,                          200,                         0                          },
	// mirrors --max-code-length-mode=code|total|ignore-side-comments (2 = the
	// experimental ignore-side-comments mode of AStyle 3.6)
	{ TEXT( "MaxCodeLengthMode" ),     &NppAStyleOption::maxCodeLengthMode,      0,                         0,                           2,                           0                          },
	// 0 means "do not change"; any other value must be 1..5
	{ TEXT( "SqueezeEmptyLines" ),     &NppAStyleOption::squeezeEmptyLines,      0,                         1,                           5,                           0                          },
	{ TEXT( "ObjCColonPadMode" ),      &NppAStyleOption::objCColonPadMode,       astyle::COLON_PAD_NO_CHANGE, astyle::COLON_PAD_NO_CHANGE, astyle::COLON_PAD_BEFORE, astyle::COLON_PAD_NO_CHANGE },
};

void NppAStyleOption::reset()
{
	// not persisted to the INI file
	languageMode = 0;

	for( const BoolOptionDesc & desc : boolOptionTable )
		this->*( desc.member ) = desc.defaultValue;

	for( const IntOptionDesc & desc : intOptionTable )
		this->*( desc.member ) = desc.defaultValue;
}

void NppAStyleOption::setFormatterOption( astyle::ASFormatter &formatter ) const
{
	formatter.setFormattingStyle( astyle::FormatStyle( formattingStyle ) );
	if( isUseSpace == false )
	{
		formatter.setTabIndentation( iTabSize, false );
	}
	else
	{
		formatter.setSpaceIndentation( iTabSize );
	}

	formatter.setPointerAlignment( astyle::PointerAlign( pointerAlignment ) );
	formatter.setReferenceAlignment( astyle::ReferenceAlign( referenceAlignment ) );

	// Brace Modify Options
	formatter.setAttachNamespace( shouldAttachNamespace );
	formatter.setAttachClass( shouldAttachClass );
	formatter.setAttachInline( shouldAttachInline );
	formatter.setAttachExternC( shouldAttachExternC );
	formatter.setAttachClosingWhile( shouldAttachClosingWhile );
	// Function Declaration Options
	formatter.setBreakReturnType( shouldBreakReturnType );
	formatter.setBreakReturnTypeDecl( shouldBreakReturnTypeDecl );
	// Indentation Options
	formatter.setClassIndent( shouldClassIndent );
	formatter.setModifierIndent( shouldModifierIndent );
	formatter.setSwitchIndent( shouldSwitchIndent );
	formatter.setCaseIndent( shouldCaseIndent );
	formatter.setNamespaceIndent( shouldNamespaceIndent );
	formatter.setLabelIndent( shouldLabelIndent );
	formatter.setPreprocBlockIndent( shouldIndentPreprocBlock );
	formatter.setPreprocConditionalIndent( shouldIndentPreprocConditional );
	formatter.setPreprocDefineIndent( shouldIndentPreprocDefine );
	formatter.setIndentCol1CommentsMode( shouldIndentCol1Comments );
	formatter.setAfterParenIndent( shouldIndentAfterParen );
	formatter.setContinuationIndentation( continuationIndent );
	formatter.setMinConditionalIndentOption( minConditionalOption );
	formatter.setMaxContinuationIndentLength( maxContinuationIndent );
	formatter.setLambdaIndentation( shouldLambdaIndent );
	// Padding Options
	formatter.setCommaPaddingMode( shouldPadCommas );
	formatter.setOperatorPaddingMode( shouldPadOperators );
	formatter.setParensOutsidePaddingMode( shouldPadParensOutside );
	formatter.setParensFirstPaddingMode( shouldPadFirstParen );
	formatter.setParensInsidePaddingMode( shouldPadParensInside );
	formatter.setBracketsOutsidePaddingMode( shouldPadBrackets );
	formatter.setBracketsInsidePaddingMode( shouldPadBrackets );
	formatter.setParensHeaderPaddingMode( shouldPadHeader );
	formatter.setParensUnPaddingMode( shouldUnPadParens );
	formatter.setDeleteEmptyLinesMode( shouldDeleteEmptyLines );
	formatter.setEmptyLineFill( shouldEmptyLineFill );
	// Formatting Options
	formatter.setBreakBlocksMode( shouldBreakBlocks );
	formatter.setBreakClosingHeaderBlocksMode( shouldBreakClosingHeaderBlocks );
	formatter.setBreakElseIfsMode( shouldBreakElseIfs );
	formatter.setAddBracesMode( shouldAddBraces );
	formatter.setAddOneLineBracesMode( shouldAddOneLineBraces );
	formatter.setRemoveBracesMode( shouldRemoveBraces );
	formatter.setBreakOneLineBlocksMode( shouldBreakOneLineBlocks );
	formatter.setBreakOneLineStatementsMode( shouldBreakOneLineStatements );
	formatter.setBreakClosingHeaderBracesMode( shouldBreakClosingHeaderBraces );
	formatter.setBreakOneLineHeadersMode( shouldBreakOneLineHeaders );
	formatter.setCloseTemplatesMode( shouldCloseTemplates );
	formatter.setStripCommentPrefix( shouldStripCommentPrefix );
	formatter.setMaxCodeLength( maxCodeLength > 0 ? ( size_t ) maxCodeLength : std::string::npos );
	// AStyle 3.6 splits max-code-length-mode=ignore-side-comments into a mode
	// (CODE/TOTAL) plus a boolean; encode the single UI choice accordingly.
	formatter.setMaxCodeLengthMode( maxCodeLengthMode == 1 ? astyle::MAXCODELENGTH_TOTAL : astyle::MAXCODELENGTH_CODE );
	formatter.setIgnoreSideCommentLengths( maxCodeLengthMode == 2 );
	formatter.setBreakAfterMode( shouldBreakLineAfterLogical );
	// AStyle 3.6 whitespace/EOF options; squeeze-empty-lines -1 disables it
	// (the setter assigns to a size_t, so -1 matches the npos default).
	formatter.setSqueezeWhitespace( shouldSqueezeWhitespace );
	formatter.setSqueezeEmptyLinesNumber( squeezeEmptyLines > 0 ? squeezeEmptyLines : -1 );
	formatter.setEOFNewlineMode( shouldEOFNewline );
	// Objective-C Options
	formatter.setAlignMethodColon( shouldAlignMethodColon );
	formatter.setMethodPrefixPaddingMode( shouldPadMethodPrefix );
	formatter.setMethodPrefixUnPaddingMode( shouldUnPadMethodPrefix );
	formatter.setReturnTypePaddingMode( shouldPadReturnType );
	formatter.setReturnTypeUnPaddingMode( shouldUnPadReturnType );
	formatter.setParamTypePaddingMode( shouldPadParamType );
	formatter.setParamTypeUnPaddingMode( shouldUnPadParamType );
	formatter.setObjCColonPaddingMode( astyle::ObjCColonPad( objCColonPadMode ) );
}

void NppAStyleOption::loadConfigInfo( const TCHAR * keySectionName, const TCHAR strFilePath[] )
{
	const TCHAR *iniFilePath;
	if( strFilePath == NULL )
	{
		iniFilePath = initNppAStyleConfigFilePath( true );
	}
	else
	{
		iniFilePath = strFilePath;
	}

	// A missing INI key keeps the current member value; a present value is
	// clamped to the descriptor's valid range.
	for( const BoolOptionDesc & desc : boolOptionTable )
		this->*( desc.member ) = 0 != ::GetPrivateProfileInt( keySectionName, desc.key, this->*( desc.member ), iniFilePath );

	for( const IntOptionDesc & desc : intOptionTable )
	{
		int value = ::GetPrivateProfileInt( keySectionName, desc.key, this->*( desc.member ), iniFilePath );
		value = ( value < desc.minValue || value > desc.maxValue ) ? desc.fallbackValue : value;
		this->*( desc.member ) = value;
	}
}

void NppAStyleOption::saveConfigInfo( const TCHAR * keySectionName, const TCHAR strFilePath[] ) const
{
	const TCHAR *iniFilePath;
	if( strFilePath == NULL )
	{
		iniFilePath = initNppAStyleConfigFilePath( false );
	}
	else
	{
		iniFilePath = strFilePath;
	}

	TCHAR buffer[ 16 ];

	for( const BoolOptionDesc & desc : boolOptionTable )
		::WritePrivateProfileString( keySectionName, desc.key, this->*( desc.member ) ? TEXT( "1" ) : TEXT( "0" ), iniFilePath );

	for( const IntOptionDesc & desc : intOptionTable )
	{
		_itot( this->*( desc.member ), buffer, 10 );
		::WritePrivateProfileString( keySectionName, desc.key, buffer, iniFilePath );
	}
}




#define keySectionNamePrefix TEXT( "NppAStyle" )

// 0 C, 1 C++, 2 Java, 3 C#, 4 Objective-C, 5 JavaScript
const TCHAR * NppAStyleOptionSet::languageNames[NppAStyleOptionSet::languageCount] = {
	TEXT( "C" ),
	TEXT( "C++" ),
	TEXT( "Java" ),
	TEXT( "C#" ),
	TEXT( "Objective-C" ),
	TEXT( "JavaScript" )
};

// 0 C, 1 C++, 2 Java, 3 C#, 4 Objective-C, 5 JavaScript
const TCHAR * NppAStyleOptionSet::languageSectionNames[NppAStyleOptionSet::languageCount] = {
	keySectionNamePrefix TEXT( " " ) TEXT( "C" ),
	keySectionNamePrefix TEXT( " " ) TEXT( "C++" ),
	keySectionNamePrefix TEXT( " " ) TEXT( "Java" ),
	keySectionNamePrefix TEXT( " " ) TEXT( "C#" ),
	keySectionNamePrefix TEXT( " " ) TEXT( "Objective-C" ),
	keySectionNamePrefix TEXT( " " ) TEXT( "JavaScript" )
};

void NppAStyleOptionSet::loadConfigInfo( const TCHAR strFilePath[] )
{
	const TCHAR *iniFilePath;
	if( strFilePath == NULL )
	{
		iniFilePath = initNppAStyleConfigFilePath( true );
	}
	else
	{
		iniFilePath = strFilePath;
	}

	// Import semantics are "this file defines the configuration": start from
	// the defaults so keys missing in the file do not inherit whatever the
	// members happened to hold before (at startup the members are defaults
	// anyway, so this changes nothing there).
	for (int i = 0; i < languageCount; ++i )
	{
		languageAStyleOption[i].reset();
	}

	for (int i = 0; i < languageCount; ++i )
	{
		languageAStyleOption[i].loadConfigInfo( languageSectionNames[i], iniFilePath);
	}

	// NppAStyleOption::reset() (and an import that resets before loading)
	// clears the non-persisted languageMode member - keep the invariant
	// languageAStyleOption[i].languageMode == i that the constructor sets up
	for (int i = 0; i < languageCount; ++i )
	{
		languageAStyleOption[i].languageMode = i;
	}
}

void NppAStyleOptionSet::saveConfigInfo( const TCHAR strFilePath[] ) const
{
	const TCHAR *iniFilePath;
	if( strFilePath == NULL )
	{
		iniFilePath = initNppAStyleConfigFilePath( false );
	}
	else
	{
		iniFilePath = strFilePath;
	}

	for (int i = 0; i < languageCount; ++i )
	{
		languageAStyleOption[i].saveConfigInfo( languageSectionNames[i], iniFilePath);
	}
}
