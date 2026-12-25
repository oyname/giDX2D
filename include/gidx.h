// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at https://mozilla.org/MPL/2.0/.


/*---------------------------------------------------------
						  _ _______   __ ___  
					 	 (_)  _  \ \ / /(__ \
					 __ _ _| | | |\ V /  / _/
					/ _` | | | | |/   \ (____)
				   | (_| | | |/ // /^\ \
					\__, |_|___// / VERSION 3.25 12 2019
			        	__/ |
				   |___/    for VisualStudio V 16.3.4     
                                 
-----------------------------------------------------------
	gidx.h - Header-Datei
-----------------------------------------------------------
begin			: 3.10.2004
last changed		: 25.12.2026
---------------------------------------------------------*/

#ifndef GIDX_H
#define GIDX_H

#include <stdio.h>
#include <math.h>
#include "gidxgraphic.h"
#include "gidxinput.h"
#include "gidxsound.h"

/*
	Mathematische Sachen
*/
#define GX_PI    	   0.017453292f

/*
	Definiert für die Funktion flip().
	Die Werte wurden aus dem DX SDK übernommen
*/
#define GXFLIP_WAIT    0x00000001L
#define GXFLIP_NOVSYNC 0x00000008L

/*
	giDX Zeug. Wird verwendet beim initialisieren, 
	laden von Bitmaps, zeichnen der Bitmaps etc...
*/
#define GXFULLSCREEN   0
#define GXDEBUG        1
#define GXSYSTEMMEMORY 0
#define GXVIDEOMEMORY  1
#define GXTEXTURE      2
#define GXCLIPPING     1
#define GXCOLORKEY     2
#define GXADD          4	// Nur Texturen: Farben addieren, für Feuer und Licht. Schwarz bleibt unsichtbar.

/*
	Wird in giDXGraphic verwendet
	und definiert einige Farbformate
*/
#define GXRGB555       0
#define GXRGB565       1
#define GXRGB16        2
#define GXRGB24        3
#define GXRGB32        4

/*
	Wird verwendet von createfont()

	Es können auch die Windows Konstanten
	verwendet werden.
*/
#define GXDONTCARE	   FW_DONTCARE     
#define	GXTHIN		   FW_THIN   
#define	GXEXTRALIGHT   FW_EXTRALIGHT  
#define	GXULTRALIGHT   FW_ULTRALIGHT   
#define	GXLIGHT		   FW_LIGHT  
#define	GXNORMAL	   FW_NORMAL  
#define	GXREGULAR	   FW_REGULAR  
#define	GXMEDIUM	   FW_MEDIUM  
#define	GXSEMIBOLD	   FW_SEMIBOLD  
#define	GXDEMIBOLD	   FW_DEMIBOLD  
#define	GXBOLD		   FW_BOLD  
#define	GXEXTRABOLD	   FW_EXTRABOLD  
#define	GXULTRABOLD	   FW_ULTRABOLD  
#define	GXHEAVY		   FW_HEAVY 
#define	GXBLACK		   FW_BLACK  

/*
	Schliesst das Fenster beim verlassen der main() Funktion 
*/
#define GXRETURN       PostMessage(gethwnd(),WM_QUIT,0,0)

//
//	Speicherreservierung und Verwaltung
//
inline void freeimage(LPIMAGE lpimg){
	pGraphic->FreeImage(lpimg);
}

//
// Windows Zeug
//
inline int apptitle(const wchar_t* text){
	return SetWindowTextW(pGraphic->GetHWND(),text);
}

inline HWND gethwnd(){
	return pGraphic->GetHWND();
}

inline bool iswindow(){
	return !pGraphic->IsWindow();
}

//
//	G I D X G R A P H I C
//
inline int graphic(int x, int y, int bpp, int mode = 1){

	/*	    RÜCKGABEWERTE

		0	OK
		1	DirectDrawCreateEx
		2	SetCooperativeLevel
		3	SetDisplayMode
		4	CreateSurface
		5   GetAttachedSurface oder Backbuffer
		6	GetDisplayMode
		7	CreateClipper
		8	SetHWnd
		9	SetClipper
		10	QueryInterface
		11	CreateDevice
		12	Desktop hat weder 16 noch 32 Bit Farbtiefe
		110 GetHWND

		Fehler der Eingabe: 10, 20, 30, 201, 4, 5, 6
	*/
	if(!IsWindow(pGraphic->GetHWND()))
		return 110;

	pInput->SetScreenXY(x,y);
	const int res = pInput->InitInput(mode);
	if(res!=0) return res;

	return pGraphic->Graphic(x,y,bpp,mode);
}

inline LPIMAGE copyimage(LPIMAGE source, int mode = GXVIDEOMEMORY){
	LPIMAGE temp = pGraphic->NewImage();

	if(pGraphic->CreateImage(temp,source->imageWidth,source->imageHeight,mode)==0)
		pGraphic->CopyRect(0,0,source->imageWidth,source->imageHeight,0,0,source,temp);

	temp->width  = source->width;
	temp->height = source->height;
	temp->frame  = source->frame;
	temp->reihe  = source->reihe;
	return temp;
}

inline int cls(){
	return pGraphic->Cls();
}

inline unsigned long color(int r, int g, int b){
	return pGraphic->Color(r,g,b);
}

inline int flip(int flag){
	if(!IsIconic(gethwnd()))
	{
		Sleep(1);
		return pGraphic->Flip(flag);
	}

	// Solange das Fenster minimiert ist, wird DirectX freigegeben und gewartet.
	pGraphic->ShutDown();
	while(IsIconic(gethwnd()) && iswindow())
		Sleep(10);
	if(!iswindow())
		return 0;

	// Das Warten hat ein Ende. Initialisiere DirectX und
	// lade alle Bilder wieder in den Speicher.
	return graphic(pGraphic->GetX(),pGraphic->GetY(),pGraphic->GetBPP(),pGraphic->GetModus());
}

inline int createimage(LPLPIMAGE lplpimg, int x, int y, int mem = GXVIDEOMEMORY){
	*lplpimg = pGraphic->NewImage();
	return pGraphic->CreateImage(*lplpimg,x,y,mem);
}

inline int loadimage(const wchar_t* filename, LPLPIMAGE lplpimg, int operate = GXVIDEOMEMORY){
	*lplpimg = pGraphic->NewImage();
	return pGraphic->LoadImg(filename,*lplpimg,operate);
}

// Rückgabe 3: Größe oder Anzahl der Einzelbilder passt nicht zum Bild
inline int loadanimimage(const wchar_t* filename, LPLPIMAGE lplpimg, int width, int height, int frame, int operate = GXVIDEOMEMORY){
	const int ret = loadimage(filename,lplpimg,operate);
	if(ret!=0)
		return ret;

	LPIMAGE img = *lplpimg;
	if(width<1 || height<1 || frame<1 || width>img->imageWidth || height>img->imageHeight)
		return 3;

	img->width  = width;
	img->height = height;
	img->frame  = frame;
	img->reihe  = img->imageWidth/width;
	return 0;
}

inline int drawimage(int x, int y, LPIMAGE img, int flag, unsigned char alpha=255){
	return pGraphic->DrawImage(x,y,img,flag,alpha);
}

inline int drawrect(int x, int y, LPIMAGE img, int sx, int sy, int width, int height, int flag = GXCOLORKEY|GXCLIPPING, unsigned char alpha=255){
	return pGraphic->DrawRect(x,y,img,sx,sy,width,height,flag,alpha);
}

// Rückgabe: X-Position des Einzelbildes im Bildstreifen
inline int drawanimimage(int x, int y, LPIMAGE img, unsigned int frame, int flag = GXCOLORKEY|GXCLIPPING, unsigned char alpha=255){
	if(frame<1)
		frame=1;
	if(frame>img->frame)
		frame=img->frame;

	const int sx = static_cast<int>((frame-1)%img->reihe)*img->width;
	const int sy = static_cast<int>((frame-1)/img->reihe)*img->height;
	drawrect(x,y,img,sx,sy,img->width,img->height,flag,alpha);
	return sx;
}

inline bool collision(int x1, int y1, LPIMAGE img1, int frame1,
					  int x2, int y2, LPIMAGE img2, int frame2){
	return pGraphic->Collision(x1,y1,img1,frame1,x2,y2,img2,frame2);
}

inline bool collisionrect(int x1, int y1, LPIMAGE img1, int x2, int y2, LPIMAGE img2){
	return pGraphic->CollisionRect(x1,y1,img1,x2,y2,img2);
}

inline void colorkey(LPIMAGE img, unsigned int r, unsigned int g, unsigned int b){
	if(img!=nullptr)
		pGraphic->ColorKey(img,r,g,b);
}

inline int copyrect(int x, int y, int width, int height, int x2, int y2, LPIMAGE source, LPIMAGE dest){
	return pGraphic->CopyRect(x,y,width,height,x2,y2,source,dest);
}

inline void print(int x, int y, const wchar_t* text){
	pGraphic->Print(x,y,text);
}

inline HFONT createfont(int x, int y, int fnWeight, const wchar_t* face){
	return pGraphic->CreateFont(x,y,fnWeight,face);
}

inline void setfont(HFONT font){
	pGraphic->SetFont(font);
}

inline void fontcolor(int r, int g, int b){
	pGraphic->FontColor(r,g,b);
}

inline void getbackbuffer(LPLPIMAGE lplpimg){
	*lplpimg = pGraphic->GetBackBuffer();
}

inline int lockbuffer(LPIMAGE img){
	return pGraphic->LockBuffer(img);
}

inline int unlockbuffer(LPIMAGE img){
	return pGraphic->UnlockBuffer(img);
}

inline void setpixel(int x, int y){
	pGraphic->SetPixel(x,y);
}

inline unsigned long getpixel(int x, int y){
	return pGraphic->GetPixel(x,y);
}

inline int getred(unsigned long rgb){
	return pGraphic->GetRed(rgb);
}

inline int getgreen(unsigned long rgb){
	return pGraphic->GetGreen(rgb);
}

inline int getblue(unsigned long rgb){
	return pGraphic->GetBlue(rgb);
}

inline int getmode(LPIMAGE lpimg){
	return pGraphic->GetMode(lpimg);
}

inline int imagewidth(LPIMAGE img){
	return img->imageWidth;
}

// Alter Name mit Tippfehler, bleibt für vorhandene Programme
inline unsigned int imagewidht(LPIMAGE img){
	return imagewidth(img);
}

inline int imageheight(LPIMAGE img){
	return img->imageHeight;
}

//
// G I D X I N P U T
//
inline bool statkey(){
	return pInput->Statkey();
}

inline bool keydown(int key){
	return pInput->KeyDown(key);
}

inline bool keyhit(int key){
	return pInput->KeyHit(key);
}

// Wartet auf einen neuen Tastendruck. false: das Fenster wurde geschlossen
inline bool waitkey(){
	while(iswindow())
	{
		pInput->Statkey();
		if(pInput->AnyKeyHit())
			return true;
		Sleep(1);
	}
	return false;
}

inline bool statmouse(){
	return pInput->Statmouse();
}

inline int getmousex(){
	return pInput->GetMouseX();
}

inline int getmousey(){
	return pInput->GetMouseY();
}

inline bool mousedown(int button){
	return pInput->MouseDown(button);
}

//
// G I D X S O U N D
//
inline int loadsound(const wchar_t* filename, LPSND* lpsnd){
	return pSound->LoadSnd(filename,lpsnd);
}

inline void play(LPSND lpsnd, long pan, long vol, long loop){
	pSound->PlaySnd(lpsnd,pan,vol,loop);
}

inline void stop(LPSND lpsnd, bool reset){
	pSound->StopSnd(lpsnd,reset);
}

inline void balance(LPSND lpsnd, long pan){
	pSound->Balance(lpsnd,pan);
}

inline void frequency(LPSND lpsnd, long freq){
	pSound->Frequency(lpsnd,freq);
}

inline void freesound(LPSND lpsnd){
	pSound->FreeSound(lpsnd);
}

#endif//GIDX_H
