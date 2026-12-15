#ifndef _C3TextEditorModeCSharp_h_
#define _C3TextEditorModeCSharp_h_
//=============================================================================
//
//   File : C3TextEditorModeCSharp.h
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

#include "C3TextEditorModeWithSymbolAnalysis.h"

class C3TextEditorModeParserCSharp;
class C3TextEditorRowColumn;

#include "C3TextEditorLine.h"
#include "C3TextEditorRange.h"

///
/// \class C3TextEditorModeCSharp
/// \brief The C3TextEditorModeCSharp class
///
/// This class...
///
class C3TextEditorModeCSharp : public C3TextEditorModeWithSymbolAnalysis
{
	Q_OBJECT
public:

	///
	/// Creates an instance of C3TextEditorModeCSharp
	///
	C3TextEditorModeCSharp(C3TextEditorFactory * pFactory);

	///
	/// Destroys the instance of C3TextEditorModeCSharp
	/// and frees all the relevant resources
	///
	virtual ~C3TextEditorModeCSharp();

private:

	C3TextEditorModeParserCSharp * m_pParser;

protected:

	virtual void computeMetadata();

//	virtual void maybeCompletion(const C3TextEditorRowColumn &rc);

}; // class C3TextEditorModeCSharp

#endif //!_C3TextEditorModeCSharp_h_