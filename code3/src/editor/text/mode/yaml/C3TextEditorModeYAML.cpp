//=============================================================================
//
//   File : C3TextEditorModeYAML.cpp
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

#include "C3TextEditorModeYAML.h"
#include "C3TextEditorOptions.h"
#include "C3TextEditorModeParserYAML.h"

C3TextEditorModeYAML::C3TextEditorModeYAML(C3TextEditorFactory * pFactory)
	: C3TextEditorModeWithInterLineState(pFactory,__utf8("yaml"),__tr("YAML"),C3TextEditorModeParserYAML::YAMLInterLineFlagMask)
{
	m_pParser = new C3TextEditorModeParserYAML(parserState());
}

C3TextEditorModeYAML::~C3TextEditorModeYAML()
{
	delete m_pParser;
}

void C3TextEditorModeYAML::computeMetadata()
{
	m_pParser->computeMetadata();
}
