// #include <Arduino.h>

// #include "services/audio.h"
// #include "hardware/sd_card.h"

// #include "esp_heap_caps.h"

// // ============================================================
// // HEAP DEBUG
// // ============================================================

// void printHeap(const char* label) {

//     Serial.println();
//     Serial.print("[HEAP] ");
//     Serial.println(label);

//     Serial.printf(
//         "  free heap      = %u\n",
//         ESP.getFreeHeap()
//     );

//     Serial.printf(
//         "  min free heap   = %u\n",
//         ESP.getMinFreeHeap()
//     );

//     Serial.printf(
//         "  max alloc heap  = %u\n",
//         ESP.getMaxAllocHeap()
//     );

//     Serial.printf(
//         "  internal 8-bit  = %u\n",
//         heap_caps_get_free_size(
//             MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT
//         )
//     );

//     Serial.printf(
//         "  internal largest = %u\n",
//         heap_caps_get_largest_free_block(
//             MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT
//         )
//     );

//     Serial.printf(
//         "  SPIRAM          = %u\n",
//         heap_caps_get_free_size(MALLOC_CAP_SPIRAM)
//     );

//     Serial.println();
// }


// // ============================================================
// // SETUP
// // ============================================================

// void setup() {

//     Serial.begin(115200);
//     delay(1000);

//     Serial.println();
//     Serial.println("==============================");
//     Serial.println("      AUDIO SERVICE TEST");
//     Serial.println("==============================");

//     printHeap("startup");

//     // ========================================================
//     // SD
//     // ========================================================

//     Serial.println("TEST: calling initSD()");

//     printHeap("before initSD");

//     initSD();

//     printHeap("after initSD");

//     if (!isSDReady()) {
//         Serial.println("TEST: SD FAILED");
//         return;
//     }

//     Serial.println("TEST: SD READY");


//     // ========================================================
//     // BLUETOOTH / AUDIO
//     // ========================================================

//     Serial.println("TEST: calling initAudio()");

//     printHeap("before initAudio");

//     if (!initAudio()) {
//         Serial.println("TEST: AUDIO FAILED");
//         printHeap("after failed initAudio");
//         return;
//     }

//     printHeap("after initAudio");

//     Serial.println("TEST: BLUETOOTH READY");


//     // ========================================================
//     // BEFORE PLAYBACK
//     // ========================================================

//     Serial.println("TEST: calling audioPlay()");

//     printHeap("before audioPlay");


//     // ========================================================
//     // PLAYBACK
//     // ========================================================

//     if (!audioPlay("/music/test.mp3")) {

//         Serial.println("TEST: PLAY FAILED");

//         printHeap("after failed audioPlay");

//         return;
//     }

//     printHeap("after audioPlay");

//     Serial.println("TEST: PLAYBACK STARTED");
// }


// // ============================================================
// // LOOP
// // ============================================================

// void loop() {

//     audioUpdate();

//     // Don't print every loop — that would spam Serial.
//     delay(1);
// }