#pragma once

#include <Arduino.h>

void scanWikiLibrary();
String sanitizeFilename(String text);
bool saveWikiToLibrary();
bool loadWikiFromLibrary(String path);
