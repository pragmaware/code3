//=============================================================================
//
//   File : C3TextEditorModeCSharp.cpp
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

#include "C3TextEditorModeCSharp.h"
#include "C3TextEditorOptions.h"
#include "C3TextEditorModeParserCSharp.h"
#include "C3TextEditorRowColumn.h"
#include "C3TextEditorLine.h"
#include "C3Workspace.h"
#include "C3TextEditor.h"
#include "C3TextEditorRange.h"
#include "C3TextEditorFactory.h"
#include "C3TextEditorModeCSharpSharedData.h"
#include "C3TextEditorSymbolContext.h"

#include <QHash>
#include <QString>
#include <QColor>

C3TextEditorModeCSharp::C3TextEditorModeCSharp(C3TextEditorFactory * pFactory)
	: C3TextEditorModeWithSymbolAnalysis(
			pFactory,
			__utf8("csharp"),
			__tr("C#"),
			C3TextEditorModeParserCSharp::CSharpInterLineFlagMask,
			C3Symbol::CSharp
		)
{
	m_pParser = new C3TextEditorModeParserCSharp(parserState());
}

C3TextEditorModeCSharp::~C3TextEditorModeCSharp()
{
	delete m_pParser;
}

void C3TextEditorModeCSharp::computeMetadata()
{
	m_pParser->computeMetadata();
}
