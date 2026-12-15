#ifndef _C3TextEditorModeYAML_h_
#define _C3TextEditorModeYAML_h_
//=============================================================================
//
//   File : C3TextEditorModeYAML.h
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

#include "C3TextEditorModeWithInterLineState.h"

class C3TextEditorModeParserYAML;

class C3TextEditorModeYAML : public C3TextEditorModeWithInterLineState
{
	Q_OBJECT
public:

	C3TextEditorModeYAML(C3TextEditorFactory * pFactory);

	virtual ~C3TextEditorModeYAML();

private:

	C3TextEditorModeParserYAML * m_pParser;

private:

	virtual void computeMetadata();

}; // class C3TextEditorModeYAML

#endif //!_C3TextEditorModeYAML_h_
