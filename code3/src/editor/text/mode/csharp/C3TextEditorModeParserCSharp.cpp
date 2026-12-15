//=============================================================================
//
//   File : C3TextEditorModeParserCSharp.cpp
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

#include "C3TextEditorModeParserCSharp.h"

#include "C3TextEditorOptions.h"
#include "C3TextEditorModeCSharpSharedData.h"
#include "C3TextEditorModeWithInterLineState.h"
#include "C3TextEditorFactory.h"

#define BLOCK(_pBegin,_iLength,_oColor,_uSpecialFlags) \
		createBlock(_pBegin,_iLength,&(m_p->pCoreData->pOptions->_oColor),_uSpecialFlags)

#define COLOR(_oColor) (&(m_p->pCoreData->pOptions->_oColor))

// The quote count of a raw string literal is kept in the high bits
#define RAW_STRING_QUOTES_SHIFT 16
#define RAW_STRING_QUOTES_MASK 0xffff0000

C3TextEditorModeParserCSharp::C3TextEditorModeParserCSharp(C3TextEditorModeParserState * pParserState)
	: C3TextEditorModeParser(pParserState),
	m_pSharedData(pParserState->pMode->factory()->modeCSharpSharedData()),
	m_lIdentifierColorHash(m_pSharedData->identifierColorHash()),
	m_lIdentifierPrefixColorHash(m_pSharedData->identifierPrefixColorHash()),
	m_lIdentifierPostfixColorHash(m_pSharedData->identifierPostfixColorHash()),
	m_hIdentifierPrefixWithUppercaseColorHash(m_pSharedData->identifierPrefixWithUppercaseColorHash())
{
}

C3TextEditorModeParserCSharp::~C3TextEditorModeParserCSharp()
{
}

void C3TextEditorModeParserCSharp::computeBlocksParseIdentifier()
{
	const QChar * b = m_p->p;

	// @identifier is a verbatim identifier: never a keyword
	bool bVerbatim = (m_p->p->unicode() == (ushort)'@');

	m_p->p++;

	while((m_p->p < m_p->e) && (m_p->p->isLetterOrNumber() || (m_p->p->unicode() == (ushort)'_')))
		m_p->p++;

	C3TextEditorLine::Block * pBlock = createBlock(b,m_p->p - b,NULL,0);

	if(bVerbatim)
	{
		pBlock->pColor = COLOR(oTextColor);
		return;
	}

	pBlock->pColor = m_lIdentifierColorHash.value(pBlock->szText,NULL);
	if(pBlock->pColor)
		return;

	QHash<QString,QColor *>::const_iterator it;

	for(it = m_lIdentifierPrefixColorHash.begin();it != m_lIdentifierPrefixColorHash.end();++it)
	{
		if(pBlock->szText.startsWith(it.key()))
		{
			pBlock->pColor = it.value();
			return;
		}
	}

	for(it = m_hIdentifierPrefixWithUppercaseColorHash.begin();it != m_hIdentifierPrefixWithUppercaseColorHash.end();++it)
	{
		int len = it.key().length();
		if(
				(pBlock->szText.length() > len) &&
				(pBlock->szText.startsWith(it.key())) &&
				(pBlock->szText.at(len).isUpper())
			)
		{
			pBlock->pColor = it.value();
			return;
		}
	}

	for(it = m_lIdentifierPostfixColorHash.begin();it != m_lIdentifierPostfixColorHash.end();++it)
	{
		if(pBlock->szText.endsWith(it.key()))
		{
			pBlock->pColor = it.value();
			return;
		}
	}

	pBlock->pColor = COLOR(oTextColor);
}

static inline bool isDigitOrSeparator(const QChar * c)
{
	return c->isDigit() || (c->unicode() == (ushort)'_');
}

static inline bool isHexDigitOrSeparator(const QChar * c)
{
	ushort u = c->unicode();
	return c->isDigit() || (u == (ushort)'_') || ((u >= (ushort)'a') && (u <= (ushort)'f')) || ((u >= (ushort)'A') && (u <= (ushort)'F'));
}

void C3TextEditorModeParserCSharp::parseNumber()
{
	const QChar * b = m_p->p;

	ushort u1 = ((m_p->p + 1) < m_p->e) ? m_p->p[1].unicode() : 0;

	if((m_p->p->unicode() == (ushort)'0') && ((u1 == (ushort)'x') || (u1 == (ushort)'X')))
	{
		m_p->p += 2;
		while((m_p->p < m_p->e) && isHexDigitOrSeparator(m_p->p))
			m_p->p++;
	} else if((m_p->p->unicode() == (ushort)'0') && ((u1 == (ushort)'b') || (u1 == (ushort)'B')))
	{
		m_p->p += 2;
		while((m_p->p < m_p->e) && ((m_p->p->unicode() == (ushort)'0') || (m_p->p->unicode() == (ushort)'1') || (m_p->p->unicode() == (ushort)'_')))
			m_p->p++;
	} else {
		while((m_p->p < m_p->e) && isDigitOrSeparator(m_p->p))
			m_p->p++;

		if(((m_p->p + 1) < m_p->e) && (m_p->p->unicode() == (ushort)'.') && m_p->p[1].isDigit())
		{
			m_p->p++;
			while((m_p->p < m_p->e) && isDigitOrSeparator(m_p->p))
				m_p->p++;
		}

		if((m_p->p < m_p->e) && ((m_p->p->unicode() == (ushort)'e') || (m_p->p->unicode() == (ushort)'E')))
		{
			const QChar * n = m_p->p + 1;
			if((n < m_p->e) && ((n->unicode() == (ushort)'+') || (n->unicode() == (ushort)'-')))
				n++;

			if((n < m_p->e) && n->isDigit())
			{
				m_p->p = n;
				while((m_p->p < m_p->e) && isDigitOrSeparator(m_p->p))
					m_p->p++;
			}
		}
	}

	// type suffix
	const QChar * s = m_p->p;

	while((m_p->p < m_p->e) && (m_p->p->isLetterOrNumber() || (m_p->p->unicode() == (ushort)'_')))
		m_p->p++;

	QString szSuffix = QString(s,m_p->p - s).toLower();

	bool bValid = szSuffix.isEmpty() ||
			(szSuffix == __ascii("u")) ||
			(szSuffix == __ascii("l")) ||
			(szSuffix == __ascii("ul")) ||
			(szSuffix == __ascii("lu")) ||
			(szSuffix == __ascii("f")) ||
			(szSuffix == __ascii("d")) ||
			(szSuffix == __ascii("m"));

	if(bValid)
		BLOCK(b,m_p->p - b,oNumberTextColor,0);
	else
		BLOCK(b,m_p->p - b,oErrorTextColor,0);
}

void C3TextEditorModeParserCSharp::parsePreprocessorLine()
{
	const QChar * b = m_p->p;

	m_p->uInterLineFlags |= InCSharpPreprocessor;

	while(m_p->p < m_p->e)
	{
		if(pointingAtString("//",2))
			break;
		m_p->p++;
	}

	createBlocks(b,m_p->p,COLOR(oPreprocessorTextColor));

	m_p->uInterLineFlags &= ~InCSharpPreprocessor;

	if(m_p->p >= m_p->e)
		return;

	b = m_p->p;
	m_p->p += 2;
	BLOCK(b,2,oSingleLineCommentTextColor,0);

	if(m_p->p >= m_p->e)
		return;

	m_p->uInterLineFlags |= InCSharpSingleLineComment;
	computeBlocksParseSingleLineComment();
	m_p->uInterLineFlags &= ~InCSharpSingleLineComment;
}

void C3TextEditorModeParserCSharp::parseInterpolationHole()
{
	Q_ASSERT(m_p->p->unicode() == (ushort)'{');

	const QChar * b = m_p->p;

	int iDepth = 0;

	while(m_p->p < m_p->e)
	{
		ushort u = m_p->p->unicode();

		if(u == (ushort)'{')
		{
			iDepth++;
		} else if(u == (ushort)'}')
		{
			iDepth--;
			if(iDepth == 0)
			{
				m_p->p++;
				break;
			}
		} else if((u == (ushort)'"') || (u == (ushort)'\''))
		{
			// skip a nested string or char literal
			m_p->p++;
			while((m_p->p < m_p->e) && (m_p->p->unicode() != u))
			{
				if(m_p->p->unicode() == (ushort)'\\')
					m_p->p++;
				if(m_p->p < m_p->e)
					m_p->p++;
			}
		}

		if(m_p->p < m_p->e)
			m_p->p++;
	}

	createBlocks(b,m_p->p,COLOR(oVariableInStringTextColor));
}

void C3TextEditorModeParserCSharp::parseRegularString(const QChar * b,bool bInterpolated)
{
	m_p->uInterLineFlags |= InCSharpString;

	while(m_p->p < m_p->e)
	{
		ushort u = m_p->p->unicode();

		if(u == (ushort)'\\')
		{
			m_p->p++;
			if(m_p->p < m_p->e)
				m_p->p++;
			continue;
		}

		if(u == (ushort)'"')
		{
			m_p->p++;
			createBlocks(b,m_p->p,COLOR(oStringTextColor));
			m_p->uInterLineFlags &= ~InCSharpString;
			return;
		}

		if(bInterpolated && ((u == (ushort)'{') || (u == (ushort)'}')))
		{
			// {{ and }} are escapes
			if(((m_p->p + 1) < m_p->e) && (m_p->p[1].unicode() == u))
			{
				m_p->p += 2;
				continue;
			}

			if(u == (ushort)'{')
			{
				createBlocks(b,m_p->p,COLOR(oStringTextColor));
				parseInterpolationHole();
				b = m_p->p;
				continue;
			}
		}

		m_p->p++;
	}

	// regular strings can't span lines
	createBlocks(b,m_p->p,COLOR(oUnterminatedStringTextColor));
	m_p->uInterLineFlags &= ~InCSharpString;
}

void C3TextEditorModeParserCSharp::parseVerbatimString(const QChar * b,bool bInterpolated)
{
	// set now: the line may end inside the string
	m_p->uInterLineFlags |= InCSharpVerbatimString;
	if(bInterpolated)
		m_p->uInterLineFlags |= InCSharpInterpolatedString;

	while(m_p->p < m_p->e)
	{
		ushort u = m_p->p->unicode();

		if(u == (ushort)'"')
		{
			// "" is an escaped quote
			if(((m_p->p + 1) < m_p->e) && (m_p->p[1].unicode() == (ushort)'"'))
			{
				m_p->p += 2;
				continue;
			}

			m_p->p++;

			// clear before creating the blocks: the last block of the line carries the state to the next one
			m_p->uInterLineFlags &= ~(InCSharpVerbatimString | InCSharpInterpolatedString);
			createBlocks(b,m_p->p,COLOR(oStringTextColor));
			return;
		}

		if(bInterpolated && ((u == (ushort)'{') || (u == (ushort)'}')))
		{
			if(((m_p->p + 1) < m_p->e) && (m_p->p[1].unicode() == u))
			{
				m_p->p += 2;
				continue;
			}

			if(u == (ushort)'{')
			{
				createBlocks(b,m_p->p,COLOR(oStringTextColor));
				parseInterpolationHole();
				b = m_p->p;
				continue;
			}
		}

		m_p->p++;
	}

	createBlocks(b,m_p->p,COLOR(oStringTextColor));
}

void C3TextEditorModeParserCSharp::parseRawString(const QChar * b,unsigned int uQuoteCount,bool bContinuation)
{
	if(uQuoteCount > 0xffff)
		uQuoteCount = 0xffff;

	m_p->uInterLineFlags &= ~RAW_STRING_QUOTES_MASK;
	m_p->uInterLineFlags |= InCSharpRawString | (uQuoteCount << RAW_STRING_QUOTES_SHIFT);

	if(!bContinuation)
		m_p->p += uQuoteCount;

	while(m_p->p < m_p->e)
	{
		if(m_p->p->unicode() != (ushort)'"')
		{
			m_p->p++;
			continue;
		}

		const QChar * q = m_p->p;
		while((m_p->p < m_p->e) && (m_p->p->unicode() == (ushort)'"'))
			m_p->p++;

		if((unsigned int)(m_p->p - q) >= uQuoteCount)
		{
			m_p->uInterLineFlags &= ~(InCSharpRawString | RAW_STRING_QUOTES_MASK);
			createBlocks(b,m_p->p,COLOR(oStringTextColor));
			return;
		}
	}

	createBlocks(b,m_p->p,COLOR(oStringTextColor));
}

void C3TextEditorModeParserCSharp::computeMetadata()
{
	if(m_p->p >= m_p->e)
	{
		// add a single empty block (it carries the inter-line state)
		BLOCK(0,0,oTextColor,0);
		return;
	}

	if(m_p->uInterLineFlags & InCSharpMultiLineComment)
	{
		computeBlocksParseCLikeMultiLineComment(InCSharpMultiLineComment);
	} else if(m_p->uInterLineFlags & InCSharpRawString)
	{
		unsigned int uQuoteCount = (m_p->uInterLineFlags & RAW_STRING_QUOTES_MASK) >> RAW_STRING_QUOTES_SHIFT;
		parseRawString(m_p->p,uQuoteCount,true);
	} else if(m_p->uInterLineFlags & InCSharpVerbatimString)
	{
		parseVerbatimString(m_p->p,m_p->uInterLineFlags & InCSharpInterpolatedString);
	}

	// a preprocessor directive must be the first thing on the line
	bool bSeenNonBlank = m_p->p > m_p->pLine->szText.constData();

	while(m_p->p < m_p->e)
	{
		const QChar * b = m_p->p;

		ushort u = m_p->p->unicode();

		if((u != (ushort)' ') && (u != (ushort)'\t'))
		{
			if((u == (ushort)'#') && !bSeenNonBlank)
			{
				parsePreprocessorLine();
				return;
			}

			bSeenNonBlank = true;
		}

		switch(u)
		{
			case '/':
			{
				m_p->p++;
				if(m_p->p >= m_p->e)
				{
					BLOCK(b,m_p->p - b,oOperatorTextColor,0);
					return;
				}
				switch(m_p->p->unicode())
				{
					case '*':
						m_p->uInterLineFlags |= InCSharpMultiLineComment;
						m_p->p++;
						BLOCK(b,m_p->p - b,oMultiLineCommentTextColor,0);
						if(m_p->p >= m_p->e)
							return;
						computeBlocksParseCLikeMultiLineComment(InCSharpMultiLineComment);
					break;
					case '/':
						m_p->p++;
						BLOCK(b,m_p->p - b,oSingleLineCommentTextColor,0);
						if(m_p->p >= m_p->e)
							return;
						m_p->uInterLineFlags |= InCSharpSingleLineComment;
						computeBlocksParseSingleLineComment();
						m_p->uInterLineFlags &= ~InCSharpSingleLineComment;
					break;
					case '=':
						m_p->p++;
						BLOCK(b,m_p->p - b,oOperatorTextColor,0);
					break;
					default: // anything else
						BLOCK(b,m_p->p - b,oOperatorTextColor,0);
					break;
				}
			}
			break;
			case '\'':
				m_p->uInterLineFlags |= InCSharpString;
				computeBlocksParseString('\'',COLOR(oStringTextColor));
				m_p->uInterLineFlags &= ~InCSharpString;
			break;
			case '"':
			{
				unsigned int uQuotes = 0;
				while(((m_p->p + uQuotes) < m_p->e) && (m_p->p[uQuotes].unicode() == (ushort)'"'))
					uQuotes++;

				if(uQuotes >= 3)
				{
					parseRawString(b,uQuotes,false);
				} else if(uQuotes == 2)
				{
					m_p->p += 2;
					BLOCK(b,2,oStringTextColor,0);
				} else {
					m_p->p++;
					parseRegularString(b,false);
				}
			}
			break;
			case '@':
			{
				const QChar * n = m_p->p + 1;

				if((n < m_p->e) && (n->unicode() == (ushort)'"'))
				{
					m_p->p += 2;
					parseVerbatimString(b,false);
				} else if(((n + 1) < m_p->e) && (n->unicode() == (ushort)'$') && (n[1].unicode() == (ushort)'"'))
				{
					m_p->p += 3;
					parseVerbatimString(b,true);
				} else if((n < m_p->e) && (n->isLetter() || (n->unicode() == (ushort)'_')))
				{
					computeBlocksParseIdentifier();
				} else {
					m_p->p++;
					BLOCK(b,1,oErrorTextColor,0);
				}
			}
			break;
			case '$':
			{
				// $"...", $@"...", $"""...""" and $$"""...""" (holes in raw strings are not highlighted)
				const QChar * n = m_p->p;
				while((n < m_p->e) && (n->unicode() == (ushort)'$'))
					n++;

				if(((n + 1) < m_p->e) && (n->unicode() == (ushort)'@') && (n[1].unicode() == (ushort)'"'))
				{
					m_p->p = n + 2;
					parseVerbatimString(b,true);
					break;
				}

				unsigned int uQuotes = 0;
				while(((n + uQuotes) < m_p->e) && (n[uQuotes].unicode() == (ushort)'"'))
					uQuotes++;

				if(uQuotes >= 3)
				{
					m_p->p = n;
					parseRawString(b,uQuotes,false);
				} else if(uQuotes > 0)
				{
					m_p->p = n + 1;
					parseRegularString(b,true);
				} else {
					m_p->p = n;
					BLOCK(b,m_p->p - b,oErrorTextColor,0);
				}
			}
			break;
			case '{':
			case '}':
				m_p->p++;
				BLOCK(b,m_p->p - b,oCodeBlockDelimiterTextColor,0);
			break;
			case '(':
			case ')':
			{
				m_p->p++;
				while((m_p->p < m_p->e) && (m_p->p->unicode() == u))
					m_p->p++;
				BLOCK(b,m_p->p - b,oParenthesisTextColor,0);
			}
			break;
			case '[':
			case ']':
			{
				m_p->p++;
				while((m_p->p < m_p->e) && (m_p->p->unicode() == u))
					m_p->p++;
				BLOCK(b,m_p->p - b,oArrayDelimiterTextColor,0);
			}
			break;
			case '.':
				if(((m_p->p + 1) < m_p->e) && m_p->p[1].isDigit())
				{
					parseNumber();
					break;
				}
				[[fallthrough]];
			case '=':
			case ':':
			case '+':
			case '*':
			case '?':
			case '!':
			case '>':
			case '<':
			case '|':
			case '&':
			case '%':
			case '-':
			case ';':
			case ',':
			case '~':
			case '^':
			{
				m_p->p++;
				while(m_p->p < m_p->e)
				{
					ushort c = m_p->p->unicode();
					if(
						(c != (ushort)'=') &&
						(c != (ushort)':') &&
						(c != (ushort)'+') &&
						(c != (ushort)'-') &&
						(c != (ushort)'?') &&
						(c != (ushort)'!') &&
						(c != (ushort)'>') &&
						(c != (ushort)'<') &&
						(c != (ushort)'|') &&
						(c != (ushort)'&') &&
						(c != (ushort)'%') &&
						(c != (ushort)';') &&
						(c != (ushort)',') &&
						(c != (ushort)'*') &&
						(c != (ushort)'~') &&
						(c != (ushort)'^')
					)
						break;
					m_p->p++;
				}
				BLOCK(b,m_p->p - b,oOperatorTextColor,0);
			}
			break;
			case '\t':
			{
				m_p->p++;
				while((m_p->p < m_p->e) && (m_p->p->unicode() == (ushort)'\t'))
					m_p->p++;
				BLOCK(b,m_p->p - b,oTextColor,C3TextEditorLine::Block::IsTabBlock);
			}
			break;
			case ' ':
			{
				m_p->p++;
				while((m_p->p < m_p->e) && (m_p->p->unicode() == (ushort)' '))
					m_p->p++;
				BLOCK(b,m_p->p - b,oTextColor,0);
			}
			break;
			default:
			{
				if(m_p->p->isLetter() || (u == (ushort)'_'))
				{
					computeBlocksParseIdentifier();
				} else if(m_p->p->isDigit())
				{
					parseNumber();
				} else {
					// '#' in the middle of a line, '\', '`' and anything unexpected
					m_p->p++;
					BLOCK(b,1,oErrorTextColor,0);
				}
			}
			break;
		}
	}
}
