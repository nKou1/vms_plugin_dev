// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#pragma once

#include <opencv2/core/core.hpp>
#include <opencv2/imgproc.hpp>

#include <nx/sdk/analytics/i_uncompressed_video_frame.h>
#include <nx/kit/debug.h>

namespace sample_company {
namespace vms_server_plugins {
namespace opencv_object_detection {

/**
 * 概要
 *
 * `Frame` 構造体は、フレームデータとOpenCVの `cv::Mat` を格納します。
 * コンストラクタではイメージデータのコピーは行わず、既存のデータを利用します。
 *
 * 説明
 *
 * - **フィールド**
 *   - `width`: フレームの幅。
 *   - `height`: フレームの高さ。
 *   - `timestampUs`: タイムスタンプ（マイクロ秒単位）。
 *   - `index`: フレームのインデックス。
 *   - `cvMat`: OpenCV の `cv::Mat` オブジェクト。
 *
 * - **コンストラクタ**
 *   - `Frame(const nx::sdk::analytics::IUncompressedVideoFrame* frame, int64_t index)`:
 *     非圧縮ビデオフレームのデータを基に初期化を行います。
 */

/**
 * フレームデータと `cv::Mat` を格納する構造体
 *
 * コンストラクタでは、イメージデータのコピーは行わず、既存のデータを利用します。
 */
struct Frame
{
    const int width;       // フレームの幅
    const int height;      // フレームの高さ
    const int64_t timestampUs; // タイムスタンプ (マイクロ秒単位)
    const int64_t index;   // フレームのインデックス
    cv::Mat cvMat;         // OpenCV の Mat オブジェクト

public:
    /**
     * コンストラクタ
     *
     * @param frame 非圧縮ビデオフレーム
     * @param index フレームのインデックス
     */
    Frame(const nx::sdk::analytics::IUncompressedVideoFrame* frame, int64_t index):
        width(frame->width()),
        height(frame->height()),
        timestampUs(frame->timestampUs()),
        index(index)
    {
        cvMat = cv::Mat(
            /*_rows*/ frame->height(),
            /*_cols*/ frame->width(),
            /*_type*/ CV_8UC3, //< BGR color space (default for OpenCV).
            /*_data*/ (void*) frame->data(0),
            /*_step*/ (size_t) frame->lineSize(0)
        );
    }
};

} // namespace opencv_object_detection
} // namespace vms_server_plugins
} // namespace sample_company