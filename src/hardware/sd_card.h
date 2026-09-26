#pragma once

#include <Arduino.h>
#include <SD.h>

void initSD();
void initSDMinimal();
void createDirectories();

bool isSDReady();
uint8_t getSDCardType();
uint64_t getSDCardSize();

bool sdFileExists(const char* path);
bool sdReadText(const char* path, String& output);
bool sdWriteText(const char* path, const String& text);
bool sdAppendLine(const char* path, const String& text);

bool sdListDirectory(
    const char* path,
    String* names,
    bool* isDirectory,
    int maxEntries,
    int& count
);

File sdOpenFile(const char* path);