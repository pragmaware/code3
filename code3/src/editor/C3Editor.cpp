//=============================================================================
//
//   File : C3Editor.cpp
//   Creation Date : mar 20 ott 2015 01:03:26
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

#include "C3Editor.h"
#include "C3EditorFactory.h"
#include "C3EditorFormat.h"
#include "C3MainWindow.h"
#include "C3DockWorkspaceBrowser.h"
#include "C3Workspace.h"
#include "C3FileWatcher.h"

#include <QMessageBox>
#include <QDateTime>
#include <QFileDialog>
#include <QJsonObject>
#include <QKeyEvent>
#include <QShowEvent>
#include <QFileInfo>
#include <QPushButton>
#include <QTimer>

class C3EditorPrivate
{
public:
	C3EditorFactory * pFactory;
	QString szTitle;
	QString szPath;
	int iId;
	bool bModified;
	bool bReadOnly;
	bool bModifiedOnDisk;
	QString szWatchedPath;
	C3DockWorkspaceBrowserEditorItem * pWorkspaceBrowserItem;
	qint64 iLastShowEventTime;
};

#define _p m_pC3E

static int g_iNextEditorId = 0;

C3Editor::C3Editor(C3EditorFactory * pFactory,QWidget * pParent,const QString &szAlertSourceName)
	: QWidget(pParent), C3AlertSource(szAlertSourceName), C3FindTarget(C3FindTarget::Editor)
{
	_p = new C3EditorPrivate();
	g_iNextEditorId++;
	_p->iId = g_iNextEditorId;
	_p->pFactory = pFactory;
	_p->szTitle = __utf8("<no title assigned>");
	_p->bModified = false;
	_p->bReadOnly = false;
	_p->bModifiedOnDisk = false;
	_p->pWorkspaceBrowserItem = NULL;
	_p->iLastShowEventTime = 0;
}

C3Editor::~C3Editor()
{
	if(!_p->szWatchedPath.isEmpty())
		C3FileWatcher::instance()->removePath(_p->szWatchedPath);

	delete _p;
}

bool C3Editor::saveState(QJsonObject &oObject)
{
	return false;
}

bool C3Editor::supportsFindOperations()
{
	return false;
}

bool C3Editor::findOperationInitialSearchInSelection()
{
	return false;
}

QString C3Editor::findOperationGetInitialSearchString()
{
	return QString();
}

bool C3Editor::findOperationRun(C3FindOperation * pOperation)
{
	return false;
}

bool C3Editor::findOperationReplace(C3FindOperation * pOperation,const QString &szText)
{
	return false;
}


void C3Editor::fillViewMenu(QMenu *pMenu)
{
}

void C3Editor::fillEditMenu(QMenu *pMenu)
{
}

void C3Editor::fillFXMenu(QMenu *pMenu)
{
}

void C3Editor::setWorkspaceBrowserItem(C3DockWorkspaceBrowserEditorItem * it)
{
	_p->pWorkspaceBrowserItem = it;
}

C3DockWorkspaceBrowserEditorItem * C3Editor::workspaceBrowserItem()
{
	return _p->pWorkspaceBrowserItem;
}

int C3Editor::id() const
{
	return _p->iId;
}

C3EditorFactory * C3Editor::factory() const
{
	return _p->pFactory;
}

const QString & C3Editor::factoryId() const
{
	return _p->pFactory->id();
}

const QString & C3Editor::title() const
{
	return _p->szTitle;
}

void C3Editor::setTitle(const QString &szTitle)
{
	if(szTitle == _p->szTitle)
		return;
	
	_p->szTitle = szTitle;

	emit titleChanged(this);
}

const QString & C3Editor::path() const
{
	return _p->szPath;
}

QString C3Editor::fileName() const
{
	if(_p->szPath.isEmpty())
		return QString();
	int idx = _p->szPath.lastIndexOf(QDir::separator());
	if(idx < 0)
		return _p->szPath; // ????????
	return _p->szPath.mid(idx+1);
}

QString C3Editor::directory() const
{
	if(_p->szPath.isEmpty())
		return QString();
	int idx = _p->szPath.lastIndexOf(QDir::separator());
	if(idx < 0)
		return _p->szPath; // ????????
	return _p->szPath.mid(0,idx);
}

void C3Editor::setPath(const QString &szPath)
{
	if(szPath == _p->szPath)
		return;
	
	_p->szPath = szPath;

	if(!_p->szWatchedPath.isEmpty())
		C3FileWatcher::instance()->removePath(_p->szWatchedPath);

	_p->szWatchedPath = szPath.isEmpty() ? QString() : C3FileWatcher::normalizePath(szPath);

	if(!_p->szWatchedPath.isEmpty())
		C3FileWatcher::instance()->addPath(_p->szWatchedPath);

	setModifiedOnDisk(false);

	emit pathChanged(this);
}

const QString & C3Editor::watchedPath() const
{
	return _p->szWatchedPath;
}

bool C3Editor::modifiedOnDisk() const
{
	return _p->bModifiedOnDisk;
}

void C3Editor::setModifiedOnDisk(bool bModifiedOnDisk)
{
	if(_p->bModifiedOnDisk == bModifiedOnDisk)
		return;

	_p->bModifiedOnDisk = bModifiedOnDisk;

	emit modifiedOnDiskStateChanged(this);
}

bool C3Editor::canReloadFromDisk()
{
	return false;
}

bool C3Editor::reloadFromDisk()
{
	return false;
}

void C3Editor::fileModifiedOnDisk()
{
	setModifiedOnDisk(true);
	maybeAutoReload();
}

void C3Editor::maybeAutoReload()
{
	if(!_p->bModifiedOnDisk)
		return;

	if(modified())
		return; // the user must decide (upon save)

	if(path().isEmpty() || !canReloadFromDisk())
		return;

	// deleted: keep the contents, reload if it comes back
	if(!QFileInfo::exists(path()))
		return;

	if(reload())
		info(__tr("The file %1 was modified on disk and has been reloaded").arg(path()));
}

bool C3Editor::reload()
{
	if(path().isEmpty() || !canReloadFromDisk())
		return false;

	// Before reading, so changes made while reading are detected
	C3FileWatcher::instance()->updateKnownState(path());

	setModifiedOnDisk(false);

	if(reloadFromDisk())
		return true;

	setModifiedOnDisk(true);
	return false;
}

bool C3Editor::saveInternalWatched(const QString &szPath,C3EditorFormat * pFormat,QString &szError)
{
	QString szKey = C3FileWatcher::instance()->beginOwnWrite(szPath);

	bool bRet = saveInternal(szPath,pFormat,szError);

	C3FileWatcher::instance()->endOwnWrite(szKey);

	if(!bRet)
		return false;

	C3FileWatcher::instance()->updateKnownState(path());

	setModifiedOnDisk(false);

	return true;
}

bool C3Editor::confirmOverwriteOfModifiedOnDiskFile()
{
	if(path().isEmpty())
		return true;

	if((!_p->bModifiedOnDisk) && (!C3FileWatcher::instance()->isModifiedOnDisk(path())))
		return true;

	setModifiedOnDisk(true);

	bool bExists = QFileInfo::exists(path());

	QMessageBox oBox(this);
	oBox.setIcon(QMessageBox::Warning);
	oBox.setWindowTitle(__tr("File Modified on Disk"));

	if(bExists)
		oBox.setText(__tr("The file '%1' has been modified on disk by another program.").arg(path()));
	else
		oBox.setText(__tr("The file '%1' has been deleted from disk by another program.").arg(path()));

	oBox.setInformativeText(
			bExists ?
				__tr("Overwrite it with your changes, or reload it from disk and lose your changes?") :
				__tr("Save it anyway?")
		);

	QPushButton * pOverwrite = oBox.addButton(bExists ? __tr("Overwrite") : __tr("Save"),QMessageBox::DestructiveRole);
	QPushButton * pReload = NULL;
	if(bExists && canReloadFromDisk())
		pReload = oBox.addButton(__tr("Reload from Disk"),QMessageBox::ResetRole);
	QPushButton * pCancel = oBox.addButton(__tr("Cancel Saving"),QMessageBox::RejectRole);

	oBox.setDefaultButton(pCancel);
	oBox.setEscapeButton(pCancel);

	oBox.exec();

	QAbstractButton * pClicked = oBox.clickedButton();

	if(pClicked == pOverwrite)
		return true;

	if(pReload && (pClicked == pReload))
		reload();

	return false;
}

bool C3Editor::modified() const
{
	return _p->bModified;
}

void C3Editor::setModified(bool bModified)
{
	if(_p->bModified == bModified)
		return;
	_p->bModified = bModified;

	// Changes were discarded (e.g. undone) while the file was modified on disk.
	// Deferred so a save in progress can clear the modified-on-disk state first.
	if((!bModified) && _p->bModifiedOnDisk)
		QTimer::singleShot(0,this,[this](){ maybeAutoReload(); });

	if(_p->bReadOnly && _p->bModified)
	{
		qDebug("WARNING: Setting a read only editor as modified!");
		setReadOnly(false);
	}

	emit modifiedStateChanged(this);
}

bool C3Editor::readOnly() const
{
	return _p->bReadOnly;
}

void C3Editor::setReadOnly(bool bReadOnly)
{
	if(_p->bReadOnly == bReadOnly)
		return;
	_p->bReadOnly = bReadOnly;

	if(_p->bReadOnly && _p->bModified)
	{
		qDebug("WARNING: Setting a modified editor as read only!");
		setModified(false);
	}

	emit readOnlyStateChanged(this);
}

bool C3Editor::closeFile(bool bCanAbort)
{
	if(!modified())
		return true;

	QMessageBox::StandardButtons oButtons = QMessageBox::Yes | QMessageBox::No;
	
	if(bCanAbort)
		oButtons |= QMessageBox::Cancel;

	QMessageBox::StandardButton eButton = QMessageBox::question(
			this,
			__tr("Save Changes?"),
			__tr("The file '%1' has been modified. Do you want to save the changes?").arg(path()),
			oButtons,
			QMessageBox::Yes
		);

	switch(eButton)
	{
		case QMessageBox::Yes:
			return save();
		break;
		case QMessageBox::No:
			// fall down
		break;
		default:
			// aborted
			return false;
		break;
	}

	return true;
}

bool C3Editor::save()
{
	if(!modified())
		return true;
	
	if(path().isEmpty())
		return saveAs();

	if(!confirmOverwriteOfModifiedOnDiskFile())
		return false;

	QString szError;

	if(saveInternalWatched(path(),NULL,szError))
		return true;

	QMessageBox::StandardButton eButton = QMessageBox::critical(
			this,
			__tr("File Saving Failed"),
			__tr("Failed to save the file '%1': %2").arg(path()).arg(szError),
			QMessageBox::Cancel | QMessageBox::Retry
		);

	switch(eButton)
	{
		case QMessageBox::Retry:
			return saveAs();
		break;
		//case QMessageBox::Cancel:
		default:
			// fall down
		break;
	}

	return false;
}

bool C3Editor::saveAs()
{
	for(;;)
	{
		QHash<QString,C3EditorFormat *> & hFormats = _p->pFactory->formatMap();

		QStringList lNameFilters;
		
		foreach(C3EditorFormat * pFormat,hFormats)
			lNameFilters << pFormat->fileDialogNameFilter();

		lNameFilters.sort();

		QFileDialog dlg(
			this,
			__tr("Select File Name"),
			C3MainWindow::instance()->currentDirectory()
		);
		
		dlg.setOptions(QFileDialog::DontUseNativeDialog);
		dlg.setFileMode(QFileDialog::AnyFile);
		dlg.setAcceptMode(QFileDialog::AcceptSave);
		dlg.setNameFilters(lNameFilters);
		if(format())
			dlg.selectNameFilter(format()->fileDialogNameFilter());

		if(!path().isEmpty())
			dlg.selectFile(path());

		if(dlg.exec() != QDialog::Accepted)
			return false;

		QStringList lFiles = dlg.selectedFiles();
		if(lFiles.count() < 1)
			continue; // no files selected?

		QString szPath = lFiles.at(0);
		if(szPath.isEmpty())
			continue; // ???

		QString szNameFilter = dlg.selectedNameFilter();

		C3EditorFormat * pSelectedFormat = NULL;
	
		foreach(C3EditorFormat * pFormat,hFormats)
		{
			if(pFormat->fileDialogNameFilter() == szNameFilter)
			{
				pSelectedFormat = pFormat;
				break;
			}
		}


		QMessageBox::StandardButton eButton;

#if 0
		// This is done by QFileDialog now
		QFileInfo inf(szPath);

		if(inf.exists())
		{
			eButton = QMessageBox::critical(
					this,
					__tr("Confirm Overwrite"),
					__tr("File '%1' already exists. Do you want to overwrite it?").arg(szPath),
					QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel
				);

			switch(eButton)
			{
				case QMessageBox::Cancel:
					return false;
				break;
				case QMessageBox::No:
					continue;
				break;
				//case QMessageBox::Yes:
				default:
					// continue
				break;
			}
		}
#endif

		QString szError;

		if(saveInternalWatched(szPath,pSelectedFormat,szError))
			break;

		eButton = QMessageBox::critical(
				this,
				__tr("File Saving Failed"),
				__tr("Failed to save the file '%1': %2").arg(szPath).arg(szError),
				QMessageBox::Cancel | QMessageBox::Retry
			);

		switch(eButton)
		{
			case QMessageBox::Cancel:
				return false;
			break;
			//case QMessageBox::Retry:
			default:
				// continue
			break;
		}
		// Try again.
	}

	C3Workspace::currentWorkspace()->notifyRescanNeeded();

	return true;
}

void C3Editor::repeatedOpen(const C3Link &oLink)
{
	// does nothing
}

QString C3Editor::relatedFilePath()
{
	return QString();
}

bool C3Editor::canOpenRelatedFile()
{
	return false;
}

void C3Editor::openRelatedFile()
{
}

void C3Editor::workspacePropertiesChanged()
{
}

void C3Editor::generalSettingsChanged()
{
}

bool C3Editor::createLink(C3Link &link)
{
	link.setPath(path());
	link.setEditorFactoryId(_p->pFactory->id());
	return true;
}

bool C3Editor::handleKeyEvent(QKeyEvent * e)
{
	return false;
}


void C3Editor::showEvent(QShowEvent * e)
{
	QWidget::showEvent(e);
	_p->iLastShowEventTime = QDateTime::currentDateTime().toMSecsSinceEpoch();
}

qint64 C3Editor::lastShowEventTime() const
{
	return _p->iLastShowEventTime;
}
