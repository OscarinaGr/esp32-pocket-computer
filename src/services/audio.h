
#pragma once


#include "AudioTools/Communication/A2DPStream.h"

bool initAudio();

bool audioPlay(
    const char* path
);

void audioStop();

void audioUpdate();

A2DPStream& getBluetoothOutput();