#ifndef _C3FileWatcher_h_
#define _C3FileWatcher_h_
//=============================================================================
//
//   File : C3FileWatcher.h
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

#include <QObject>
#include <QString>
#include <QStringList>

class C3FileWatcherPrivate;

///
/// \class C3FileWatcher
/// \brief Monitors open files for modifications made outside of the application
///
/// Detection runs on a slave thread. Each watched file has a "known" state
/// (size and modification time) which is updated whenever we read or write
/// the file ourselves. Any other change emits fileModifiedOnDisk().
///
class C3FileWatcher : public QObject
{
	Q_OBJECT
public:
	C3FileWatcher();
	virtual ~C3FileWatcher();

private:

	static C3FileWatcher * m_pInstance;

	C3FileWatcherPrivate * m_pC3FW;

public:

	static C3FileWatcher * instance()
	{
		return m_pInstance;
	}

	// Returns the key used to identify the file (canonical path, if possible)
	static QString normalizePath(const QString &szPath);

	// Reference counted. The current disk state becomes the known state.
	void addPath(const QString &szPath);
	void removePath(const QString &szPath);

	// Bracket writes performed by our own code. Changes made in between are not reported.
	// beginOwnWrite() returns the key that must be passed to endOwnWrite().
	QString beginOwnWrite(const QString &szPath);
	void endOwnWrite(const QString &szKey);

	// Makes the current disk state the known state (i.e. we have just read the file).
	void updateKnownState(const QString &szPath);

	// Synchronous check: true if the file on disk differs from the known state.
	bool isModifiedOnDisk(const QString &szPath);

	// Called on the slave thread.
	void checkPath(const QString &szKey);
	QStringList watchedKeys();

signals:

	// Emitted from the slave thread: connect with an auto or queued connection.
	void fileModifiedOnDisk(const QString &szKey);

}; // class C3FileWatcher

#endif //!_C3FileWatcher_h_
