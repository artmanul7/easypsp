#pragma once

bool EasypspDrm_Wanted();
bool EasypspDrm_Open(int screen);
float EasypspDrm_DisplayMode(int *width, int *height);
void EasypspDrm_Close();

struct EasypspAuxSurface {
	void *pixels;
	int width, height, pitch, index;
};

enum class EasypspAuxFrameStatus { Ready, Pending, Unavailable };
bool EasypspDrm_GameOnBottom();
EasypspAuxFrameStatus EasypspDrm_AuxBegin(EasypspAuxSurface *surface);
void EasypspDrm_AuxSubmit(int index);
void EasypspDrm_AuxDark();
