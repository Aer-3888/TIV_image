// Checks the labels found by label_pages when there is no ground truth.
// Every writer fills the same form, with the same number of each icon,
// so a label that doesn't fit the form shows an error.
//
// Usage: ./check_consistency [results folder]
//   default: output

#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

const int TEXT_PAGE = 22;       //pages 00 to 21 have a grid, 22 is handwritten text
const int LAST_PAGE = 23;       //writer 021 has a second text page
const int ROWS_PER_PAGE = 7;
const int BOXES_PER_ROW = 5;
const size_t MAX_ROWS_TO_REVIEW = 20;

//pages 00 and 01 are the same for all the writers, so their labels are known
const std::vector<std::vector<std::string>> FIXED_PAGES = {
    {"accident", "bomb", "car", "casualty", "electricity", "fire", "fire_brigade"},
    {"gas", "injury", "paramedics", "person", "police", "road_block", "flood"}
};

//each writer has 11 rows of each icon, split like this
const std::map<std::string, int> ROWS_PER_SIZE = {{"none", 1}, {"small", 2}, {"medium", 6}, {"large", 2}};
//counting only the 11 rows of an icon, without the size, finds 24 wrong sizes out of 300 instead of 298

struct Row {
    std::string icon;
    std::string size;
    double margin;   //score of the best icon minus the second best
    int boxes;
    std::string verdict = "unchecked";   //then verified, consistent or suspect
};

struct Page {
    std::string id;
    std::string scan;
    std::vector<Row> rows;   //empty for a text page

    int writer() const { return std::stoi(id) / 100; }   //02123 is page 23 of writer 021
    int number() const { return std::stoi(id) % 100; }
};

struct Report {
    std::vector<std::string> pageProblems;
    std::vector<std::string> countProblems;
    std::vector<std::string> incompleteWriters;
    int missingPages = 0;
    int fixedRows = 0;
    int fixedRowsCorrect = 0;
};

std::vector<std::string> readLines(const std::string& path)
{
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Could not read " + path);
    }
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(file, line)) {
        lines.push_back(line);
    }
    return lines;
}

//the scan name is the last column and can contain commas, so the line is only cut at the first ones
std::vector<std::string> splitLine(std::string line, size_t columns)
{
    std::vector<std::string> fields;
    while (fields.size() < columns - 1) {
        const size_t comma = line.find(',');
        if (comma == std::string::npos) {
            throw std::runtime_error("Missing column in: " + line);
        }
        fields.push_back(line.substr(0, comma));
        line = line.substr(comma + 1);
    }
    fields.push_back(line);
    return fields;
}

std::vector<Page> readPages(const std::string& dir)
{
    //sorted by scan name, because two scans can get the same id when one is misread
    std::map<std::string, Page> pagesByScan;

    const std::vector<std::string> labels = readLines(dir + "/labels.csv");
    for (size_t i = 1; i < labels.size(); ++i) {   //line 0 is the header
        const std::vector<std::string> f = splitLine(labels[i], 9);
        Page& page = pagesByScan[f[8]];
        page.id = f[0];
        page.scan = f[8];
        page.rows.push_back({f[2], f[3], std::stod(f[6]), std::stoi(f[7])});
    }
    for (const std::string& line : readLines(dir + "/no_grid.txt")) {
        const std::vector<std::string> f = splitLine(line, 2);
        pagesByScan[f[1]] = {f[0], f[1], {}};
    }

    std::vector<Page> pages;
    for (const auto& [scan, page] : pagesByScan) {
        pages.push_back(page);
    }
    return pages;
}

//number of rows and boxes, and labels of the two fixed pages
void checkPage(Page& page, Report& report)
{
    const std::string name = "page " + page.id + " (" + page.scan + ")";
    const int number = page.number();

    if (number > LAST_PAGE) {
        report.pageProblems.push_back(name + ": page number does not exist, wrong page id");
    }
    if (number >= TEXT_PAGE) {
        if (!page.rows.empty()) {
            report.pageProblems.push_back(name + ": grid on a text page, wrong page id or false boxes");
        }
        for (Row& row : page.rows) {
            row.verdict = "suspect";
        }
        return;
    }
    if (page.rows.size() != ROWS_PER_PAGE) {
        report.pageProblems.push_back(name + ": " + std::to_string(page.rows.size()) + " rows instead of 7");
    }

    for (size_t i = 0; i < page.rows.size(); ++i) {
        Row& row = page.rows[i];
        const std::string rowName = name + " row " + std::to_string(i) + ": ";

        if (number < 2) {
            std::string expected = "no row";
            if (i < ROWS_PER_PAGE) {
                expected = FIXED_PAGES[number][i] + "/none";
            }
            const std::string found = row.icon + "/" + row.size;
            report.fixedRows++;
            if (found == expected) {
                report.fixedRowsCorrect++;
                row.verdict = "verified";
            } else {
                row.verdict = "suspect";
                report.pageProblems.push_back(rowName + "expected " + expected + ", got " + found);
            }
        } else if (row.size == "none") {   //only the fixed pages have no size word
            row.verdict = "suspect";
            report.pageProblems.push_back(rowName + "no size word found");
        }

        //the label can still be right, but a drawing is lost or cut in two
        if (row.boxes != BOXES_PER_ROW) {
            row.verdict = "suspect";
            report.pageProblems.push_back(rowName + std::to_string(row.boxes) + " boxes instead of 5");
        }
    }
}

//true if the writer has all the form pages, once each and with 7 rows
bool hasAllPages(int writer, const std::vector<Page>& pages, Report& report)
{
    const std::string name = "writer " + std::to_string(writer);
    bool complete = true;
    std::map<int, int> scansPerPage;
    for (const Page& page : pages) {
        if (page.writer() == writer) {
            scansPerPage[page.number()]++;
            if (page.number() < TEXT_PAGE && page.rows.size() != ROWS_PER_PAGE) {
                complete = false;
            }
        }
    }

    std::string missing;
    for (int number = 0; number <= TEXT_PAGE; ++number) {
        if (scansPerPage.count(number) == 0) {
            missing += " " + std::to_string(number);
            report.missingPages++;
            if (number < TEXT_PAGE) {   //the text page has no icon, so the counts stay right without it
                complete = false;
            }
        }
    }
    if (!missing.empty()) {
        report.incompleteWriters.push_back(name + ": missing pages" + missing);
    }

    for (const auto& [number, scans] : scansPerPage) {
        if (scans > 1) {
            complete = false;
            report.pageProblems.push_back(name + ": page " + std::to_string(number) + " found " + std::to_string(scans)
                                          + " times, wrong page id or page scanned twice");
        }
    }
    return complete;
}

//compares the rows of one icon and size with the number that each writer has
void checkCount(int writer, const std::string& icon, const std::string& size, int expected, bool complete,
                std::vector<Page>& pages, Report& report)
{
    std::vector<Row*> rows;
    std::string places;
    for (Page& page : pages) {
        if (page.writer() != writer || page.number() >= TEXT_PAGE) {
            continue;
        }
        for (size_t i = 0; i < page.rows.size(); ++i) {
            if (page.rows[i].icon == icon && page.rows[i].size == size) {
                rows.push_back(&page.rows[i]);
                places += " " + page.id + ":" + std::to_string(i);
            }
        }
    }

    const int found = static_cast<int>(rows.size());
    const std::string problem = "writer " + std::to_string(writer) + ": " + icon + "/" + size + " found "
                                + std::to_string(found) + " times instead of " + std::to_string(expected);
    std::string verdict = "unchecked";
    if (found > expected) {   //an error even when pages are missing
        verdict = "suspect";
        report.countProblems.push_back(problem + ", wrong one among" + places);
    } else if (complete && found < expected) {
        report.countProblems.push_back(problem);
    } else if (complete) {
        verdict = "consistent";
    }

    for (Row* row : rows) {
        if (row->verdict == "unchecked") {   //the checks of the page are more precise
            row->verdict = verdict;
        }
    }
}

Report check(std::vector<Page>& pages)
{
    Report report;
    std::set<int> writers;
    for (Page& page : pages) {
        checkPage(page, report);
        writers.insert(page.writer());
    }
    for (const int writer : writers) {
        const bool complete = hasAllPages(writer, pages, report);
        for (const auto& icons : FIXED_PAGES) {   //the two fixed pages hold the 14 icons
            for (const std::string& icon : icons) {
                for (const auto& [size, expected] : ROWS_PER_SIZE) {
                    checkCount(writer, icon, size, expected, complete, pages, report);
                }
            }
        }
    }
    return report;
}

void printList(const std::string& title, const std::vector<std::string>& items)
{
    std::cout << "\n" << title << ": " << items.size() << "\n";
    for (const std::string& item : items) {
        std::cout << "  " << item << "\n";
    }
}

void printReport(const Report& report, const std::vector<Page>& pages, size_t notProcessable)
{
    std::map<std::string, int> rowsPerVerdict;
    std::vector<std::pair<double, std::string>> unchecked;
    int withGrid = 0;
    int withoutGrid = 0;
    for (const Page& page : pages) {
        if (page.rows.empty()) {
            withoutGrid++;
        } else {
            withGrid++;
        }
        for (size_t i = 0; i < page.rows.size(); ++i) {
            const Row& row = page.rows[i];
            rowsPerVerdict[row.verdict]++;
            if (row.verdict == "unchecked") {
                unchecked.push_back({row.margin, "page " + page.id + " (" + page.scan + ") row " + std::to_string(i) + ": "
                                                 + row.icon + "/" + row.size + ", margin " + std::to_string(row.margin)});
            }
        }
    }

    std::cout << "Scans: " << withGrid + withoutGrid + notProcessable << " (" << withGrid << " with a grid, "
              << withoutGrid << " without grid, " << notProcessable << " not processable)\n"
              << "Missing pages: " << report.missingPages << "\n"
              << "Fixed pages, rows with the right label: " << report.fixedRowsCorrect << "/" << report.fixedRows << "\n\n"
              << "Rows verified (fixed page): " << rowsPerVerdict["verified"] << "\n"
              << "Rows consistent (complete writer): " << rowsPerVerdict["consistent"] << "\n"
              << "Rows unchecked (incomplete writer): " << rowsPerVerdict["unchecked"] << "\n"
              << "Rows suspect: " << rowsPerVerdict["suspect"] << "\n";

    printList("Problems on a page", report.pageProblems);
    printList("Wrong number of an icon for a writer (page:row)", report.countProblems);
    printList("Writers with missing pages", report.incompleteWriters);

    //a small margin means that another icon was almost as good
    std::sort(unchecked.begin(), unchecked.end());
    std::vector<std::string> toReview;
    for (size_t i = 0; i < unchecked.size() && i < MAX_ROWS_TO_REVIEW; ++i) {
        toReview.push_back(unchecked[i].second);
    }
    printList("Most unsure rows (low score margin)", toReview);
}

}

int main(int argc, char** argv)
{
    const std::string projectDir = TIV_IMAGE_SOURCE_DIR;
    const std::string dir = argc > 1 ? argv[1] : projectDir + "/output";

    try {
        std::vector<Page> pages = readPages(dir);
        const size_t notProcessable = readLines(dir + "/not_processable.txt").size();
        const Report report = check(pages);
        printReport(report, pages, notProcessable);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
