# Book Designer

A Windows desktop app for building books for Kindle — ordered page images
and Markdown text pages, a generated title page and contents list, mirrored
running heads, and PDF export.

Forked from Climate Explorer. It keeps only the book-building slice:
Image and Markdown pages, title page, contents, running heads, margins
and gutter, and PDF export. No climate data, no queries, no plots, no maps.

## What it does

- Pages in order: full-page **image** pages, or **Markdown** text pages
  (an introduction or a note, without having to manufacture an image).
- A title page built from Title, Subtitle, Publisher, ISBN, Copyright
  and Description.
- A generated contents list, from the pages flagged for contents. The
  list re-flows onto a second page when it spills — the page count and
  the contents numbers follow the shift.
- Running heads that mirror on odd and even pages and change only at a
  newly flagged page.
- Export at 400 dpi, 8.5 × 11 in, top/bottom margins 0.5 in, inside
  0.6 in, outside 0.4 in, gutter 0.2 in (the settings the Busch book
  was built with).
- Two document formats: **.BDx** — XML, images by reference from an
  Images folder beside it; **.BD** — a zip holding the same XML with the
  images embedded at full resolution, the whole book in one file.

## Building

- Visual Studio, MFC, C++. Open `BookDesigner.sln` and build.
- The solution has two projects: `BookDesigner` and the `Common`
  static library beside it. **Both folders must be in the repository**
  — the solution references `Common\Common.vcxproj` by relative path,
  and the build fails without it.

## Test

The first test book is the Wilhelm Busch translation: 284 pages in the
document file, a 285-page PDF out (the contents list takes the extra
page), comics ending p. 278, autobiography pp. 279–285.

Markdown test files (headings, lists, tables, UTF-8 and UTF-16 LE,
inline formatting) are exercised the same way: add each as an MD page,
export, and check the PDF page by page.

## Known limitations (December 2026)

- **Markdown line spacing:** within a block, wrapped lines are set too
  close and partially overprint. Single lines are fine; only the
  line-to-line advance within a block is short.
- **Markdown overflow:** a long MD page does not yet flow onto
  additional physical pages. Planned: one logical page expands at
  generation time into as many physical pages as the text needs, the
  way the contents list already expands; the contents entry points at
  the first physical page and continuation pages stay untitled so the
  running head carries forward.

## Status

Working name only — "Book Designer" is not yet a settled name.
Version 1.0.0.1.
