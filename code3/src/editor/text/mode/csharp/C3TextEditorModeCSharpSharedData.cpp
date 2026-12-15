//=============================================================================
//
//   File : C3TextEditorModeCSharpSharedData.cpp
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

#include "C3TextEditorModeCSharpSharedData.h"
#include "C3TextEditorFactory.h"
#include "C3TextEditorOptions.h"
#include "C3Workspace.h"
#include "C3MainWindow.h"
#include "C3Workspace.h"
#include "C3SettingsUserHighlightingSet.h"

C3TextEditorModeCSharpSharedData::C3TextEditorModeCSharpSharedData(C3TextEditorFactory * pFactory)
	: m_pFactory(pFactory),
	m_pOptions(pFactory->options())
{
	QObject::connect(C3MainWindow::instance(),SIGNAL(workspacePropertiesChanged()),this,SLOT(slotWorkspacePropertiesChanged()));
}

C3TextEditorModeCSharpSharedData::~C3TextEditorModeCSharpSharedData()
{
}

void C3TextEditorModeCSharpSharedData::slotWorkspacePropertiesChanged()
{
	rebuildColorHashes();
}

void C3TextEditorModeCSharpSharedData::rebuildColorHashes()
{
	m_hIdentifierColorHash.clear();
	m_hIdentifierPrefixColorHash.clear();
	m_hIdentifierPrefixWithUppercaseColorHash.clear();
	m_hIdentifierPostfixColorHash.clear();

#define IDENTIFIER(_szIdentifier,_oColor) \
	m_hIdentifierColorHash.insert(__utf8(_szIdentifier),&(m_pOptions->_oColor))

#define KEYWORD(_szKeyword) IDENTIFIER(_szKeyword,oKeywordTextColor)
#define USER_KEYWORD(_szKeyword) IDENTIFIER(_szKeyword,oUserKeywordTextColor)

#define BUILTIN_OBJECT(_szKeyword) IDENTIFIER(_szKeyword,oBuiltinObjectTextColor)
#define BUILTIN_TYPE(_szKeyword) IDENTIFIER(_szKeyword,oBuiltinTypeTextColor)

	KEYWORD("abstract");
	KEYWORD("as");
	KEYWORD("base");
	KEYWORD("break");
	KEYWORD("case");
	KEYWORD("catch");
	KEYWORD("checked");
	KEYWORD("class");
	KEYWORD("const");
	KEYWORD("continue");
	KEYWORD("default");
	KEYWORD("delegate");
	KEYWORD("do");
	KEYWORD("else");
	KEYWORD("enum");
	KEYWORD("event");
	KEYWORD("explicit");
	KEYWORD("extern");
	KEYWORD("finally");
	KEYWORD("fixed");
	KEYWORD("for");
	KEYWORD("foreach");
	KEYWORD("goto");
	KEYWORD("if");
	KEYWORD("implicit");
	KEYWORD("in");
	KEYWORD("interface");
	KEYWORD("internal");
	KEYWORD("is");
	KEYWORD("lock");
	KEYWORD("namespace");
	KEYWORD("new");
	KEYWORD("operator");
	KEYWORD("out");
	KEYWORD("override");
	KEYWORD("params");
	KEYWORD("private");
	KEYWORD("protected");
	KEYWORD("public");
	KEYWORD("readonly");
	KEYWORD("ref");
	KEYWORD("return");
	KEYWORD("sealed");
	KEYWORD("sizeof");
	KEYWORD("stackalloc");
	KEYWORD("static");
	KEYWORD("struct");
	KEYWORD("switch");
	KEYWORD("this");
	KEYWORD("throw");
	KEYWORD("try");
	KEYWORD("typeof");
	KEYWORD("unchecked");
	KEYWORD("unsafe");
	KEYWORD("using");
	KEYWORD("virtual");
	KEYWORD("volatile");
	KEYWORD("while");

	// contextual keywords (the ones unlikely to be used as identifiers)
	KEYWORD("add");
	KEYWORD("and");
	KEYWORD("alias");
	KEYWORD("ascending");
	KEYWORD("async");
	KEYWORD("await");
	KEYWORD("descending");
	KEYWORD("get");
	KEYWORD("global");
	KEYWORD("init");
	KEYWORD("nameof");
	KEYWORD("not");
	KEYWORD("notnull");
	KEYWORD("or");
	KEYWORD("orderby");
	KEYWORD("partial");
	KEYWORD("record");
	KEYWORD("remove");
	KEYWORD("required");
	KEYWORD("scoped");
	KEYWORD("set");
	KEYWORD("unmanaged");
	KEYWORD("var");
	KEYWORD("when");
	KEYWORD("where");
	KEYWORD("with");
	KEYWORD("yield");

	BUILTIN_TYPE("bool");
	BUILTIN_TYPE("byte");
	BUILTIN_TYPE("sbyte");
	BUILTIN_TYPE("char");
	BUILTIN_TYPE("decimal");
	BUILTIN_TYPE("double");
	BUILTIN_TYPE("float");
	BUILTIN_TYPE("int");
	BUILTIN_TYPE("uint");
	BUILTIN_TYPE("nint");
	BUILTIN_TYPE("nuint");
	BUILTIN_TYPE("long");
	BUILTIN_TYPE("ulong");
	BUILTIN_TYPE("short");
	BUILTIN_TYPE("ushort");
	BUILTIN_TYPE("object");
	BUILTIN_TYPE("string");
	BUILTIN_TYPE("dynamic");
	BUILTIN_TYPE("void");

	BUILTIN_OBJECT("true");
	BUILTIN_OBJECT("false");
	BUILTIN_OBJECT("null");

	/*
	m_hIdentifierPrefixColorHash.insert(__utf8("_"),&(m_pOptions->oUnderscoreIdentifierTextColor));
	m_hIdentifierPrefixColorHash.insert(__utf8("m_"),&(m_pOptions->oMUnderscoreIdentifierTextColor));
	m_hIdentifierPrefixColorHash.insert(__utf8("g_"),&(m_pOptions->oGUnderscoreIdentifierTextColor));
	*/

#define DO_ADDITIONAL(_pIdentifiers,_oColor) \
	do { \
		QStringList * pIdentifiers = _pIdentifiers; \
		if(pIdentifiers) \
			foreach(QString szIdentifier,*_pIdentifiers) \
			{ \
				if(szIdentifier.isEmpty()) \
				{ \
					continue; \
				} \
				if(szIdentifier.startsWith('#')) \
				{ \
					continue; \
				} \
				if(szIdentifier.length() < 2) \
				{ \
					m_hIdentifierColorHash.insert(szIdentifier,&(m_pOptions->_oColor)); \
					continue; \
				} \
				\
				int idx = szIdentifier.indexOf(QChar('*')); \
				if(idx == 0) \
				{ \
					m_hIdentifierPostfixColorHash.insert(szIdentifier.mid(1),&(m_pOptions->_oColor)); \
					continue; \
				} \
				if(idx == (szIdentifier.length() - 1)) \
				{ \
					m_hIdentifierPrefixColorHash.insert(szIdentifier.left(szIdentifier.length() - 1),&(m_pOptions->_oColor)); \
					continue; \
				} \
				idx = szIdentifier.indexOf(QChar('^')); \
				if(idx == (szIdentifier.length() - 1)) \
				{ \
					m_hIdentifierPrefixWithUppercaseColorHash.insert(szIdentifier.left(szIdentifier.length() - 1),&(m_pOptions->_oColor)); \
					continue; \
				} \
				\
				m_hIdentifierColorHash.insert(szIdentifier,&(m_pOptions->_oColor)); \
			} \
	} while(0)

	C3SettingsUserHighlightingSet * pSet = C3Workspace::currentWorkspace()->userHighlightingSet();

	DO_ADDITIONAL(pSet->subsetIfPresent("csharpUserKeywords"),oUserKeywordTextColor);
	DO_ADDITIONAL(pSet->subsetIfPresent("csharpUserTypes"),oUserTypeTextColor);
	DO_ADDITIONAL(pSet->subsetIfPresent("csharpUserObjects"),oUserObjectTextColor);
	DO_ADDITIONAL(pSet->subsetIfPresent("csharpUserCustom1"),oUserCustom1TextColor);
	DO_ADDITIONAL(pSet->subsetIfPresent("csharpUserCustom2"),oUserCustom2TextColor);
	DO_ADDITIONAL(pSet->subsetIfPresent("csharpUserCustom3"),oUserCustom3TextColor);

}

void C3TextEditorModeCSharpSharedData::setDefaultUserHighlightingSet(C3SettingsUserHighlightingSet * pSet)
{

}
