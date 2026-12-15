//=============================================================================
//
//   File : C3TextEditorModeParserINI.cpp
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

#include "C3TextEditorModeParserINI.h"
#include "C3TextEditorOptions.h"

#include <QRegularExpression>

#define BLOCK(_pBegin,_iLength,_oColor,_uSpecialFlags) \
		createBlock(_pBegin,_iLength,&(m_p->pCoreData->pOptions->_oColor),_uSpecialFlags)

#define COLOR(_oColor) (&(m_p->pCoreData->pOptions->_oColor))

static inline bool isBlank(ushort u)
{
	return (u == (ushort)' ') || (u == (ushort)'\t');
}

C3TextEditorModeParserINI::C3TextEditorModeParserINI(C3TextEditorModeParserState * pParserState)
	: C3TextEditorModeParser(pParserState)
{
}

C3TextEditorModeParserINI::~C3TextEditorModeParserINI()
{
}

QColor * C3TextEditorModeParserINI::colorForPlainValue(const QString &szValue)
{
	static QRegularExpression oNumber(
			__ascii("^[-+]?([0-9]+(\\.[0-9]*)?|\\.[0-9]+)([eE][-+]?[0-9]+)?$|^0[xX][0-9a-fA-F]+$")
		);

	QString szLower = szValue.toLower();

	if(
			(szLower == __ascii("true")) ||
			(szLower == __ascii("false")) ||
			(szLower == __ascii("yes")) ||
			(szLower == __ascii("no")) ||
			(szLower == __ascii("on")) ||
			(szLower == __ascii("off")) ||
			(szLower == __ascii("null")) ||
			(szLower == __ascii("none"))
		)
		return COLOR(oBuiltinObjectTextColor);

	if(oNumber.match(szValue).hasMatch())
		return COLOR(oNumberTextColor);

	return COLOR(oTextColor);
}

void C3TextEditorModeParserINI::parseSection()
{
	Q_ASSERT(m_p->p->unicode() == (ushort)'[');

	const QChar * b = m_p->p;
	m_p->p++;
	BLOCK(b,1,oArrayDelimiterTextColor,0);

	b = m_p->p;

	while((m_p->p < m_p->e) && (m_p->p->unicode() != (ushort)']'))
		m_p->p++;

	if(m_p->p >= m_p->e)
	{
		// unterminated section header
		createBlocks(b,m_p->p,COLOR(oErrorTextColor));
		return;
	}

	createBlocks(b,m_p->p,COLOR(oKeywordTextColor));

	b = m_p->p;
	m_p->p++;
	BLOCK(b,1,oArrayDelimiterTextColor,0);

	// only white space and comments may follow
	while(m_p->p < m_p->e)
	{
		b = m_p->p;
		ushort u = m_p->p->unicode();

		if(isBlank(u))
		{
			while((m_p->p < m_p->e) && (m_p->p->unicode() == u))
				m_p->p++;
			BLOCK(b,m_p->p - b,oTextColor,(u == (ushort)'\t') ? C3TextEditorLine::Block::IsTabBlock : 0);
			continue;
		}

		if((u == (ushort)';') || (u == (ushort)'#'))
		{
			m_p->uInterLineFlags |= InINISingleLineComment;
			computeBlocksParseSingleLineComment();
			m_p->uInterLineFlags &= ~InINISingleLineComment;
			return;
		}

		createBlocks(b,m_p->e,COLOR(oErrorTextColor));
		m_p->p = m_p->e;
	}
}

void C3TextEditorModeParserINI::parseValue()
{
	while(m_p->p < m_p->e)
	{
		const QChar * b = m_p->p;
		ushort u = m_p->p->unicode();

		switch(u)
		{
			case ' ':
			case '\t':
				while((m_p->p < m_p->e) && (m_p->p->unicode() == u))
					m_p->p++;
				BLOCK(b,m_p->p - b,oTextColor,(u == (ushort)'\t') ? C3TextEditorLine::Block::IsTabBlock : 0);
			break;
			case '"':
			case '\'':
			{
				// no escapes: backslashes are common in (Windows) paths
				const QChar * c = m_p->p + 1;
				while((c < m_p->e) && (c->unicode() != u))
					c++;

				if(c >= m_p->e)
				{
					m_p->p = c;
					createBlocks(b,m_p->p,COLOR(oUnterminatedStringTextColor));
					break;
				}

				m_p->p = c + 1;
				createBlocks(b,m_p->p,COLOR(oStringTextColor));
			}
			break;
			case ';':
				// Inline comments are recognized only after white space: many dialects don't have them at all
				if((b > m_p->pLine->szText.constData()) && !isBlank(b[-1].unicode()))
					goto plain_text;

				m_p->uInterLineFlags |= InINISingleLineComment;
				computeBlocksParseSingleLineComment();
				m_p->uInterLineFlags &= ~InINISingleLineComment;
			return;
			case '$':
			case '%':
			{
				// ${variable} and %(variable)s interpolations
				ushort uOpen = (u == (ushort)'$') ? (ushort)'{' : (ushort)'(';
				ushort uClose = (u == (ushort)'$') ? (ushort)'}' : (ushort)')';

				if(((m_p->p + 1) >= m_p->e) || (m_p->p[1].unicode() != uOpen))
					goto plain_text;

				const QChar * c = m_p->p + 2;
				while((c < m_p->e) && (c->unicode() != uClose))
					c++;

				if(c >= m_p->e)
					goto plain_text;

				c++;

				if((u == (ushort)'%') && (c < m_p->e) && c->isLetter())
					c++; // conversion type

				m_p->p = c;
				createBlocks(b,m_p->p,COLOR(oVariableInStringTextColor));
			}
			break;
			case '\\':
				// line continuation
				if((m_p->p + 1) < m_p->e)
					goto plain_text;
				m_p->p++;
				BLOCK(b,1,oOperatorTextColor,0);
			break;
			default:
plain_text:
			{
				// a run of text up to white space or a special character
				m_p->p++;
				while(m_p->p < m_p->e)
				{
					ushort c = m_p->p->unicode();
					if(isBlank(c) || (c == (ushort)'"') || (c == (ushort)'\'') || (c == (ushort)'$') || (c == (ushort)'%') || (c == (ushort)'\\'))
						break;
					m_p->p++;
				}

				createBlocks(b,m_p->p,colorForPlainValue(QString(b,m_p->p - b)));
			}
			break;
		}
	}
}

void C3TextEditorModeParserINI::computeMetadata()
{
	if(m_p->p >= m_p->e)
	{
		// add a single empty block
		BLOCK(0,0,oTextColor,0);
		return;
	}

	// leading white space
	while(m_p->p < m_p->e)
	{
		ushort u = m_p->p->unicode();
		if(!isBlank(u))
			break;

		const QChar * b = m_p->p;
		while((m_p->p < m_p->e) && (m_p->p->unicode() == u))
			m_p->p++;
		BLOCK(b,m_p->p - b,oTextColor,(u == (ushort)'\t') ? C3TextEditorLine::Block::IsTabBlock : 0);
	}

	if(m_p->p >= m_p->e)
		return;

	switch(m_p->p->unicode())
	{
		case ';':
		case '#':
			m_p->uInterLineFlags |= InINISingleLineComment;
			computeBlocksParseSingleLineComment();
			m_p->uInterLineFlags &= ~InINISingleLineComment;
		return;
		case '[':
			parseSection();
		return;
		default:
		break;
	}

	// key [=|:] value
	const QChar * b = m_p->p;
	const QChar * pSeparator = m_p->p;

	while((pSeparator < m_p->e) && (pSeparator->unicode() != (ushort)'=') && (pSeparator->unicode() != (ushort)':'))
		pSeparator++;

	if(pSeparator >= m_p->e)
	{
		// a key without a value (e.g. a flag in my.cnf), maybe followed by a comment
		const QChar * pKeyEnd = b;
		while((pKeyEnd < m_p->e) && !isBlank(pKeyEnd->unicode()))
			pKeyEnd++;

		createBlocks(b,pKeyEnd,COLOR(oVariableTextColor));

		m_p->p = pKeyEnd;
		parseValue();
		return;
	}

	// the key, without the trailing white space
	const QChar * pKeyEnd = pSeparator;
	while((pKeyEnd > b) && isBlank(pKeyEnd[-1].unicode()))
		pKeyEnd--;

	createBlocks(b,pKeyEnd,COLOR(oVariableTextColor));
	createBlocks(pKeyEnd,pSeparator,COLOR(oTextColor));

	m_p->p = pSeparator + 1;
	BLOCK(pSeparator,1,oOperatorTextColor,0);

	parseValue();
}
