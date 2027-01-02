// KeyCmd.cpp: implementation of the KeyCommandHandler class.
//
//////////////////////////////////////////////////////////////////////

#include "STDAFX.H"
#include "showart.h"
#include "KeyCommandHandler.h"
#include "dib_iter.h"
#include "WinUtil.h"
#include "Filename.h"
/*
#include "mainfrm.h"
#include "doc.h"
#include "dib_iter.h"
#include "view.h"
#include "fullscre.h"
*/

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

constexpr UINT VK_PAGEUP = VK_PRIOR;
constexpr UINT VK_PAGEDOWN = VK_NEXT;

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

static CString StripPath(const CString& fname)
{
	int indexName;

	if((indexName = fname.ReverseFind('\\')) < 0)
		return fname;
	else
		return fname.Right(fname.GetLength() - indexName - 1);
}

static CString GetParentDirName(const CString& fname)
{
	// TODO -- call the below method and simplify this one.  Jan 2010
	int indexName;

	if((indexName = fname.ReverseFind('\\')) < 0)
		return fname; // TODO this looks like a fat bug!!!
	else
	{
		CString s = fname.Left(indexName);

		if((indexName = s.ReverseFind('\\')) < 0)
			return fname;

		return s.Right(s.GetLength() - indexName - 1);
	}
}



KeyCommandHandler::KeyCommandHandler(UINT nChar, CWnd& aWnd, Dib** aPPDib)
	: wnd(aWnd), ppDib(aPPDib)
{
	if (IsFileCommand(nChar) && !HandleFileCommand(nChar))
		return;

	HandleNavigation(nChar);
}

/////////////////////////////////////////////////////////////////////////////

KeyCommandHandler::~KeyCommandHandler()
{

}

/////////////////////////////////////////////////////////////////////////////

void KeyCommandHandler::NextDib()
{
	PrevOrNextDib(true);
}

/////////////////////////////////////////////////////////////////////////////

void KeyCommandHandler::PrevDib()
{
	PrevOrNextDib(false);
}

/////////////////////////////////////////////////////////////////////////////

void KeyCommandHandler::PrevOrNextDib(bool isNext)
{
	Dib* pDib;

	if(isNext)
		pDib = TheDibLib.Next();
	else
		pDib = TheDibLib.Prev();
	
	if(ppDib)
		*ppDib = pDib;

	if(::IsWindow(wnd.m_hWnd))
		wnd.Invalidate(TRUE); 
}

/////////////////////////////////////////////////////////////////////////////

void KeyCommandHandler::ReportFileError(const CString& operation, const CString& destName, DWORD error)
{
	TCHAR errorText[1024] = {};

	::FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, error, 0, errorText, _countof(errorText), nullptr);

	CString msg;
	msg.Format("%s failed:\n%s\n\nWindows error %lu:\n%s", operation.GetString(), destName.GetString(), error, errorText);

	AfxMessageBox(msg);
}

/////////////////////////////////////////////////////////////////////////////

bool KeyCommandHandler::IsFileCommand(UINT nChar)
{
	return (nChar >= 'B' && nChar <= 'Z') || (nChar >= '0' && nChar <= '9');
}

/////////////////////////////////////////////////////////////////////////////

bool KeyCommandHandler::HandleFileCommand(UINT nChar)
{
	char cmd = static_cast<char>(nChar);
	KeyCommands::Mode mode = Prefs.GetKeyMode(nChar);

	if (mode == KeyCommands::Mode::List)
		return HandleListCommand(cmd);

	bool useBatchFile = Prefs.UseBatchFile();
	ofstream batchFile;

	if (useBatchFile && !OpenBatchFile(batchFile))
		return false;

	bool success;

	if (mode == KeyCommands::Mode::Index)
		success = HandleIndexCommand(cmd, useBatchFile, batchFile);
	else
		success = HandleCopyMoveCommand(cmd, mode == KeyCommands::Mode::Move, useBatchFile, batchFile);

	if (useBatchFile)
	{
		batchFile.close();

		if (batchFile.fail())
		{
			AfxMessageBox("Unable to write batch file:\nshow.bat");
			return false;
		}
	}

	return success;
}

/////////////////////////////////////////////////////////////////////////////

void KeyCommandHandler::HandleNavigation(UINT nChar)
{
	switch (nChar)
	{
		case VK_DELETE:
		{
			int del = TheDibLib.GetCurr();

			if (del >= 0)
				TheDibLib.DeleteFile(del);

			PrevDib();
			NextDib();
			break;
		}

		case VK_LEFT:
		case VK_UP:
		case VK_PAGEUP:
			PrevDib();
			break;

		case VK_RIGHT:
		case VK_DOWN:
		case VK_PAGEDOWN:
		default:
			NextDib();
			break;
	}
}

/////////////////////////////////////////////////////////////////////////////

bool KeyCommandHandler::HandleListCommand(char cmd)
{
	TRACE("LIST MODE");

	const CString listname = Prefs.GetExpandedKeyCommand(cmd);
	ofstream list(listname, ios::app);

	if (list.fail())
	{
		AfxMessageBox("Unable to open list file:\n" + listname);
		return false;
	}

	list << TheDibLib.Curr()->Name() << endl;
	list.close();

	if (list.fail())
	{
		AfxMessageBox("Unable to write list file:\n" + listname);
		return false;
	}

	return true;
}

/////////////////////////////////////////////////////////////////////////////

bool KeyCommandHandler::HandleIndexCommand(
	char cmd, bool useBatchFile, std::ofstream& batchFile)
{
	TRACE("INDEX MODE!!!!!!!!!!!!!!");

	const CString destDir = Prefs.GetExpandedKeyCommand(cmd);

	CString destName = destDir;
	destName += '\\';
	destName += GetParentDirName(TheDibLib.Curr()->Name());
	destName += ".jpg";

	if (!EnsureDirectoryExists(destDir))
		return false;

	if (destDir.GetLength())
	{
		if (useBatchFile)
		{
			batchFile << "del" << '\t'
				<< "\"" << destName << "\"" << endl;

			batchFile << "copy" << '\t'
				<< "\"" << TheDibLib.Curr()->Name() << "\""
				<< '\t' << "\"" << destName << "\"" << endl;
		}
		else
		{
			if (!::CopyFile(TheDibLib.Curr()->Name(), destName, FALSE))
			{
				ReportFileError("Index", destName, ::GetLastError());
				return false;
			}
		}
	}

	return true;
}

/////////////////////////////////////////////////////////////////////////////

bool KeyCommandHandler::HandleCopyMoveCommand(
	char cmd, bool isMove, bool useBatchFile, std::ofstream& batchFile)
{
	TRACE("%s MODE\n", isMove ? "MOVE" : "COPY");

	const CString destDir = Prefs.GetExpandedKeyCommand(cmd);

	CString destName = destDir;
	destName += '\\';
	destName += StripPath(TheDibLib.Curr()->Name());

	if (!EnsureDirectoryExists(destDir))
		return false;

	if (destDir.GetLength())
	{
		if (Prefs.safeCopyMode && Exists(destName))
		{
			destName = NextFileName(destName);

			if (destName.IsEmpty())
			{
				AfxMessageBox("Unable to generate a unique destination filename.");
				return false;
			}
		}

		if (isMove)
		{
			if (useBatchFile)
			{
				batchFile << "move" << '\t'
					<< "\"" << TheDibLib.Curr()->Name() << "\""
					<< '\t' << "\"" << destName << "\"" << endl;
			}
			else
			{
				DWORD flags = MOVEFILE_COPY_ALLOWED;

				if (!Prefs.safeCopyMode)
					flags |= MOVEFILE_REPLACE_EXISTING;

				if (!::MoveFileEx(TheDibLib.Curr()->Name(), destName, flags))
				{
					ReportFileError("Move", destName, ::GetLastError());
					return false;
				}
			}
		}
		else
		{
			if (useBatchFile)
			{
				batchFile << "copy" << '\t'
					<< "\"" << TheDibLib.Curr()->Name() << "\""
					<< '\t' << "\"" << destName << "\"" << endl;
			}
			else
			{
				// The third parameter is bFailIfExists.
				if (!::CopyFile(TheDibLib.Curr()->Name(), destName, Prefs.safeCopyMode))
				{
					ReportFileError("Copy", destName, ::GetLastError());
					return false;
				}
			}
		}
	}

	return true;
}

/////////////////////////////////////////////////////////////////////////////

bool KeyCommandHandler::EnsureDirectoryExists(const CString& destDir)
{
	if (IsDir(destDir))
		return true;

	try
	{
		MondoCreateDirectory(destDir);
	}
	catch (const CString& msg)
	{
		if (!msg.IsEmpty())
			AfxMessageBox(msg);

		return false;
	}

	return true;
}

/////////////////////////////////////////////////////////////////////////////

bool KeyCommandHandler::OpenBatchFile(std::ofstream& batchFile)
{
	PWSTR path = nullptr;
	HRESULT hr = SHGetKnownFolderPath(FOLDERID_Desktop, 0, nullptr, &path);

	CString outFileName;

	if (SUCCEEDED(hr))
		outFileName = path;

	CoTaskMemFree(path);

	if (outFileName.IsEmpty())
	{
		AfxMessageBox("Unable to locate the Desktop folder.");
		return false;
	}

	outFileName += "\\show.bat";

	batchFile.open(outFileName, ios::app);

	if (batchFile.fail())
	{
		AfxMessageBox("Unable to open batch file:\n" + outFileName);
		return false;
	}

	return true;
}

/////////////////////////////////////////////////////////////////////////////
