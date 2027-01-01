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
	if( (nChar >= 'B' && nChar <= 'Z') || 
			(nChar >= '0' && nChar <= '9') )
	{
		static CString outFileName;
		static OSVERSIONINFO info;
		bool useBatchFile = Prefs.UseBatchFile();

		if(outFileName.IsEmpty())
		{
			info.dwOSVersionInfoSize = sizeof(OSVERSIONINFO);
			GetVersionEx(&info); 
			
			if(info.dwPlatformId == VER_PLATFORM_WIN32_WINDOWS)
			{
				GetWindowsDirectory(outFileName.GetBuffer(_MAX_PATH + 1), _MAX_PATH);
				outFileName.ReleaseBuffer();
			}
			else if(info.dwPlatformId == VER_PLATFORM_WIN32_NT)
			{
				GetEnvironmentVariable("USERPROFILE", outFileName.GetBuffer(_MAX_PATH + 1), _MAX_PATH);
				outFileName.ReleaseBuffer();
			}
			
			if(!outFileName.IsEmpty())
				outFileName += "\\Desktop\\show.bat";
			else
				outFileName = "c:\\show.bat";
		}
		
		static ofstream TempFile(outFileName, ios::app);	// gets closed automatically...
		char cmd = static_cast<char>(nChar);
		KeyCommands::Mode mode = Prefs.GetKeyMode(nChar);
		
		if (mode == KeyCommands::Mode::List)
		{
			HandleListCommand(cmd);
		}
		else if (mode == KeyCommands::Mode::Index)
		{
			if (!HandleIndexCommand(cmd, useBatchFile, TempFile))
				return;
		}
		else // Move or Copy
		{
			TRACE("COPY MODE!!!!!!!!!!!!!!");

			const CString destDir = Prefs.GetExpandedKeyCommand(cmd);
			CString destName = destDir;
			destName += '\\';
			destName += StripPath(TheDibLib.Curr()->Name());

			if(!IsDir(destDir))
			{
				try
				{
					MondoCreateDirectory(destDir);
				}
				catch(const CString& msg)
				{
					if(!msg.IsEmpty()) // empty string means user has been alerted...
					{
						AfxMessageBox(msg);
						return;
					}
				}
			}
		
			if(destDir.GetLength())
			{
				if (Prefs.safeCopyMode && Exists(destName))
				{
					destName = NextFileName(destName);

					if (destName.IsEmpty())
					{
						AfxMessageBox("Unable to generate a unique destination filename.");
						return;
					}
				}

				if(mode == KeyCommands::Mode::Move)
				{
					if(useBatchFile)
						TempFile << "move" << '\t' << "\"" << TheDibLib.Curr()->Name() << "\"" << '\t' << "\"" << destName << "\"" << endl;
					else
					{
						DWORD flags = MOVEFILE_COPY_ALLOWED;

						if (!Prefs.safeCopyMode)
							flags |= MOVEFILE_REPLACE_EXISTING;

						::MoveFileEx(TheDibLib.Curr()->Name(), destName, flags);
					}
				}
				else
				{
					// note: The third parameter of CopyFile() is bFailIfExists.  so if safeCopyMode then failIfExists!!
					if(useBatchFile)
						TempFile << "copy" << '\t' << "\"" << TheDibLib.Curr()->Name() << "\"" << '\t' << "\"" << destName << "\"" << endl;
					else
						::CopyFile(TheDibLib.Curr()->Name(), destName, Prefs.safeCopyMode);

				}
			}
		}
	}									   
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

void KeyCommandHandler::HandleListCommand(char cmd)
{
	TRACE("LIST MODE!!!!!!!!!!!!!!");

	const CString listname = Prefs.GetExpandedKeyCommand(cmd);
	ofstream list(listname, ios::app);

	list << TheDibLib.Curr()->Name() << endl;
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

	if (!IsDir(destDir))
	{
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
	}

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
			CopyFile(TheDibLib.Curr()->Name(), destName, FALSE);
		}
	}

	return true;
}

/////////////////////////////////////////////////////////////////////////////
