#ifndef __DIB_H__
#define __DIB_H__

#ifndef WIN32
#error 32-bit only!!
#endif

#ifndef _INC_IOSTREAM
#include <iostream>
#endif

#ifdef WIN32
#define huge
#define BNEXPORT  __declspec( dllexport )
#else
#define BNEXPORT _export
#endif

enum ArtType
{
	jpeg, tiff, bmp, gif, pngtype, unknown
};

class	BNEXPORT CArt
{

public:								  		 			   			  							  
	virtual 		~CArt();
	SIZE			GetFitToScreenSize();
	int				OK();   				
	operator 		int();				
	WORD 			Width() const;		
	WORD			Height() const;		
	HWND&			Owner();		// use for read and write!!
	void* operator	new( size_t nSize );
	void operator	delete( void* p );
	// for filling old posn. edges with background brush...					
	void			Fill(HDC hdc, POINT oldp, POINT newp);
	
	virtual void 	Show(HDC hdc,	int x = 0, int y = 0, int w = 0, int h = 0, DWORD rop = SRCCOPY);
	virtual void 	Show(			int x = 0, int y = 0, int w = 0, int h = 0, DWORD rop = SRCCOPY);
	static	int&	ShowErrorsInMessageBox();
	bool			IsPreview() const { return isPreview; }
	void			SetIsPreview(bool b) { isPreview = b; }

protected:						 			 
				CArt();		
	void		OK(int newOK);
	void		Width(int newW);
	void		Height(int newH);
	void		setFilename(LPCTSTR fname);
	LPCTSTR		getFilename();
		  						
	// KEEP THIS ONE PROTECTED!!!!!!!!
	virtual void Show_(HDC	hdc, int x, int y, int w, int h, DWORD rop) = 0;
private:	
	static int	showErrorsInMessageBox;
	WORD		width;
	WORD		height;
	int			ok;
	HWND		hwndOwner;		// window that "owns" the CArt, if any - for getting HDC's...  
	LPCTSTR		filename;
	
	// true if it's a NEF that can't have pixels read.  
	//Instead we use the much smaller jpeg thumbnail inside the NEF file.  
	//This is a workaround for the fact that WIC can't read NEF files directly.  The thumbnail is usually 1600x1200 or smaller, so it won't be as good as the full NEF, but it's better than nothing.
	// this flag needs to be checked before trying to save a NEF file.  Otherwise the nef file will be over-written with a jpeg!
	bool		isPreview = false;
};								  		   		 		  

 			 
class	BNEXPORT Dib : public CArt
{
public:	
	void			Image2Dib(LPCTSTR filename);  // new replacement for ALL image files
	static void		setScale(double num);
	static double   getScale();
	bool rotate(int numQuarterTurnsCW);
					Dib();
					Dib(LPCTSTR filename);			   				  	
					Dib(HGLOBAL hDib); // CF_DIB			   				  	
					Dib(HINSTANCE hInstance, int res_num);
	virtual 		~Dib();
	//void 			ShowWithPal(HDC	hdc = NULL);	 

	virtual void 	ShowWithPal(HDC hdc, int x = 0, int y = 0, int w = 0, int h = 0,
			 DWORD rop = SRCCOPY);
	virtual void 	ShowWithPal(int x = 0, int y = 0, int w = 0, int h = 0,
			 DWORD rop = SRCCOPY);
								 
	BOOL			OnPaletteChanged(HDC hdc);
	BOOL 			OnQueryNewPalette(HDC hdc);
	UINT 			Realize(HDC hdc, int background = FALSE);							   			  				 
	void			UnRealize(HDC hdc);							   			  
	LPCTSTR		 	Name();
	HBITMAP 		GetDDB(int w, int h);
	HBITMAP 		GetDDB(int w, int h, LPCTSTR label);
	HBITMAP 		GetDDB(HDC hdc, int w, int h, HPALETTE hpal = 0);
	HBITMAP 		GetDDB(HDC hdc, int w, int h, HPALETTE hpal, LPCTSTR label);
	HBITMAP 		GetDDB(HDC hdc, HPALETTE hpal = 0);
	const HPALETTE	GetPal()	const;
	HPALETTE 		GetPalCopy();
	const HGLOBAL 	GetHandle();
	HGLOBAL 		GetHandleCopy();
	BOOL			Write(LPCTSTR fileName, int jpegQuality);
	DWORD			ImageSize();
	void			Read(LPCTSTR szFileName);
	void			ClearAll();
	void			AutoSavePng(CAtlString& newname, int quality);
	LPCTSTR			GetFileName();
	ArtType			GetType();
	WORD			NumColorBits();
#ifdef _DEBUG
	void			DumpHeader(ostream* outStream = NULL);
#endif
protected:					 
	virtual void 	Show_(HDC	hdc, int x, int y, int w, int h, DWORD rop);
	virtual void 	ShowWithPal_(HDC	hdc, int x, int y, int w, int h, DWORD rop);
private:
	void			WriteWic(LPCTSTR outfilename, int jpegQuality);
	void			ReLoad();
	static double	scalingFactor;
	TCHAR			*fileName;  // unicode
	HGLOBAL			hRes;		// handle to dib in memory from LoadResource...
    BYTE huge *		lpDibBits ; // unicode
	HPALETTE		oldPal, newPal;
	BYTE huge*		lpDib;
	void			ctorBefore();	// code common to ALL constructors!!
	void			ctorAfter(); 	// code common to ALL constructors!!
	void			setDibBitsAddr();
	DWORD			HeaderSize() const;
	HPALETTE 		Palette();	// allocates memory!!!
	WORD 			PaletteSize();
	void 			setWidthAndHeight(); 
	//void 			setPal(HPALETTE aPal);
	BOOL 			OnPalette(HDC hdc, int background);
	WORD			NumColors();
	void			CopyHandle(HGLOBAL hDib);
	void			Free();		// free memory...
	void			Bmp2Dib(LPCTSTR filename);
	void			Gif2Dib(LPCTSTR filename);
	void			Tiff2Dib(LPCTSTR filename);
	void			Jpg2Dib(LPCTSTR filename);
	void			Png2Dib(LPCTSTR filename);
};


////////////////////////////////////////////////////////////////////
						 	  			   			 

#endif 
