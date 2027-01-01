# Stats ideas

## Idea 1: stats without ground truth, using the writer id from the binary code

### Page id
The binary code gives the page id on 5 digits: `wwwkk`.
- `www` = id / 100: writer
- `kk` = id % 100: page of the writer (00 to 22)

Example: 02123 is writer 021, page 23.

### Fixed numbers of the dataset
| Per writer | Value |
|---|---|
| Scans | 23 (pages 00 to 22) |
| Text pages (no grid) | 1 (page 22) |
| Form pages | 22 (pages 00 to 21) |
| Rows per form page | 7 |
| Boxes per row | 5 |
| Rows | 154 |
| Each icon | 11 times: 1 none, 2 small, 6 medium, 2 large |

Pages 00 and 01 have the same layout for every writer.

### Known exceptions
- Writer 021 has 24 scans: page 23 is a second text page.
- Writer 013 has 21 form pages: page 01316 is not processable (missing cross).

### Pipeline for the stat
1. For each image: straighten, read the page id from the binary code, detect rows and boxes, label each row.
2. Group the pages by writer (`id / 100`).
3. For each writer, compare with the fixed numbers:
   - pages 00 to 21 present once each, no duplicate id
   - no grid on pages 22 and 23, a grid on the others
   - 7 rows per form page, 5 boxes per row
   - each icon 11 times with 1 none, 2 small, 6 medium, 2 large
   - pages 00 and 01 equal to their fixed layout
4. Report the writers, pages and rows that do not match.

### Limits
- Needs complete writers. With partial writers, only the per-page checks and the maximums (no icon above 11, no size above its count) apply.
- Two errors that swap each other in the same writer are not seen.
- Only valid for forms with this design.

### To do
- [x] Write `check_consistency` (reads `labels.csv`, prints the checks above)
- [x] Add the number of boxes per row to `labels.csv`
- [x] Fix the page id stat: the test set is a copy of 106 dataset pages, so the result is 805/805 unique pages, not 911/911

## Idea 2: fixed pages and completeness, using the page number from the binary code

### Fixed pages
Pages 00 and 01 are printed the same for every writer (all 35 checked on the images: similarity 0.76 to 1.0 with writer 000, against about 0.4 for page 02).

| Row | Page 00 | Page 01 |
|---|---|---|
| 0 | accident | gas |
| 1 | bomb | injury |
| 2 | car | paramedics |
| 3 | casualty | person |
| 4 | electricity | police |
| 5 | fire | road_block |
| 6 | fire_brigade | flood |

All rows have size none. Page 22 (and 23 for writer 021) is a text page. Pages 02 to 21 are shuffled per writer.

### Per page checks (page number = id % 100)
| Page | Expected |
|---|---|
| 00, 01 | the 7 fixed labels, in order |
| 02 to 21 | a grid, 7 rows, 5 boxes per row |
| 22, 23 | no grid |

A mismatch means a wrong id or a wrong detection or label. Works on a single image.

### Completeness
1. Every image is in exactly one list: labelled, no grid, not processable. The three must add up to the number of images.
2. Per writer (id / 100), the page numbers must be exactly 00 to 22: a gap is a failed page, a duplicate is a misread id.
3. A page that cannot be straightened has no id: the gap in its writer tells which page it is (e.g. 01316).

### Limits
- Only pages 00 and 01 have their labels fully checked; pages 02 to 21 rely on Idea 1.
- The fixed layout is measured on this dataset, not documented: compare pages 00 and 01 of a new batch with ours before using it.

### To do
- [x] Add the per page checks and the completeness check to `check_consistency`
- [x] Write the pages without grid to their own list in `label_pages`
