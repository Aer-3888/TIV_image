# Stats

## Test set (106 pages, 742 rows)

| | Before grid fix | After grid fix |
|---|---|---|
| Icon accuracy | 80.86 % (600/742) | 100.00 % (742/742) |
| Size accuracy | 92.18 % (684/742) | 100.00 % (742/742) |
| Row accuracy (icon and size) | 80.32 % (596/742) | 100.00 % (742/742) |
| Mismatched rows | 146 | 0 |
| Pages with a wrong number of rows | 50 | 0 |

## Icon accuracy per class (test set)

| Icon | Before | After | Test rows |
|---|---|---|---|
| accident | 79.25 % | 100.00 % | 53 |
| bomb | 78.69 % | 100.00 % | 61 |
| car | 80.85 % | 100.00 % | 47 |
| casualty | 87.27 % | 100.00 % | 55 |
| electricity | 74.00 % | 100.00 % | 50 |
| fire | 72.92 % | 100.00 % | 48 |
| fire_brigade | 74.07 % | 100.00 % | 54 |
| flood | 75.44 % | 100.00 % | 57 |
| gas | 87.93 % | 100.00 % | 58 |
| injury | 85.71 % | 100.00 % | 49 |
| paramedics | 85.00 % | 100.00 % | 40 |
| person | 90.00 % | 100.00 % | 50 |
| police | 84.48 % | 100.00 % | 58 |
| road_block | 77.42 % | 100.00 % | 62 |

## Size confusion (test set, expected -> found)

| Expected | Found | Before | After |
|---|---|---|---|
| none | none | 245 | 245 |
| small | small | 85 | 101 |
| small | medium | 11 | 0 |
| small | large | 5 | 0 |
| medium | medium | 266 | 291 |
| medium | small | 10 | 0 |
| medium | large | 15 | 0 |
| large | large | 88 | 105 |
| large | medium | 13 | 0 |
| large | small | 4 | 0 |

## Full dataset (806 scans)

| | Before grid fix | After grid fix |
|---|---|---|
| Pages with rows | 805 | 769 |
| Rows | 6121 | 5383 |
| Pages with exactly 7 rows | 402 | 769 |
| Form pages with 8 to 12 rows | 367 | 0 |
| Text pages with rows | 36 | 0 |
| Pages without grid | 0 | 36 |
| Pages not processable | 1 | 1 |
| Drawings exported | | 26915 |

## Rows per page, full dataset

| Rows | Before | After |
|---|---|---|
| 1 | 35 | 0 |
| 2 | 1 | 0 |
| 7 | 402 | 769 |
| 8 | 176 | 0 |
| 9 | 93 | 0 |
| 10 | 64 | 0 |
| 11 | 23 | 0 |
| 12 | 11 | 0 |

## Rows per class, full dataset (after)

| Icon | Rows |
|---|---|
| accident | 385 |
| bomb | 384 |
| car | 385 |
| casualty | 385 |
| electricity | 385 |
| fire | 385 |
| fire_brigade | 383 |
| flood | 385 |
| gas | 385 |
| injury | 383 |
| paramedics | 384 |
| person | 385 |
| police | 385 |
| road_block | 384 |

## Rows per size, full dataset (after)

| Size | Rows |
|---|---|
| none | 490 |
| small | 977 |
| medium | 2938 |
| large | 978 |

## Match scores (after)

| Icon | Lowest | Median |
|---|---|---|
| accident | 0.617 | 0.661 |
| bomb | 0.498 | 0.638 |
| car | 0.461 | 0.613 |
| casualty | 0.659 | 0.739 |
| electricity | 0.773 | 0.877 |
| fire | 0.656 | 0.755 |
| fire_brigade | 0.650 | 0.742 |
| flood | 0.820 | 0.932 |
| gas | 0.837 | 0.893 |
| injury | 0.811 | 0.856 |
| paramedics | 0.855 | 0.896 |
| person | 0.769 | 0.835 |
| police | 0.854 | 0.906 |
| road_block | 0.794 | 0.852 |

| Size word score | Value |
|---|---|
| Lowest score of a real size word | 0.923 |
| Highest score on a row without word | 0.307 |
| Size threshold | 0.5 |
| Icon low-confidence threshold | 0.4 |

## Page id from the binary code (911 scans)

The 106 test scans are copies of dataset pages, so they are counted twice here.
On the 805 different pages that can be read, the final version gives 805/805 right ids.

| Version | Wrong ids |
|---|---|
| Original decoding | 367 |
| Ignore too small contours | 70 |
| Ignore too big contours | 1 |
| Remove the handwritten ink | 0 |

## Check without ground truth (`check_consistency`)

```bash
./label_pages <scans folder> --out <results folder>
./check_consistency <results folder>
```

### How a label is judged

| Verdict | Meaning |
|---|---|
| verified | Page 00 or 01: the printed labels are known, so this is a real accuracy |
| consistent | The writer has all the form pages, and the right number of rows for this icon and size |
| unchecked | No rule broken, but the writer is not complete, so we cannot conclude |
| suspect | Breaks a rule: wrong label on a fixed page, too many of an icon, no size, not 5 boxes, grid on a text page |

For the unchecked rows, the report lists the 20 with the smallest margin (score of the best icon minus
the second best), which are the least certain. None of our scans gives a wrong label, so we could not measure
how well the margin finds the errors.

### Results

| | Full dataset | Test set |
|---|---|---|
| Scans | 806 | 106 |
| Fixed page rows with the right label | 490/490 | 245/245 |
| Rows verified | 490 | 245 |
| Rows consistent | 4760 | 0 |
| Rows unchecked | 133 | 497 |
| Rows suspect | 0 | 0 |

The 133 unchecked rows are those of writer 013, whose page 01316 is not processable.
The test set has no complete writer, so only its fixed pages can be verified. The ground truth gives 742/742 on it.

### Does it find the errors?

One error added to the right labels, 300 random tries each:

| Error | Found |
|---|---|
| Wrong icon | 298/300 |
| Wrong size | 298/300 |
| Row lost | 300/300 |
| Box lost | 300/300 |
| Wrong bit in the page id | 300/300 |
| 4 wrong icons for the same writer | 300/300 |
| Two icons of the same size swapped for a writer | 24/300 |

The 4 missed icons and sizes are in writer 013 (incomplete). A swap keeps the numbers right, so it is only seen
on the fixed pages or with the ground truth.

With the grid detection from before the fix, 403 pages have wrong rows: all 403 are reported.
One more page is reported, 03310, which has the right labels but 6 boxes on a row.

### New data

Only the image is used: the page id comes from the binary code, never from the file name.
The form must keep the same design (crosses, binary code, icons, number of rows per icon).
To imitate new data, the 23 pages of writer 005 were changed (8 pages for 600 dpi):

| Change | Right rows | Reported |
|---|---|---|
| Random file names, with or without commas | 154/154 | nothing |
| `.jpg` files, strong jpeg compression | 154/154 | nothing |
| Grayscale | 154/154 | nothing |
| 100, 150, 200, 290 and 400 dpi | 154/154 each | nothing |
| 600 dpi | 56/56 | missing pages (only 8 given) |
| 200 dpi, upside down, `.tif` | 154/154 | nothing |
| Wider margins | 154/154 | nothing |
| Darker (x0.7) or lighter (x1.25) | 154/154 | nothing |
| Noise and 1 degree rotation | 154/154 | 3 rows with 4 or 6 boxes |
| Blur (sigma 2) | 147/154 | page 00501 not processable |
| 120 dpi with blur and strong noise | 147/154 | page 00501 not processable |
| 5 unusable files added (broken, empty, cut, tiny, photo) | 154/154 | the 5 files not processable |

### Choice of the thresholds

Lowest score accepted for a cross (`MIN_SCORE`) and for a size word (`SIZE_NONE_THRESHOLD`):

| Cross | Size word | Full dataset | Very noisy scans |
|---|---|---|---|
| 0.7 | 0.7 | 5383 rows | 0/154, all rejected |
| 0.5 | 0.7 | not tested | 7/154, sizes not read |
| 0.5 | 0.5 | same 5383 rows | 147/154 |

With 0.5, page 01316 and the 5 unusable files are still rejected.
