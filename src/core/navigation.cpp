#include "navigation.h"
#include "app_state.h"

// ============================================================
// REUSABLE PAGE / SCROLL HELPERS
// ============================================================

int changePage(
  int currentPage,
  int pageCount,
  int direction
) {

  currentPage += direction;

  if (currentPage < 0)
    currentPage = pageCount - 1;

  if (currentPage >= pageCount)
    currentPage = 0;

  return currentPage;
}


int changeScroll(
  int currentScroll,
  int maxScroll,
  int direction
) {

  currentScroll += direction;

  if (currentScroll < 0)
    currentScroll = 0;

  if (currentScroll > maxScroll)
    currentScroll = maxScroll;

  return currentScroll;
}

// ============================================================
// RETURN HOME
// ============================================================

void returnHome() {

  currentApp =
    APP_HOME;

  // menuIndex = 0;

  // currentDirectory =
  //   "/";

  // fileIndex = 0;

  // openedFile = "";

  // resetWikiReader();
}