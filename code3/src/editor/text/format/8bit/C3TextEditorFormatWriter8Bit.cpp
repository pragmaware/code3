//=============================================================================
//
//   File : C3TextEditorFormatWriter8Bit.cpp
//   Creation Date : gio 22 ott 2015 23:14:06
//   Project : Code 3
//   Author : Szymon Tomasz Stefanek <sts at pragmaware dot net>
//
//   This file is part of the Code 3 Editor distribution
//   Copyright (C) 2015-2019 Szymon Tomasz Stefanek <sts at pragmaware dot net>
//
//   This program is FREE software. You can redistribute it and/or
//   modify it under the terms of the GNU General Public License
//   as published by the Free Software Foundation; either version 3
//   of the License, or (at your option) any later version.
//
//=============================================================================

#include "C3TextEditorFormatWriter8Bit.h"

#include <QFile>
#include <QStringEncoder>

class C3TextEditorFormatWriter8BitPrivate
{
public:
	bool bByteOrderMark;
	QString szTextCodecName;
};

#define _p m_pC3TEFWB

C3TextEditorFormatWriter8Bit::C3TextEditorFormatWriter8Bit(const QString &szTextCodecName,bool bByteOrderMark)
	: C3TextEditorFormatWriter()
{
	_p = new C3TextEditorFormatWriter8BitPrivate();
	_p->szTextCodecName = szTextCodecName;
	_p->bByteOrderMark = bByteOrderMark;
}

C3TextEditorFormatWriter8Bit::~C3TextEditorFormatWriter8Bit()
{
	delete _p;
}


bool C3TextEditorFormatWriter8Bit::write(const QString &szPath,QList<C3TextEditorLine *> &lLines,QString &szError)
{
	QFile f(szPath);
	
	if(!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
	{
		szError = f.errorString();
		return false;
	}

	// The byte order mark, if any, is written explicitly below
	QStringEncoder oEncoder(_p->szTextCodecName);
	if(!oEncoder.isValid())
	{
		szError = __tr("Unsupported text encoding %1").arg(_p->szTextCodecName);
		return false;
	}

	int c = lLines.count();
	
	// FIXME: Write a temporary file and rename!!!
	int i=0;
	
	QByteArray ba;
	
	if(_p->bByteOrderMark)
	{
		unsigned char buffer[3];
		buffer[0] = 0xef;
		buffer[1] = 0xbb;
		buffer[2] = 0xbf;
		
		if(f.write((const char *)buffer,3) != 3)
		{
			QString szDetail = f.errorString();
			szError = szDetail.isEmpty() ? __tr("File I/O error") : szDetail;
			return false;
		}
	}

	C3TextEditorLine * pLine;

	while(i < c-1)
	{
		pLine = lLines.at(i);
	
		ba = oEncoder.encode(pLine->szText);
		ba.append('\n');
		if(f.write(ba) != ba.size())
		{
			QString szDetail = f.errorString();
			szError = szDetail.isEmpty() ? __tr("File I/O error") : szDetail;
			return false;
		}
		i++;
	}

	pLine = lLines.at(i);

	// last line without newline
	if(!pLine->szText.isEmpty())
	{
		ba = oEncoder.encode(pLine->szText);
		if(f.write(ba) != ba.size())
		{
			QString szDetail = f.errorString();
			szError = szDetail.isEmpty() ? __tr("File I/O error") : szDetail;
			return false;
		}
	}

	return true;
}
