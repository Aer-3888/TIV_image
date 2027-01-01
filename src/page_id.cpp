#include "page_id.hpp"
#include "ink.hpp"

#include <cmath>
#include <iomanip>
#include <sstream>
using namespace std;

#include <opencv2/imgproc.hpp>
#if CV_VERSION_MAJOR >= 5
#include <opencv2/geometry.hpp>
#endif
using namespace cv;

bool hasHeaderBar(const Mat& straightPage)
{
    Mat gray;
    cvtColor(straightPage(Rect(1200, 500, 1200, 260)), gray, COLOR_BGR2GRAY);   // wider than the bar, to hold it whole

    vector<vector<Point>> contours;
    findContours(gray < 128, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

    for (const auto& contour : contours) {
        const Rect box = boundingRect(contour);
        if (box.width > 800 && box.width < 900 && box.height > 50 && box.height < 90) {
            return true;   // the bar is about 847x68
        }
    }
    return false;
}

vector<int> readBits(const Mat& image)
{
    Rect area(1420,600, 840, 60);
    Mat roi = image(area);

    Mat gray;
    cvtColor(roi, gray, COLOR_BGR2GRAY);

    Mat hsv, blueInkMask;
    cvtColor(roi, hsv, COLOR_BGR2HSV);
    inRange(hsv, BLUE_INK_LOW, BLUE_INK_HIGH, blueInkMask);
    gray.setTo(255, blueInkMask); //the handwritten X becomes white like its window, so it can't split it

    Mat binary;
    threshold(gray, binary, 0, 255, THRESH_BINARY | THRESH_OTSU);

    // Find the outlines of white regions in the binary image.
    vector<vector<Point>> contours;
    findContours(binary, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

    const double firstPositionX = 27.5;
    const double spacing = 55.7;

    const int numberOfPositions = 15;

    std::vector<int> bits(numberOfPositions, 0);

    for (const auto& contour : contours) {
        cv::Rect box = cv::boundingRect(contour);
        if (box.width < 30 || box.width > 60 || box.height < 30 || box.height > 55) {
            continue; //not a window (a window is about 46x46), e.g. the white paper at the edge of the crop
        }
        double centerX = box.x + box.width / 2.0;

        int position = static_cast<int>(
            std::round((centerX - firstPositionX) / spacing)
        );

        if (position >= 0 && position < numberOfPositions) {
            bits[position] = 1;
        }
    }

    return bits;
}

unsigned long long bitsToValue(const vector<int>& bits)
{
    unsigned long long value = 0;

    for(int bit : bits) {
        value = value * 2 + bit;
    }
    return value;
}

string readPageId(const Mat& straightPage)
{
    ostringstream id;
    id << setw(5) << setfill('0') << bitsToValue(readBits(straightPage));
    return id.str();
}
