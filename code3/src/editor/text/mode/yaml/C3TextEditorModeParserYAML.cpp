//=============================================================================
//
//   File : C3TextEditorModeParserYAML.cpp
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

#include "C3TextEditorModeParserYAML.h"
#include "C3TextEditorOptions.h"

#include <QRegularExpression>

#define BLOCK(_pBegin,_iLength,_oColor,_uSpecialFlags) \
		createBlock(_pBegin,_iLength,&(m_p->pCoreData->pOptions->_oColor),_uSpecialFlags)

#define COLOR(_oColor) (&(m_p->pCoreData->pOptions->_oColor))

// The indentation of the line that opened a block scalar is kept in the high bits
#define YAML_INDENT_SHIFT 16
#define YAML_INDENT_MASK 0xffff0000
#define YAML_MAX_INDENT 0xffff

static inline bool isBlank(ushort u)
{
	return (u == (ushort)' ') || (u == (ushort)'\t');
}

static inline bool isFlowIndicator(ushort u)
{
	return (u == (ushort)',') || (u == (ushort)'[') || (u == (ushort)']') || (u == (ushort)'{') || (u == (ushort)'}');
}

C3TextEditorModeParserYAML::C3TextEditorModeParserYAML(C3TextEditorModeParserState * pParserState)
	: C3TextEditorModeParser(pParserState)
{
}

C3TextEditorModeParserYAML::~C3TextEditorModeParserYAML()
{
}

QColor * C3TextEditorModeParserYAML::colorForPlainValue(const QString &szValue)
{
	static QRegularExpression oNumber(
			__ascii(
				"^[-+]?([0-9][0-9_]*(\\.[0-9_]*)?|\\.[0-9]+)([eE][-+]?[0-9]+)?$|"
				"^0x[0-9a-fA-F_]+$|"
				"^0o[0-7_]+$|"
				"^[-+]?\\.(inf|Inf|INF)$|"
				"^\\.(nan|NaN|NAN)$"
			)
		);

	QString szTrimmed = szValue.trimmed();
	QString szLower = szTrimmed.toLower();

	// YAML 1.2 core schema plus the YAML 1.1 booleans still found in many files
	if(
			(szLower == __ascii("true")) ||
			(szLower == __ascii("false")) ||
			(szLower == __ascii("null")) ||
			(szLower == __ascii("~")) ||
			(szLower == __ascii("yes")) ||
			(szLower == __ascii("no")) ||
			(szLower == __ascii("on")) ||
			(szLower == __ascii("off"))
		)
		return COLOR(oBuiltinObjectTextColor);

	if(oNumber.match(szTrimmed).hasMatch())
		return COLOR(oNumberTextColor);

	return COLOR(oTextColor);
}

void C3TextEditorModeParserYAML::parseQuotedString(ushort uDelimiter,bool bContinuation)
{
	unsigned int uFlag = (uDelimiter == (ushort)'"') ? InYAMLMultiLineDoubleQuoteString : InYAMLMultiLineSingleQuoteString;

	const QChar * b = m_p->p;

	if(!bContinuation)
		m_p->p++; // opening delimiter

	while(m_p->p < m_p->e)
	{
		ushort u = m_p->p->unicode();

		if((u == (ushort)'\\') && (uDelimiter == (ushort)'"'))
		{
			m_p->p++;
			if(m_p->p < m_p->e)
				m_p->p++;
			continue;
		}

		if(u == uDelimiter)
		{
			// '' is an escaped quote in single quoted scalars
			if((uDelimiter == (ushort)'\'') && ((m_p->p + 1) < m_p->e) && (m_p->p[1].unicode() == (ushort)'\''))
			{
				m_p->p += 2;
				continue;
			}

			m_p->p++;

			// clear before creating the blocks: the last block of the line carries the state to the next one
			m_p->uInterLineFlags &= ~uFlag;
			createBlocks(b,m_p->p,COLOR(oStringTextColor));
			return;
		}

		m_p->p++;
	}

	// continues on the next line
	m_p->uInterLineFlags |= uFlag;
	createBlocks(b,m_p->p,COLOR(oStringTextColor));
}

void C3TextEditorModeParserYAML::parsePlainScalar(int iFlowDepth)
{
	const QChar * b = m_p->p;

	while(m_p->p < m_p->e)
	{
		ushort u = m_p->p->unicode();

		if(u == (ushort)':')
		{
			const QChar * n = m_p->p + 1;
			if((n >= m_p->e) || isBlank(n->unicode()) || ((iFlowDepth > 0) && isFlowIndicator(n->unicode())))
				break; // mapping value indicator
		} else if(isBlank(u))
		{
			// trailing white space or " #" (a comment) end the scalar
			const QChar * n = m_p->p;
			while((n < m_p->e) && isBlank(n->unicode()))
				n++;

			if((n >= m_p->e) || (n->unicode() == (ushort)'#'))
				break;

			m_p->p = n;
			continue;
		} else if((iFlowDepth > 0) && isFlowIndicator(u))
		{
			break;
		}

		m_p->p++;
	}

	if(m_p->p == b)
		m_p->p++; // always make progress

	bool bKey = (m_p->p < m_p->e) && (m_p->p->unicode() == (ushort)':');

	QColor * pColor = bKey ? COLOR(oKeywordTextColor) : colorForPlainValue(QString(b,m_p->p - b));

	createBlocks(b,m_p->p,pColor);
}

void C3TextEditorModeParserYAML::computeMetadata()
{
	if(m_p->p >= m_p->e)
	{
		// add a single empty block (it carries the inter-line state)
		BLOCK(0,0,oTextColor,0);
		return;
	}

	const QChar * pLineBegin = m_p->p;

	unsigned int uIndent = 0;
	while(((pLineBegin + uIndent) < m_p->e) && (pLineBegin[uIndent].unicode() == (ushort)' '))
		uIndent++;

	if(uIndent > YAML_MAX_INDENT)
		uIndent = YAML_MAX_INDENT;

	if(m_p->uInterLineFlags & InYAMLBlockScalar)
	{
		unsigned int uParentIndent = (m_p->uInterLineFlags & YAML_INDENT_MASK) >> YAML_INDENT_SHIFT;

		const QChar * q = m_p->p;
		while((q < m_p->e) && isBlank(q->unicode()))
			q++;

		// More indented and blank lines belong to the scalar
		if((q >= m_p->e) || (uIndent > uParentIndent))
		{
			createBlocks(m_p->p,m_p->e,COLOR(oStringTextColor));
			m_p->p = m_p->e;
			return;
		}

		m_p->uInterLineFlags &= ~(InYAMLBlockScalar | YAML_INDENT_MASK);
	}

	if(m_p->uInterLineFlags & InYAMLMultiLineDoubleQuoteString)
		parseQuotedString('"',true);
	else if(m_p->uInterLineFlags & InYAMLMultiLineSingleQuoteString)
		parseQuotedString('\'',true);

	if(m_p->p >= m_p->e)
		return;

	if(m_p->p == pLineBegin)
	{
		// Directives
		if(m_p->p->unicode() == (ushort)'%')
		{
			createBlocks(m_p->p,m_p->e,COLOR(oPreprocessorTextColor));
			m_p->p = m_p->e;
			return;
		}

		// Document markers
		if(pointingAtString("---",3) || pointingAtString("...",3))
		{
			const QChar * n = m_p->p + 3;
			if((n >= m_p->e) || isBlank(n->unicode()))
			{
				m_p->p = n;
				BLOCK(pLineBegin,3,oPreprocessorTextColor,0);
			}
		}
	}

	int iFlowDepth = 0;

	while(m_p->p < m_p->e)
	{
		const QChar * b = m_p->p;
		ushort u = m_p->p->unicode();

		switch(u)
		{
			case ' ':
				m_p->p++;
				while((m_p->p < m_p->e) && (m_p->p->unicode() == (ushort)' '))
					m_p->p++;
				BLOCK(b,m_p->p - b,oTextColor,0);
			break;
			case '\t':
				m_p->p++;
				while((m_p->p < m_p->e) && (m_p->p->unicode() == (ushort)'\t'))
					m_p->p++;
				BLOCK(b,m_p->p - b,oTextColor,C3TextEditorLine::Block::IsTabBlock);
			break;
			case '#':
				// a comment must be preceded by white space
				if((b > pLineBegin) && !isBlank(b[-1].unicode()))
				{
					parsePlainScalar(iFlowDepth);
					break;
				}

				m_p->uInterLineFlags |= InYAMLSingleLineComment;
				computeBlocksParseSingleLineComment();
				m_p->uInterLineFlags &= ~InYAMLSingleLineComment;
			return;
			case '"':
			case '\'':
				parseQuotedString(u,false);
			break;
			case '-':
			case '?':
			case ':':
			{
				const QChar * n = m_p->p + 1;

				bool bIndicator = (n >= m_p->e) || isBlank(n->unicode());

				if((!bIndicator) && (u == (ushort)':') && (iFlowDepth > 0) && isFlowIndicator(n->unicode()))
					bIndicator = true;

				if(!bIndicator)
				{
					parsePlainScalar(iFlowDepth);
					break;
				}

				m_p->p++;
				BLOCK(b,1,oOperatorTextColor,0);
			}
			break;
			case '[':
				iFlowDepth++;
				m_p->p++;
				BLOCK(b,1,oArrayDelimiterTextColor,0);
			break;
			case ']':
				if(iFlowDepth > 0)
					iFlowDepth--;
				m_p->p++;
				BLOCK(b,1,oArrayDelimiterTextColor,0);
			break;
			case '{':
				iFlowDepth++;
				m_p->p++;
				BLOCK(b,1,oCodeBlockDelimiterTextColor,0);
			break;
			case '}':
				if(iFlowDepth > 0)
					iFlowDepth--;
				m_p->p++;
				BLOCK(b,1,oCodeBlockDelimiterTextColor,0);
			break;
			case ',':
				if(iFlowDepth < 1)
				{
					parsePlainScalar(iFlowDepth);
					break;
				}

				m_p->p++;
				BLOCK(b,1,oOperatorTextColor,0);
			break;
			case '&':
			case '*':
			case '!':
			{
				// anchors, aliases and tags
				m_p->p++;
				while(m_p->p < m_p->e)
				{
					ushort c = m_p->p->unicode();
					if(isBlank(c) || ((iFlowDepth > 0) && isFlowIndicator(c)))
						break;
					m_p->p++;
				}

				if(u == (ushort)'!')
					BLOCK(b,m_p->p - b,oAnnotationTextColor,0);
				else
					BLOCK(b,m_p->p - b,oVariableTextColor,0);
			}
			break;
			case '|':
			case '>':
			{
				// block scalar header with optional chomping and indentation indicators
				m_p->p++;
				while(m_p->p < m_p->e)
				{
					ushort c = m_p->p->unicode();
					if((c != (ushort)'+') && (c != (ushort)'-') && !m_p->p->isDigit())
						break;
					m_p->p++;
				}

				// set before creating the block: it may be the last one of the line
				m_p->uInterLineFlags &= ~YAML_INDENT_MASK;
				m_p->uInterLineFlags |= InYAMLBlockScalar | (uIndent << YAML_INDENT_SHIFT);

				BLOCK(b,m_p->p - b,oOperatorTextColor,0);
			}
			break;
			case '@':
			case '`':
				// reserved indicators
				m_p->p++;
				BLOCK(b,1,oErrorTextColor,0);
			break;
			default:
				parsePlainScalar(iFlowDepth);
			break;
		}
	}
}
