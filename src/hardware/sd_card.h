#pragma once

void initSD();
void createDirectories();

bool isSDReady();
uint8_t getSDCardType();
uint64_t getSDCardSize();