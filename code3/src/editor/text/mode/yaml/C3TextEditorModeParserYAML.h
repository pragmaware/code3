#ifndef _C3TextEditorModeParserYAML_h_
#define _C3TextEditorModeParserYAML_h_
//=============================================================================
//
//   File : C3TextEditorModeParserYAML.h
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

class C3TextEditorModeParserYAML : public C3TextEditorModeParser
{
public:
	C3TextEditorModeParserYAML(C3TextEditorModeParserState * pParserState);
	virtual ~C3TextEditorModeParserYAML();

public:

	void computeMetadata();

private:

	// Continues (bContinuation) or starts a quoted scalar, possibly spanning multiple lines.
	void parseQuotedString(ushort uDelimiter,bool bContinuation);

	void parsePlainScalar(int iFlowDepth);

	QColor * colorForPlainValue(const QString &szValue);

}; // class C3TextEditorModeParserYAML

#endif //!_C3TextEditorModeParserYAML_h_
