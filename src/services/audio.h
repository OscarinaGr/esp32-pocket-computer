#pragma once

#include "AudioTools/Communication/A2DPStream.h"

bool initAudio();
bool isAudioReady();

A2DPStream& getBluetoothOutput();

bool audioPlay(const char* path);
void audioUpdate();
void audioStop();