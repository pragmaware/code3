#ifndef _C3TextEditorModeParserCSharp_h_
#define _C3TextEditorModeParserCSharp_h_
//=============================================================================
//
//   File : C3TextEditorModeParserCSharp.h
//   Creation Date : 2026/12/15
//   Project : Code 3
//   Author : Szymon Tomasz Stefanek <sts at pragmaware dot net>
//
//   This file is part of the Code 3 Editor distribution
//   Copyright (C) 2015-2026 Szymon Tomasz Stefanek <sts at pragmaware dot net>
//
//   This program is FREE software. You can redistribute it and/or
//   modify it under the terms of the GNU General Public License
//   as published by the Free Software Foundation; either version 3
//   of the License, or (at your option) any later version.
//
//=============================================================================


#include "c3_config.h"

#include "C3TextEditorModeParser.h"
#include "C3TextEditorLine.h"

class C3TextEditorModeCSharpSharedData;

#include <QHash>
#include <QString>
#include <QColor>

class C3TextEditorModeParserCSharp : public C3TextEditorModeParser
{
public:
	C3TextEditorModeParserCSharp(C3TextEditorModeParserState * pParserState);
	virtual ~C3TextEditorModeParserCSharp();

private:

	C3TextEditorModeCSharpSharedData * m_pSharedData;

	// References to stuff owned by C3TextEditorModeCSharpSharedData
	const QHash<QString,QColor *> & m_lIdentifierColorHash;
	const QHash<QString,QColor *> & m_lIdentifierPrefixColorHash;
	const QHash<QString,QColor *> & m_lIdentifierPostfixColorHash;
	const QHash<QString,QColor *> & m_hIdentifierPrefixWithUppercaseColorHash;

public:

	void computeMetadata();

private:

	void computeBlocksParseIdentifier();

	void parseNumber();

	void parsePreprocessorLine();

	// "..." and $"..." strings. Called with m_p->p just after the opening quote. b points at the prefix.
	void parseRegularString(const QChar * b,bool bInterpolated);

	// @"..." and $@"..." strings, possibly spanning multiple lines.
	// Called with m_p->p just after the opening quote (or at line start when continuing). b points at the prefix.
	void parseVerbatimString(const QChar * b,bool bInterpolated);

	// """...""" strings, possibly spanning multiple lines.
	// Called with m_p->p at the opening quotes (or at line start when continuing). b points at the prefix.
	void parseRawString(const QChar * b,unsigned int uQuoteCount,bool bContinuation);

	// {expression} inside an interpolated string. Called with m_p->p at the opening brace.
	void parseInterpolationHole();

}; // class C3TextEditorModeParserCSharp

#endif //!_C3TextEditorModeParserCSharp_h_
