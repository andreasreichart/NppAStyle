/***************************************************************
 * Name:        NppAStyleOption.h
 * Purpose:     declaration of NppAStyleOption struct
 * Author:      YWX (wxFortranIndent@163.com)
 * Created:     2015-7-26
 * Copyright:   (c) YWX <wxFortranIndent@163.com>
 *              Portions (c) 2026 Andreas Reichart <andreas.reichart@gmail.com>
 * Licence:     GNU General Public License, version 3
 * Modified:    Dec 2026, NppAStyle fork maintenance (option descriptor table
 *              in NppAStyleOption.cpp is the single source of truth for the
 *              persisted members); see CHANGELOG.md
 **************************************************************/

#ifndef _NPP_ASTYLE_OPTION_H_
#define _NPP_ASTYLE_OPTION_H_

// the INI load/save declarations and the section-name tables use TCHAR,
// so the header must not depend on the includer having pulled in <tchar.h>
#include <tchar.h>

namespace astyle
{
class ASFormatter;
}

struct NppAStyleOption
{
	NppAStyleOption()
	{
		reset();
	}
	~NppAStyleOption() {}

	void reset();
	void setFormatterOption( astyle::ASFormatter &formatter ) const;
	void loadConfigInfo( const TCHAR * keySectionName = NULL, const TCHAR strFilePath[] = NULL );
	void saveConfigInfo( const TCHAR * keySectionName = NULL, const TCHAR strFilePath[] = NULL ) const;

	// Tab Options
	bool isSameAsNppCurView;
	bool isUseSpace;
	int iTabSize;

	int formattingStyle;
	int pointerAlignment; // astyle::PointerAlign
	int referenceAlignment; // astyle::ReferenceAlign
	//int lineEnd; // astyle::LineEndFormat

	// 0 C, 1 C++, 2 Java, 3 C#, 4 Objective-C, 5 JavaScript
	int languageMode;

	// Brace Modify Options
	bool shouldAttachNamespace;
	bool shouldAttachClass;
	bool shouldAttachInline;
	bool shouldAttachExternC;
	bool shouldAttachClosingWhile;
	// Function Declaration Options
	bool shouldBreakReturnType;
	bool shouldBreakReturnTypeDecl;
	// Indentation Options
	bool shouldClassIndent;
	bool shouldModifierIndent;
	bool shouldSwitchIndent;
	bool shouldCaseIndent;
	bool shouldNamespaceIndent;
	bool shouldLabelIndent;
	bool shouldIndentPreprocBlock;
	bool shouldIndentPreprocConditional;
	bool shouldIndentPreprocDefine;
	bool shouldIndentCol1Comments;
	bool shouldIndentAfterParen;
	bool shouldLambdaIndent;
	int  continuationIndent;
	int  minConditionalOption;
	int  maxContinuationIndent;
	// Padding Options
	bool shouldPadCommas;
	bool shouldPadOperators;
	bool shouldPadParensOutside;
	bool shouldPadFirstParen;
	bool shouldPadParensInside;
	bool shouldPadBrackets;
	bool shouldPadHeader;
	bool shouldUnPadParens;
	bool shouldDeleteEmptyLines;
	bool shouldEmptyLineFill;
	// Formatting Options
	bool shouldBreakBlocks;
	bool shouldBreakClosingHeaderBlocks;
	bool shouldBreakElseIfs;
	bool shouldAddBraces;
	bool shouldAddOneLineBraces;
	bool shouldRemoveBraces;
	bool shouldBreakOneLineBlocks;
	bool shouldBreakOneLineStatements;
	bool shouldBreakClosingHeaderBraces;
	bool shouldBreakOneLineHeaders;
	// bool shouldConvertTabs;
	bool shouldCloseTemplates;
	bool shouldStripCommentPrefix;
	int maxCodeLength; // 0 = "do not change" (no limit), otherwise 50..200
	int maxCodeLengthMode; // 0 = code, 1 = total, 2 = ignore side comments
	bool shouldBreakLineAfterLogical;
	bool shouldSqueezeWhitespace;
	bool shouldEOFNewline;
	int squeezeEmptyLines; // 0 = "do not change", otherwise 1..5
	// Objective-C Options
	bool shouldAlignMethodColon;
	bool shouldPadMethodPrefix;
	bool shouldUnPadMethodPrefix;
	bool shouldPadReturnType;
	bool shouldUnPadReturnType;
	bool shouldPadParamType;
	bool shouldUnPadParamType;
	int objCColonPadMode; // astyle::ObjCColonPad
};

struct NppAStyleOptionSet
{
	NppAStyleOptionSet()
	{
		for (int i = 0; i < languageCount; ++i )
		{
			languageAStyleOption[i].languageMode = i;
		}
	}

	~NppAStyleOptionSet() {}

	void loadConfigInfo( const TCHAR strFilePath[] = NULL );
	void saveConfigInfo( const TCHAR strFilePath[] = NULL ) const;

	// 0 C, 1 C++, 2 Java, 3 C#, 4 Objective-C, 5 JavaScript
	static const int languageCount = 6;

	static const TCHAR * languageNames[languageCount];

	static const TCHAR * languageSectionNames[languageCount];

	NppAStyleOption languageAStyleOption[languageCount];
};

#endif // _NPP_ASTYLE_OPTION_H_
