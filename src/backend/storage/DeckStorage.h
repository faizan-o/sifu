/* DeckStorage.h
 *
 * Reads and writes the deck files in decks/created and decks/study. The lists
 * are read from disk once and again after every change made through here.
 */
#pragma once

#include <string>
#include <vector>

#include "../../types/types.h"

// One .fractal file and what is in it.
struct StoredCourse {
    std::string path;
    TCourse course;
};

// Makes the folders and evaluator.fractal if needed. Call once at startup.
void PrepareDeckStorage();

// ---- decks/created ---------------------------------------------------------

// Newest edit first. Files that cannot be read are left out (and logged).
const std::vector<StoredCourse>& CreatedDecks();

// Writes a new empty deck called `name` and fills `path` with its file.
bool CreateDeck(const std::string& name, std::string& path, std::string& error);

// Copy of the deck in `path`, ready for the designer.
bool LoadDeck(const std::string& path, TDeck& deck, std::string& error);

// Writes the designer's copy back. The file is named after the deck, so `path`
// changes when the deck was renamed. An empty `path` makes a new file.
bool SaveDeck(std::string& path, TDeck& deck, std::string& error);

bool DeleteDeck(const std::string& path, std::string& error);

// Copies the deck's file to `destination`, and its images next to it.
bool ExportDeck(const std::string& path, const std::string& destination, std::string& error);

// ---- decks/study -----------------------------------------------------------

// Every imported course, sorted by title.
const std::vector<StoredCourse>& StudyCourses();

// nullptr when no imported course has that id. Valid until the next import.
const StoredCourse* FindStudyCourse(const std::string& courseId);

enum class ImportStatus {
    Imported,
    Updated,        // a course with the same id was there; its file was replaced
    AlreadyThere,   // the very same file was imported before
    SameIdAsOther,  // nothing imported yet: ask, then import again with a SameId
    Failed          // see ImportResult::error
};

// What to do when the id belongs to an imported course with another title, so
// that it can be a renamed version of it or a different course.
enum class SameId { Ask, Replace, KeepBoth };

struct ImportResult {
    ImportStatus status = ImportStatus::Failed;
    std::string courseId;
    std::string title;
    std::string otherTitle;     // SameIdAsOther: the course that has the id
    std::string error;
    int missingImages = 0;      // images of the course that could not be copied
};

// Checks that `sourcePath` is a course file and copies it into decks/study,
// with its images. A different course with the same id gets an id of its own, so
// it never replaces the other one or shares its progress.
ImportResult ImportCourse(const std::string& sourcePath, SameId sameId = SameId::Ask);

// ---- Small helpers for the screens -------------------------------------------

int CardCount(const TCourse& course);
int DeckCount(const TCourse& course);
int EstimateMinutes(const TCourse& course);    // rough study time, from the card types
