#ifndef _C3TextEditorModeParserINI_h_
#define _C3TextEditorModeParserINI_h_
//=============================================================================
//
//   File : C3TextEditorModeParserINI.h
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

class C3TextEditorModeParserINI : public C3TextEditorModeParser
{
public:
	C3TextEditorModeParserINI(C3TextEditorModeParserState * pParserState);
	virtual ~C3TextEditorModeParserINI();

public:

	void computeMetadata();

private:

	void parseSection();
	void parseValue();

	QColor * colorForPlainValue(const QString &szValue);

}; // class C3TextEditorModeParserINI

#endif //!_C3TextEditorModeParserINI_h_
