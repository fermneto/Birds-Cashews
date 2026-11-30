#pragma once
// O OpenCV 5 tirou do imgproc as funcoes de geometria (boundingRect, moments, getRotationMatrix2D...)
// e as pos no modulo geometry. Inclua este header no lugar de opencv2/imgproc.hpp quando usar alguma delas.
#include <opencv2/core/version.hpp>
#include <opencv2/imgproc.hpp>
#if CV_VERSION_MAJOR >= 5
#include <opencv2/geometry.hpp>
#endif
