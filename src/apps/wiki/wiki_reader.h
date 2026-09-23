#pragma once


#include <Arduino.h>


extern String wikiTitle;
extern String wikiSummary;
extern String wikiURL;

extern String wikiQuery;
extern String wikiResult;

extern bool wikiCapsOn;

const int WIKI_LIBRARY_MAX = 20;

extern String wikiLibraryNames[WIKI_LIBRARY_MAX];
extern String wikiLibraryPaths[WIKI_LIBRARY_MAX];

extern int wikiLibraryCount;
extern int wikiLibraryIndex;

extern String wikiOpenedLibraryPath;

void handleWikiLibrary();
void handleWikiSearch();

void handleWikiReader();