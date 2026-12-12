# Fractal Course File Format, version 1

One course is stored in **one plain-text file**: all its modules, decks and cards. Images stay as separate files next to it, and the course lists them with `#RegisterAsset`. To share a course, share the `.fractal` file together with its image folder.

The reader is implemented in `src/backend/parser/` (see section 8).

## Hierarchy

```
Course                 "Programming Fundamentals"
 └─ Module             "Variables"
     └─ Deck           "Introduction"        <- what the Lesson Designer edits
         └─ Card       "Definition"          <- explanation, MCQ, ordering, animation
```

---

## 1. Overall layout

```
Fractal 1

#Begin Course "Programming Fundamentals"
num_modules = 7
course_id = ...

#RegisterAsset "images/memory-box.png"
#RegisterAsset "images/if-flowchart.png"

    #Begin Module "Variables"
    num_decks = 20
    module_id = m1

        #Begin Deck "Introduction"
        num_cards = 5
        deck_id = d1

            #Begin Card "Definition"
            card_id = c1
            type = explanation
            image = images/memory-box.png
            ...
            #End Card

            ... 4 more cards ...

        #End Deck

        ... 19 more decks ...

    #End Module

    ... 6 more modules ...

#End Course
```

Indentation is shown only to make the nesting visible. The reader ignores leading spaces and tabs, so a file can be written with or without them.

## 2. Line rules

There are only five kinds of lines:

| Line | Example | Meaning |
|---|---|---|
| Header (line 1 only) | `Fractal 1` | Magic word + format version |
| Block start | `#Begin Deck "Introduction"` | Opens a block. The quoted text is its title. |
| Block end | `#End Deck` | Closes the most recently opened block |
| Asset | `#RegisterAsset "images/box.png"` | Registers an image file the course uses |
| Property | `num_cards = 5` | A key and value inside the current block |

Also:
- **Blank lines** are ignored.
- **Comments** start with `//` and are ignored. `#` is reserved for `#Begin`, `#End` and `#RegisterAsset`.

### Block start and end

```
#Begin <Kind> "<Title>"
#End <Kind>
```

- `<Kind>` is one of `Course`, `Module`, `Deck`, `Card`.
- The title is always in double quotes. Inside it, write `\"` for a quote and `\\` for a backslash: `#Begin Card "What does \"const\" mean?"`
- `#End` must name the same kind as the block it closes. If `#End Module` arrives while a Deck is still open, the file is broken and is rejected.
- **Every block must be closed.** That includes `#End Card`, since cards have properties of their own.
- Nothing may follow the title or the `#End <Kind>` on the same line.

### Properties

```
key = value
```

- The key is everything before the first `=`, and the value everything after it. Spaces around both are trimmed.
- Keys use lowercase letters, digits and underscores: `module_id`, `allow_retry`.
- No semicolon at the end of the line.
- A property belongs to the block it is written in. Write a block's properties **before its first child block**: a block's `num_*` count must come before its first child.
- Some keys can repeat (`option`, `item`). Every other key appears at most once per block. If it appears twice, the last one wins.

### Escaping in values

Values are always one line:

| Written | Means |
|---|---|
| `\n` | new line |
| `\\` | backslash |

`body = First line.\nSecond line.`

### Value types

| Type | Written as | Example |
|---|---|---|
| text | escaped string | `heading = What is a variable?` |
| integer | decimal digits | `num_cards = 5` |
| boolean | `true` / `false` | `shuffle = true` |
| enum | lowercase word | `type = mcq` |
| id | letter prefix + number | `m1`, `d14`, `c203` |
| timestamp | ISO 8601, UTC | `modified = 2026-12-07T10:30:00Z` |

Enums are stored as **words, not dropdown indexes**, so adding or reordering an option in the UI cannot change what old files mean.

### The `num_*` counts

Every container says how many children it has:

| Block | Count key | Counts |
|---|---|---|
| Course | `num_modules` | `#Begin Module` blocks directly inside it |
| Module | `num_decks` | `#Begin Deck` blocks directly inside it |
| Deck | `num_cards` | `#Begin Card` blocks directly inside it |

The counts do two jobs:
1. **Memory.** The loader knows the size before reading the children, so it can allocate the array once, e.g. `new Card[num_cards]`.
2. **Checking.** When the block's `#End` is reached, the number of children read must equal the count. If it doesn't, the file was damaged or cut off.

---

## 3. Blocks

### 3.1 Course (exactly one)

`#Begin Course "<course title>"`

| Key | Type | Required | Notes |
|---|---|---|---|
| `num_modules` | integer | yes | |
| `course_id` | text | yes | Random 16-character hex id, made once when the course is created and never changed. Saved progress is matched to the course through it. |
| `category` | text | no | "Computer Science" |
| `level` | text | no | "Beginner" |
| `author` | text | no | Teacher's display name |
| `description` | text | no | Shown on the course list |
| `created` | timestamp | no | |
| `modified` | timestamp | no | Updated on every save |
| `next_id` | integer | no | The next free number for new ids. If it's missing or too small, the reader works it out from the ids in the file. |

Children: Modules. `#RegisterAsset` lines go here too, conventionally right after the course properties.

### 3.2 Module

`#Begin Module "<module title>"`

| Key | Type | Required | Notes |
|---|---|---|---|
| `num_decks` | integer | yes | |
| `module_id` | id | yes | `m` + number |
| `description` | text | no | |

Children: Decks.

### 3.3 Deck

`#Begin Deck "<deck title>"`

| Key | Type | Required | Notes |
|---|---|---|---|
| `num_cards` | integer | yes | |
| `deck_id` | id | yes | `d` + number |
| `description` | text | no | |
| `icon` | text | no | A few characters shown on the course tile, e.g. `if` or `*p` |

Children: Cards, in the order learners see them.

### 3.4 Card

`#Begin Card "<card title>"`. The title is the name shown in the Lesson Designer's sidebar.

**Properties every card has:**

| Key | Type | Required | Default | Notes |
|---|---|---|---|---|
| `card_id` | id | yes | | `c` + number |
| `type` | enum | yes | | `explanation`, `mcq`, `ordering`, `animation` |
| `layout` | enum | no | `centered` | `centered`, `left`, `wide` |
| `background` | enum | no | `warm-white` | `warm-white`, `white`, `mint` |
| `show_number` | boolean | no | `true` | |
| `allow_navigation` | boolean | no | `true` | |

**Extra properties by type:**

**`explanation`**

| Key | Type | Notes |
|---|---|---|
| `heading` | text | |
| `body` | text | Multi-line using `\n`. With several lines, the first is shown as an introduction. A line starting with `Key idea:` and everything after it gets its own section. |
| `image` | text | Optional. A path registered with `#RegisterAsset`, written exactly the same way. |

**`mcq`** (multiple choice)

| Key | Type | Default | Notes |
|---|---|---|---|
| `question` | text | | |
| `image` | text | | Optional. A path registered with `#RegisterAsset`. |
| `option` | *repeatable* | | 2 to 6 lines, in display order (A, B, C ...) |
| `explanation` | text | | Shown after answering |
| `allow_multiple` | boolean | `false` | |
| `show_explanation` | boolean | `true` | |
| `shuffle` | boolean | `true` | Shuffle options for learners |

```
option = <correct or wrong> | <answer text>
option = correct | int stores whole numbers
```

The text is always last, so the reader splits only at the first `|`, and answer text can contain `|`.

**`ordering`** (drag-and-drop)

| Key | Type | Default | Notes |
|---|---|---|---|
| `heading` | text | | The exercise title |
| `instructions` | text | | |
| `item` | *repeatable* | | 2 to 10 lines, written in the **correct** order |
| `allow_retry` | boolean | `true` | |

```
item = Declare the variable
```

**`animation`**

| Key | Type | Notes |
|---|---|---|
| `heading` | text | |
| `body` | text | What the animation shows |
| `preset` | text | Reserved for when animations are built. Ignored for now. |

### 3.5 `#RegisterAsset "<path>"`

```
#RegisterAsset "images/memory-box.png"
```

A one-line directive with no `#End`. It must be inside the Course block, and can appear anywhere in it. Every image a card uses is listed once.

- **Relative paths** (the normal case) are resolved against the folder the `.fractal` file is in. A course and its `images/` folder can then be moved or shared together.
- **Absolute paths** are used as they are, but the course stops working on another computer, so avoid them.
- A card's `image =` value must match a registered path **exactly**.
- One file in, one list out: the loader knows every image before it shows any card, so it can load or check them all up front.

---

## 4. Rules for reading

1. **Line 1 must be `Fractal <version>`.** If it isn't, this is not a Fractal file. If the version is newer than the app supports, refuse to load and say the file needs a newer Fractal.
2. **Syntax is checked first.** Every malformed line (bad directive, missing quotes, text after `#End`, a line with no `=`) is reported at once, with its line number, before the structure is checked.
3. **Keep a stack of open blocks.** `#Begin` pushes and `#End` pops. Every `#End` must match the top of the stack, and the stack must be empty at the end of the file.
4. **Only allowed nesting:** Course › Module › Deck › Card. `#RegisterAsset` only inside the Course.
5. **Unknown property keys are skipped.** Newer 1.x versions can add fields without breaking older apps.
6. **Unknown card `type`.** Skip that card and warn. It still counts toward its deck's `num_cards`, since the block is in the file.
7. **Missing optional key.** Use the default from the tables.
8. **Invalid value** (e.g. `shuffle = maybe`). Use the default and warn. One bad value doesn't fail the whole file.
9. **Hard errors**, where the file is rejected with a message naming the line number:
   - a missing or bad header, or a newer format version
   - a block not closed, closed with the wrong kind, or nested in the wrong place
   - a required key missing (`course_id`, `num_*`, `*_id`, `type`)
   - a `num_*` count missing before the first child, or not matching the children read
   - an id in the wrong form (`module_id = d1`) or used twice
10. **Warnings**, where the file still loads:
    - an invalid value (default used)
    - an unknown card type (card skipped)
    - an option line without `correct |` / `wrong |`
    - fewer than 2 options or items
    - an asset registered twice
    - an asset file that doesn't exist
11. **Fix-ups after loading:**
    - an `mcq` with `allow_multiple = false` and no correct option marks the first option correct. With several correct options, only the first is kept.
    - an `image` that isn't registered with `#RegisterAsset` is removed from the card, with a warning
    - if `next_id` is not larger than every id number in the file, it is raised

## 5. Rules for writing

- Write the header, then the course properties, then the `#RegisterAsset` lines, then the modules. Write properties in the order listed in this document. The same course always produces the same file, so git diffs stay small.
- Write every block's `num_*` from its real number of children at save time.
- Indent each level with 4 spaces, to make the file easy to read by hand.
- **Save safely:** write to `name.fractal.tmp` first, then replace the old file. A crash halfway through saving never destroys the last good copy.
- Update `modified` on every save. Never change `course_id`, `created` or any existing `*_id`.
- Only register images that some card still uses. Write paths relative to the course file.

## 6. What does **not** go in the course file

**Student progress and scores.** The course file is the teacher's and gets shared. Each student's answers go in a separate progress file, keyed by `course_id` and `card_id`. Because ids never change, progress still lines up after the teacher edits and re-shares the course.

---

## 7. Complete example

`courses/programming.fractal`, with its image at `courses/images/memory-box.png`:

```
Fractal 1
// Exported by Fractal Design Mode

#Begin Course "Programming Fundamentals"
num_modules = 2
course_id = 7f3a9c2e41b85d06
category = Computer Science
level = Beginner
author = Ms. Ayesha
created = 2026-12-02T00:45:00Z
modified = 2026-12-07T10:30:00Z
next_id = 9

#RegisterAsset "images/memory-box.png"

    #Begin Module "Variables"
    num_decks = 1
    module_id = m1

        #Begin Deck "Introduction"
        num_cards = 3
        deck_id = d2

            #Begin Card "Definition"
            card_id = c3
            type = explanation
            heading = What is a variable?
            body = A variable is a named box in memory that holds a value.\nThe value can change while the program runs.
            image = images/memory-box.png
            #End Card

            #Begin Card "Pick the type"
            card_id = c4
            type = mcq
            question = Which type should store a person's age?
            option = correct | int
            option = wrong | float
            option = wrong | char
            option = wrong | bool
            explanation = Age is a whole number, so int is the natural choice.
            allow_multiple = false
            shuffle = true
            #End Card

            #Begin Card "Using a variable"
            card_id = c5
            type = ordering
            heading = How do you use a variable?
            instructions = Put the steps in the order they happen in a program.
            item = Declare the variable
            item = Assign it a value
            item = Use the value in an expression
            item = Print the result
            allow_retry = true
            #End Card

        #End Deck

    #End Module

    #Begin Module "Control Flow"
    num_decks = 1
    module_id = m6

        #Begin Deck "If statements"
        num_cards = 1
        deck_id = d7

            #Begin Card "Branching"
            card_id = c8
            type = explanation
            heading = Making decisions
            body = An if statement runs code only when its condition is true.
            #End Card

        #End Deck

    #End Module

#End Course
```

## 8. Implementation

The reader lives in `src/backend/parser/` and works in two stages:

```
text --TokenizeCourse--> tokens --InterpretCourse--> TCourse
```

| File | Job |
|---|---|
| `CourseTokenizer.h/.cpp` | Turns each meaningful line into a token: `Header`, `Begin`, `End`, `RegisterAsset` or `Property`. Checks only the shape of each line, and reports every syntax error at once. |
| `CourseInterpreter.h/.cpp` | Walks the tokens with a stack of open blocks and builds the `TCourse`. Checks nesting, counts, ids and values, and applies the fix-ups in section 4. |
| `CourseParser.h/.cpp` | Public entry points. `LoadCourseFile(path)` reads a file from disk. `ParseCourseText(text, baseDir)` parses text already in memory. `FormatParseMessage(msg)` formats a message as "line 12: ...". |

The result is a `CourseParseResult` holding `ok`, the `course`, and the `errors` and `warnings`, each with a line number.

How blocks map to `src/types/types.h`:

| File | Struct |
|---|---|
| Course | `TCourse` (title, `id`, metadata, `nextId`, `modules`, `assets`) |
| Module | `TModule` (`id`, `title`, `description`, `decks`) |
| Deck | `TDeck`, another name for `TLesson`, which the Lesson Designer edits. `name` is the deck title, and `id` the `deck_id`. |
| Card | `TCard`. `title` is the quoted Card title, and `id` the number in `c<n>`. |
| `option` / `item` | `TCard::options` / `TCard::items`. Their ids are not saved in the file. The loader numbers them from `OptionIdBase` (1000000) up, so loading never moves `next_id`. |
| `layout`, `background` | `TCard::layout`, `TCard::background`, stored as the index of the matching designer dropdown entry |
| `#RegisterAsset` | `TAsset`. `path` is the path as written, which cards refer to. `resolvedPath` is the path to open. |

### Where files are kept

Next to `Sifu.exe`. Missing folders and `evaluator.fractal` are created when the program starts.

| Path | Holds |
|---|---|
| `decks/profile.fractal` | The student's name, description and weekly goal. Without a name the app shows the onboarding and asks for one. With a name it opens on the dashboard. |
| `decks/created/` | One course file per deck made in the Lesson Designer, named after the deck |
| `decks/study/` | Imported course files. Copied unchanged, except for the id when another course already has it (see below). |
| `decks/study/evaluator.fractal` | The `course_id` of every course being taken, last opened at the bottom |
| `decks/study/progress.fractal` | What the student did: finished cards, first answers, scores and study time per day |
| `decks/study/<name>/` | An imported course that uses images: its file, and its images next to it |

```
Fractal 1
// Courses currently being taken, last opened at the bottom.

#Begin Evaluator "Courses in progress"
course_id = 5b0e7c9a2f41d863
#End Evaluator
```

**Courses with the same `course_id`.** Ids are random, but a copied file or an id typed by hand can give two courses the same one. Importing a course whose id is already there:

| `created` | Title | Result |
|---|---|---|
| Different | Any | A different course. It gets its own id in the imported copy, and both are kept. |
| The same, or missing | The same | A new version. It replaces the old file, and progress is kept. |
| The same, or missing | Different | The student is asked: replace or keep both |

The new id is worked out from the old id, `created` and the title, so a later version of the same course is still recognised. Saving a deck in the designer also gives it a new id when another deck in `decks/created/` has the same one.

| Code | Job |
|---|---|
| `src/backend/writer/CourseWriter` | Turns a `TCourse` back into text. Writes `<file>.tmp` first, then replaces the file. |
| `src/backend/storage/DeckFolders` | Finds and creates the folders |
| `src/backend/storage/DeckStorage` | Create, save, delete, export and import |
| `src/backend/storage/Evaluator` | Reads and changes `evaluator.fractal`. Only `course_id` lines are touched. |
| `src/backend/storage/Profile` | Reads and writes `profile.fractal` |
| `src/backend/storage/Progress` | Reads and writes `progress.fractal`. `LessonScore()` is the only place a score is worked out. |
