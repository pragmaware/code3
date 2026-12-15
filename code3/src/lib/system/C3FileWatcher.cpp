//=============================================================================
//
//   File : C3FileWatcher.cpp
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

#include "C3FileWatcher.h"

#include <QFileInfo>
#include <QDateTime>
#include <QDir>
#include <QHash>
#include <QSet>
#include <QStringList>
#include <QMutex>
#include <QMutexLocker>
#include <QThread>
#include <QTimer>
#include <QFileSystemWatcher>

// The poll catches what inotify misses: files replaced via rename (the watch
// is dropped) and filesystems without change notifications.
#define POLL_INTERVAL_MSECS 3000

// Large polls are split in chunks of this many files...
#define POLL_CHUNK_SIZE 2000

// ...with this pause in between, so the event loop (and inotify) keeps running.
#define POLL_CHUNK_PAUSE_MSECS 50

class C3FileWatcherSignature
{
public:
	bool bExists;
	qint64 iSize;
	qint64 iModificationTime;

public:
	C3FileWatcherSignature()
		: bExists(false), iSize(0), iModificationTime(0)
	{
	}

	static C3FileWatcherSignature current(const QString &szPath)
	{
		C3FileWatcherSignature s;

		QFileInfo inf(szPath);

		if(!inf.exists())
			return s;

		s.bExists = true;
		s.iSize = inf.size();
		s.iModificationTime = inf.lastModified().toMSecsSinceEpoch();

		return s;
	}

	bool operator == (const C3FileWatcherSignature &o) const
	{
		return (bExists == o.bExists) && (iSize == o.iSize) && (iModificationTime == o.iModificationTime);
	}

	bool operator != (const C3FileWatcherSignature &o) const
	{
		return !(*this == o);
	}
};

class C3FileWatcherEntry
{
public:
	int iRefCount;
	int iOwnWriteDepth;
	C3FileWatcherSignature oKnown;
	C3FileWatcherSignature oLastReported;

public:
	C3FileWatcherEntry()
		: iRefCount(0), iOwnWriteDepth(0)
	{
	}
};

// Lives in the slave thread.
class C3FileWatcherWorker : public QObject
{
	Q_OBJECT
public:
	C3FileWatcher * m_pWatcher;
	QFileSystemWatcher * m_pFileSystemWatcher;
	QTimer * m_pPollTimer;

	// Paths currently known to QFileSystemWatcher (its files() copies a list on each call)
	QSet<QString> m_hWatched;

	// The poll pass in progress (possibly spanning multiple chunks)
	QStringList m_lPassKeys;
	int m_iPassPosition;
	bool m_bPassRunning;

public:
	C3FileWatcherWorker(C3FileWatcher * pWatcher)
		: QObject(), m_pWatcher(pWatcher), m_pFileSystemWatcher(NULL), m_pPollTimer(NULL), m_iPassPosition(0), m_bPassRunning(false)
	{
	}

	void start()
	{
		m_pFileSystemWatcher = new QFileSystemWatcher(this);
		QObject::connect(m_pFileSystemWatcher,&QFileSystemWatcher::fileChanged,this,&C3FileWatcherWorker::slotFileChanged);

		m_pPollTimer = new QTimer(this);
		QObject::connect(m_pPollTimer,&QTimer::timeout,this,&C3FileWatcherWorker::slotPoll);
		m_pPollTimer->start(POLL_INTERVAL_MSECS);
	}

	void stop()
	{
		delete m_pPollTimer;
		m_pPollTimer = NULL;

		delete m_pFileSystemWatcher;
		m_pFileSystemWatcher = NULL;

		m_hWatched.clear();
		m_lPassKeys.clear();
		m_bPassRunning = false;
	}

	void watch(const QString &szKey)
	{
		if(!m_pFileSystemWatcher)
			return;

		if(m_hWatched.contains(szKey))
			return;

		if(!QFileInfo::exists(szKey))
			return; // the poll retries

		if(m_pFileSystemWatcher->addPath(szKey))
			m_hWatched.insert(szKey);
	}

	void unwatch(const QString &szKey)
	{
		if(!m_pFileSystemWatcher)
			return;

		if(!m_hWatched.remove(szKey))
			return;

		m_pFileSystemWatcher->removePath(szKey);
	}

	void pollChunk()
	{
		int iEnd = m_iPassPosition + POLL_CHUNK_SIZE;
		if(iEnd > m_lPassKeys.count())
			iEnd = m_lPassKeys.count();

		while(m_iPassPosition < iEnd)
		{
			const QString &szKey = m_lPassKeys.at(m_iPassPosition);

			watch(szKey);
			m_pWatcher->checkPath(szKey);

			m_iPassPosition++;
		}

		if(m_iPassPosition < m_lPassKeys.count())
		{
			QTimer::singleShot(POLL_CHUNK_PAUSE_MSECS,this,&C3FileWatcherWorker::pollChunk);
			return;
		}

		m_lPassKeys.clear();
		m_bPassRunning = false;
	}

public slots:

	void slotFileChanged(const QString &szKey)
	{
		// A file replaced via rename may have dropped the watch: re-add it if possible
		if(m_pFileSystemWatcher && !m_pFileSystemWatcher->files().contains(szKey))
		{
			m_hWatched.remove(szKey);
			watch(szKey);
		}

		m_pWatcher->checkPath(szKey);
	}

	void slotPoll()
	{
		// previous pass still running (very many files): skip this tick
		if(m_bPassRunning)
			return;

		m_lPassKeys = m_pWatcher->watchedKeys();
		m_iPassPosition = 0;
		m_bPassRunning = true;

		pollChunk();
	}

}; // class C3FileWatcherWorker

class C3FileWatcherPrivate
{
public:
	QThread * pThread;
	C3FileWatcherWorker * pWorker;

	// Protects hEntries
	QMutex oMutex;
	QHash<QString,C3FileWatcherEntry> hEntries;
};

#define _p m_pC3FW

C3FileWatcher * C3FileWatcher::m_pInstance = NULL;

C3FileWatcher::C3FileWatcher()
	: QObject()
{
	m_pInstance = this;

	_p = new C3FileWatcherPrivate();

	_p->pThread = new QThread();
	_p->pWorker = new C3FileWatcherWorker(this);
	_p->pWorker->moveToThread(_p->pThread);

	_p->pThread->start();

	C3FileWatcherWorker * pWorker = _p->pWorker;
	QMetaObject::invokeMethod(pWorker,[pWorker](){ pWorker->start(); },Qt::QueuedConnection);
}

C3FileWatcher::~C3FileWatcher()
{
	C3FileWatcherWorker * pWorker = _p->pWorker;
	QMetaObject::invokeMethod(pWorker,[pWorker](){ pWorker->stop(); },Qt::BlockingQueuedConnection);

	_p->pThread->quit();
	_p->pThread->wait();

	delete _p->pWorker;
	delete _p->pThread;
	delete _p;

	m_pInstance = NULL;
}

QString C3FileWatcher::normalizePath(const QString &szPath)
{
	QFileInfo inf(szPath);

	QString szCanonical = inf.canonicalFilePath();
	if(!szCanonical.isEmpty())
		return szCanonical;

	return QDir::cleanPath(inf.absoluteFilePath());
}

void C3FileWatcher::addPath(const QString &szPath)
{
	if(szPath.isEmpty())
		return;

	QString szKey = normalizePath(szPath);

	{
		QMutexLocker oLocker(&(_p->oMutex));

		C3FileWatcherEntry &e = _p->hEntries[szKey];
		e.iRefCount++;

		if(e.iRefCount > 1)
			return;

		if(e.iOwnWriteDepth == 0)
		{
			e.oKnown = C3FileWatcherSignature::current(szKey);
			e.oLastReported = e.oKnown;
		}
	}

	C3FileWatcherWorker * pWorker = _p->pWorker;
	QMetaObject::invokeMethod(pWorker,[pWorker,szKey](){ pWorker->watch(szKey); },Qt::QueuedConnection);
}

void C3FileWatcher::removePath(const QString &szPath)
{
	if(szPath.isEmpty())
		return;

	QString szKey = normalizePath(szPath);

	{
		QMutexLocker oLocker(&(_p->oMutex));

		QHash<QString,C3FileWatcherEntry>::iterator it = _p->hEntries.find(szKey);
		if(it == _p->hEntries.end())
			return;

		it->iRefCount--;

		if(it->iRefCount > 0)
			return;

		// still being written: endOwnWrite() will remove it
		if(it->iOwnWriteDepth > 0)
			return;

		_p->hEntries.erase(it);
	}

	C3FileWatcherWorker * pWorker = _p->pWorker;
	QMetaObject::invokeMethod(pWorker,[pWorker,szKey](){ pWorker->unwatch(szKey); },Qt::QueuedConnection);
}

QString C3FileWatcher::beginOwnWrite(const QString &szPath)
{
	QString szKey = normalizePath(szPath);

	QMutexLocker oLocker(&(_p->oMutex));

	_p->hEntries[szKey].iOwnWriteDepth++;

	return szKey;
}

void C3FileWatcher::endOwnWrite(const QString &szKey)
{
	QMutexLocker oLocker(&(_p->oMutex));

	QHash<QString,C3FileWatcherEntry>::iterator it = _p->hEntries.find(szKey);
	if(it == _p->hEntries.end())
		return;

	if(it->iOwnWriteDepth > 0)
		it->iOwnWriteDepth--;

	if(it->iOwnWriteDepth > 0)
		return;

	if(it->iRefCount < 1)
	{
		// was not watched (or was removed while writing)
		_p->hEntries.erase(it);
		return;
	}

	it->oKnown = C3FileWatcherSignature::current(szKey);
	it->oLastReported = it->oKnown;
}

void C3FileWatcher::updateKnownState(const QString &szPath)
{
	if(szPath.isEmpty())
		return;

	QString szKey = normalizePath(szPath);

	QMutexLocker oLocker(&(_p->oMutex));

	QHash<QString,C3FileWatcherEntry>::iterator it = _p->hEntries.find(szKey);
	if(it == _p->hEntries.end())
		return;

	it->oKnown = C3FileWatcherSignature::current(szKey);
	it->oLastReported = it->oKnown;
}

bool C3FileWatcher::isModifiedOnDisk(const QString &szPath)
{
	if(szPath.isEmpty())
		return false;

	QString szKey = normalizePath(szPath);

	QMutexLocker oLocker(&(_p->oMutex));

	QHash<QString,C3FileWatcherEntry>::iterator it = _p->hEntries.find(szKey);
	if(it == _p->hEntries.end())
		return false;

	return C3FileWatcherSignature::current(szKey) != it->oKnown;
}

void C3FileWatcher::checkPath(const QString &szKey)
{
	{
		QMutexLocker oLocker(&(_p->oMutex));

		QHash<QString,C3FileWatcherEntry>::iterator it = _p->hEntries.find(szKey);
		if(it == _p->hEntries.end())
			return;

		if(it->iOwnWriteDepth > 0)
			return;

		C3FileWatcherSignature oCurrent = C3FileWatcherSignature::current(szKey);

		if(oCurrent == it->oKnown)
		{
			it->oLastReported = oCurrent;
			return;
		}

		// already reported this exact state
		if(oCurrent == it->oLastReported)
			return;

		it->oLastReported = oCurrent;
	}

	emit fileModifiedOnDisk(szKey);
}

QStringList C3FileWatcher::watchedKeys()
{
	QMutexLocker oLocker(&(_p->oMutex));

	return _p->hEntries.keys();
}

#include "C3FileWatcher.moc"
