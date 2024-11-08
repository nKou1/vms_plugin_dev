// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#pragma once

#include <opencv2/core/core.hpp>

#include <nx/kit/debug.h>
#include <nx/sdk/analytics/rect.h>

namespace sample_company {
namespace vms_server_plugins {
namespace opencv_object_detection {

/**
 * 概要
 *
 * このファイルでは、nx::sdk::analytics::Rect 型と OpenCV の cv::Rect 型間の変換を行うための
 * 関数を提供しています。これにより、異なるライブラリ間で矩形データの共有を容易にします。
 *
 * 説明
 *
 * - **関数**
 *   - `nxRectToCvRect`: nx::sdk::analytics::Rect を OpenCV の cv::Rect に変換します。
 *   - `cvRectToNxRect`: OpenCV の cv::Rect を nx::sdk::analytics::Rect に変換します。
 */

/**
 * nx::sdk::analytics::Rect を OpenCV の cv::Rect に変換する関数
 *
 * @param rect 変換対象の nx::sdk::analytics::Rect
 * @param width フレームの幅
 * @param height フレームの高さ
 * @return 変換された OpenCV の cv::Rect
 */
inline cv::Rect nxRectToCvRect(nx::sdk::analytics::Rect rect, int width, int height)
{
    // フレームの幅と高さが有効であるかを確認
    if (!NX_KIT_ASSERT(width > 0) || !NX_KIT_ASSERT(height > 0))
        return {};

    // nx::sdk::analytics::Rect を OpenCV の cv::Rect に変換
    return cv::Rect(
        (int) (rect.x * width),
        (int) (rect.y * height),
        (int) (rect.width * width),
        (int) (rect.height * height)
    ) & cv::Rect(0, 0, width, height); // 結果がフレーム内に収まるようにする
}

/**
 * OpenCV の cv::Rect を nx::sdk::analytics::Rect に変換する関数
 *
 * @param rect 変換対象の OpenCV の cv::Rect
 * @param width フレームの幅
 * @param height フレームの高さ
 * @return 変換された nx::sdk::analytics::Rect
 */
inline nx::sdk::analytics::Rect cvRectToNxRect(cv::Rect rect, int width, int height)
{
    // フレームの幅と高さが有効であるかを確認
    if (!NX_KIT_ASSERT(width > 0) || !NX_KIT_ASSERT(height > 0))
        return {};

    // OpenCV の cv::Rect を nx::sdk::analytics::Rect に変換
    return nx::sdk::analytics::Rect(
        (float) rect.x / width,
        (float) rect.y / height,
        (float) rect.width / width,
        (float) rect.height / height);
}

} // namespace opencv_object_detection
} // namespace vms_server_plugins
} // namespace sample_company