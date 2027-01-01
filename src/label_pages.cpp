// Straightens each scan, finds its rows and labels them with their icon and size.
//
// Usage: ./label_pages [scans folder] [--out folder] [--export]
//   default: dataset/NicIcon/all-scans  --out output
//   --export : also saves every box in <out>/<icon>/<size>/<page>_<row>_<column>.png
//
// Writes <out>/labels.csv, <out>/low_confidence.txt, <out>/no_grid.txt (pages of handwritten text)
// and <out>/not_processable.txt

#include <filesystem>
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "opencv2/imgcodecs.hpp"
#include "opencv2/imgproc.hpp"

#include "alignment.hpp"
#include "grid.hpp"
#include "label_matching.hpp"
#include "page_id.hpp"

namespace fs = std::filesystem;

namespace {

struct Options {
    std::string scansDir;
    std::string outDir;
    bool exportBoxes = false;
};

struct Outputs {
    std::ofstream labels;
    std::ofstream lowConfidence;
    std::ofstream noGrid;
    std::ofstream notProcessable;
};

Options parseArguments(int argc, char** argv)
{
    const std::string projectDir = TIV_IMAGE_SOURCE_DIR;
    Options options{projectDir + "/dataset/NicIcon/all-scans", projectDir + "/output", false};
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--export") {
            options.exportBoxes = true;
        } else if (arg == "--out" && i + 1 < argc) {
            options.outDir = argv[++i];
        } else if (arg.rfind("--", 0) == 0) {
            throw std::invalid_argument("Unknown option " + arg);
        } else {
            options.scansDir = arg;
        }
    }
    return options;
}

std::ofstream openOutput(const std::string& path)
{
    std::ofstream file(path);
    if (!file) {
        throw std::runtime_error("Could not write " + path);
    }
    return file;
}

//images of the folder, sorted by name
std::vector<fs::path> listScans(const std::string& dir)
{
    const std::set<std::string> extensions = {".png", ".jpg", ".jpeg", ".tif", ".tiff", ".bmp"};
    std::vector<fs::path> files;
    for (const auto& entry : fs::directory_iterator(dir)) {
        std::string extension = entry.path().extension().string();
        for (char& c : extension) {
            c = std::tolower(static_cast<unsigned char>(c));   //some scanners write .JPG
        }
        if (extensions.count(extension) > 0) {
            files.push_back(entry.path());
        }
    }
    std::sort(files.begin(), files.end());
    return files;
}

//straight page, or an empty image if the crosses or the header bar are not found
cv::Mat straighten(const cv::Mat& scan, const cv::Mat& cross)
{
    const PageAlignment alignment = alignPage(scan, cross);
    if (!alignment.processable) {
        return cv::Mat();
    }
    const cv::Mat straight = straightenPage(scan, alignment);
    //return straight; //crosses are also found upside down: 12 right rows out of 84 on turned pages
    return hasHeaderBar(straight) ? straight : cv::Mat();
}

//same, but the scan can also be upside down
cv::Mat straightenBothWays(const cv::Mat& scan, const cv::Mat& cross)
{
    cv::Mat straight = straighten(scan, cross);
    if (straight.empty()) {
        cv::Mat turned;
        cv::rotate(scan, turned, cv::ROTATE_180);
        straight = straighten(turned, cross);
    }
    return straight;
}

void exportBoxes(const cv::Mat& workingArea, std::vector<cv::Rect> boxes, const RowLabel& label,
                 const std::string& pageId, size_t rowIndex, const std::string& outDir)
{
    std::sort(boxes.begin(), boxes.end(), [](const cv::Rect& a, const cv::Rect& b) { return a.x < b.x; });
    const fs::path dir = fs::path(outDir) / toString(label.icon) / toString(label.size);
    fs::create_directories(dir);
    for (size_t col = 0; col < boxes.size(); ++col) {
        const fs::path path = dir / (pageId + "_" + std::to_string(rowIndex) + "_" + std::to_string(col) + ".png");
        if (!cv::imwrite(path.string(), workingArea(boxes[col]))) {
            throw std::runtime_error("Could not write " + path.string());
        }
    }
}

// Returns false when the page has no box (page of handwritten text)
bool labelPage(const cv::Mat& page, const std::string& pageId, const std::string& scanName,
               const Templates& templates, const Options& options, Outputs& out)
{
    const cv::Mat workingArea = page(WORKING_AREA);
    const auto sections = sortBoxesBySection(workingArea);
    if (sections.empty()) {
        return false;
    }

    cv::Mat gray;
    cv::cvtColor(workingArea, gray, cv::COLOR_BGR2GRAY);

    //kept in memory first, so a page that fails doesn't leave half of its rows in the csv
    std::vector<RowLabel> labels;
    for (const auto& [sectionY, boxes] : sections) {
        labels.push_back(identifyRow(gray, boxes, templates));
    }

    size_t i = 0;
    for (const auto& [sectionY, boxes] : sections) {
        const RowLabel& label = labels[i];
        out.labels << pageId << ',' << i << ',' << toString(label.icon) << ',' << toString(label.size)
                   << ',' << label.iconScore << ',' << label.sizeScore << ',' << label.iconMargin
                   << ',' << boxes.size() << ',' << scanName << '\n';
        if (label.iconScore < ICON_LOW_CONFIDENCE) {
            out.lowConfidence << pageId << ',' << i << ',' << toString(label.icon) << ',' << label.iconScore << '\n';
        }
        if (options.exportBoxes) {
            exportBoxes(workingArea, boxes, label, pageId, i, options.outDir);
        }
        ++i;
    }
    return true;
}

}

int main(int argc, char** argv)
{
    try {
        const Options options = parseArguments(argc, argv);
        const std::string projectDir = TIV_IMAGE_SOURCE_DIR;
        const Templates templates = loadTemplates(projectDir + "/assets/templates");
        const cv::Mat cross = cv::imread(projectDir + "/assets/image_plus.png", cv::IMREAD_GRAYSCALE);
        if (cross.empty()) {
            throw std::runtime_error("Could not read assets/image_plus.png");
        }

        const std::vector<fs::path> files = listScans(options.scansDir);
        if (files.empty()) {
            throw std::runtime_error("No scan found in " + options.scansDir);
        }

        fs::create_directories(options.outDir);
        Outputs out{openOutput(options.outDir + "/labels.csv"),
                    openOutput(options.outDir + "/low_confidence.txt"),
                    openOutput(options.outDir + "/no_grid.txt"),
                    openOutput(options.outDir + "/not_processable.txt")};
        out.labels << "page,row,icon,size,icon_score,size_score,icon_margin,boxes,scan\n";

        for (const fs::path& file : files) {
            const std::string scanName = file.filename().string();
            try {
                const cv::Mat scan = cv::imread(file.string(), cv::IMREAD_COLOR);
                cv::Mat straight;
                if (!scan.empty()) {
                    straight = straightenBothWays(scan, cross);
                }
                if (!scan.empty() && straight.empty()) {
                    //the cross template comes from a 300 dpi scan: it still matches at 150 dpi, but not at 100 or 600
                    cv::Mat resized;
                    const double scale = static_cast<double>(PAGE_SIZE.width) / scan.cols;
                    cv::resize(scan, resized, cv::Size(), scale, scale);   //linear: 23/23 pages read at 100 dpi
                    //cv::resize(scan, resized, cv::Size(), scale, scale, cv::INTER_NEAREST); //blocky edges: 21/23
                    //cv::resize(scan, resized, cv::Size(), scale, scale, cv::INTER_CUBIC); //sharper: 22/23
                    straight = straightenBothWays(resized, cross);
                }
                if (straight.empty()) {
                    out.notProcessable << scanName << '\n';
                    continue;
                }

                const std::string pageId = readPageId(straight);
                if (!labelPage(straight, pageId, scanName, templates, options, out)) {
                    out.noGrid << pageId << ',' << scanName << '\n';   //text page, not a failure
                }
            } catch (const cv::Exception& e) {   //a broken scan doesn't stop the other ones
                std::cerr << scanName << ": " << e.what() << '\n';
                out.notProcessable << scanName << '\n';
            }
        }
        std::cout << files.size() << " scans processed, results in " << options.outDir << '\n';
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
    return 0;
}
