#ifndef INK_HPP_
#define INK_HPP_

#include <opencv2/core.hpp>

//range of the blue ink in HSV, used to remove what was written by hand
const cv::Scalar BLUE_INK_LOW(75, 80, 90);
const cv::Scalar BLUE_INK_HIGH(105, 255, 255);

#endif
