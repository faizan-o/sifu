/* MyDecksConstants.h */
#pragma once

#include <string>

using std::string;

// Texts and layout numbers for the app shell (sidebar + top bar) and the "My lesson" screen.
// "Design pixels" means: the size at the base window (1100 x 800).
// At run time every one of them is multiplied by TextScale(), so the layout grows and shrinks with the window.
// ("\xC2\xB7" is the middle dot character, "\xE2\x86\x93" is a down arrow.)
namespace Constants {

    // ---- Sidebar -------------------------------------------------------
    inline const string LogoText = "LumenLearn";
    inline const string LogoTagLine = "Learn. Create. Explore.";
    inline const string LogoShort = "L";

    inline const string NavMyDecks = "My lesson";
    inline const string NavDesign = "Design mode";
    inline const string NavStudy = "Study mode";

    inline const string UserName = "Maya Chen";
    inline const string UserInfo = "Student \xC2\xB7 Physics";
    inline const string UserInitials = "MC";

    inline constexpr float SidebarWidth = 172.0f;               // design pixels
    inline constexpr float SidebarCompactWidth = 64.0f;         // design pixels (icons only)
    inline constexpr float SidebarCompactBreakpoint = 1000.0f;  // real window width in pixels: narrower -> icons only

    // ---- Top bar -------------------------------------------------------
    inline const string NewDeckLabel = "+ New deck";
    inline constexpr float TopBarHeight = 60.0f;

    // ---- My decks page ---------------------------------------------------
    inline const string MyDecksTitle = "My lesson";
    inline const string MyDecksSubtitle = "Your ideas, organized. Create, edit, and share your lessons.";
    inline const string ImportDeckLabel = "\xE2\x86\x93 Import deck";
    inline const string CreateDeckLabel = "+ Create deck";

    inline constexpr int   TotalDeckCount = 24;     // "6 of 24 decks" (placeholder until there is real storage)
    inline constexpr int   PageCount = 4;

    inline constexpr float BodyPaddingX = 30.0f;
    inline constexpr float DecksHeaderHeight = 100.0f;
    inline constexpr float DecksFooterHeight = 92.0f;

    inline constexpr float DeckCardHeight = 214.0f;
    inline constexpr float DeckCardMinWidth = 260.0f;   // fewer columns are used when cards would get narrower
    inline constexpr int   DeckGridMaxColumns = 4;
    inline constexpr float DeckGridGap = 17.0f;

    // ---- Empty library (shown instead of the deck grid when there are no decks) -------
    inline const string EmptyLibraryImage = "assets/images/primary.png";
    inline const string EmptyLibraryTitle = "Your next big idea starts here.";
    inline const string EmptyLibrarySubtitle = "Create your first deck, or import a lesson someone shared with you.";
    inline const string EmptyLibraryCreate = "+ Create your first deck";
    inline const string EmptyLibraryImport = "\xE2\x86\x93 Import a deck";
    inline const string EmptyLibraryNote = "A place for every lesson you haven't imagined yet.";
    inline constexpr float EmptyLibraryHeight = 450.0f;      // design pixels
    inline constexpr float EmptyLibraryBottomGap = 40.0f;    // empty space under the card
}
