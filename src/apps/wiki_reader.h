#pragma once


void drawWikiMenu();
void handleWikiMenu();

void drawWikiSearch();
void handleWikiSearch();

void drawWikiResult();
void handleWikiResult();

void scanWikiLibrary();
void drawWikiLibrary();
void handleWikiLibrary();

void drawWikiLibraryView();
void handleWikiLibraryView();

bool wikipediaSearch(String query);
String urlEncode(String text);

bool saveWikiToLibrary();
bool loadWikiFromLibrary(String path);