#pragma once

#include <SPI.h>

SPIClass sdSPI(VSPI);

void initSD();
void createDirectories();