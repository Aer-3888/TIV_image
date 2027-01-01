# Commands

All the commands are run from the root of the project.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8
```

## Test set (106 pages, with ground truth)

```bash
./build/label_pages dataset/BDD_test --out results/test
./build/evaluate_labels results/test/labels.csv
./build/check_consistency results/test
```

Expected: 742/742 rows, 245/245 on the fixed pages, 0 suspect.
The 497 unchecked rows are normal, no writer is complete in this set.

## Full dataset (806 scans, a few minutes)

```bash
./build/label_pages dataset/NicIcon/all-scans --out results/full
./build/check_consistency results/full
```

Expected: 490/490 on the fixed pages, 4760 consistent, 133 unchecked, 0 suspect.
The unchecked rows are those of writer 13, whose page 16 is cut and can't be read.

## New scans

```bash
./build/label_pages path/to/scans --out results/new
./build/check_consistency results/new
```

The images (png, jpg, tif or bmp) have to be directly in the folder, subfolders are not read.

## Options

| Command | Use |
|---|---|
| `./build/label_pages <scans> --out <folder> --export` | Also saves each drawing in `<folder>/<icon>/<size>/` |
| `./build/evaluate_labels <labels.csv> <truth.json>` | Compares with another ground truth |
| `./build/check_consistency <folder> > report.txt` | Keeps the report in a file |

## Result files

| File | Content |
|---|---|
| `labels.csv` | One line per row: page, row, icon, size, scores, number of boxes, scan |
| `no_grid.txt` | Pages of handwritten text, this is normal |
| `not_processable.txt` | Scans that could not be read |
| `low_confidence.txt` | Rows whose icon score is under 0.4 |

## Reading the report

| Verdict | Meaning |
|---|---|
| verified | Page 00 or 01, the label is known and it is the right one |
| consistent | The writer has all the pages and the right number of this icon and size |
| unchecked | The writer has missing pages, so we can't conclude |
| suspect | Something is wrong, the page and the reason are in the lists below |

"Most unsure rows" are not errors: they are the unchecked rows where a second icon was almost as good.
Rows are counted from 0.
