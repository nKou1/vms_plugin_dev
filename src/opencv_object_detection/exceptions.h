// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#pragma once

#include <stdexcept>

#include <opencv2/core/core.hpp>

namespace sample_company {
namespace vms_server_plugins {
namespace opencv_object_detection {

/**
 * 概要
 *
 * このファイルでは、オブジェクト検出およびトラッキングに関連するカスタム例外クラスを定義しています。
 * これにより、エラーハンドリングがより直感的かつ特定のエラーメッセージが提供されます。
 *
 * 説明
 *
 * - **カスタム例外クラス**
 *   - `Error`: 標準の `std::runtime_error` を継承した基本的なエラークラス。
 *   - `ObjectDetectorError`: オブジェクト検出に関連するエラーのためのクラス。
 *   - `ObjectDetectorInitializationError`: オブジェクト検出器の初期化エラーのためのクラス。
 *   - `ObjectDetectorIsTerminatedError`: オブジェクト検出器が終了している際のエラーのためのクラス。
 *   - `ObjectDetectionError`: オブジェクト検出実行時のエラーのためのクラス。
 *   - `ObjectTrackerError`: オブジェクトトラッキングに関連するエラーのためのクラス。
 *   - `ObjectTrackingError`: オブジェクトトラッキング実行時のエラーのためのクラス。
 *
 * - **OpenCV例外変換関数**
 *   - `cvExceptionToStdString`: OpenCVの例外を標準の文字列に変換する関数。
 */

/**
 * 基本的なエラークラス。
 * すべてのカスタム例外はこのクラスを基底として使用します。
 */
class Error: public std::runtime_error { using std::runtime_error::runtime_error; };

/**
 * オブジェクト検出に関連するエラーのためのクラス。
 */
class ObjectDetectorError: public Error { using Error::Error; };

/**
 * オブジェクト検出器の初期化エラーのためのクラス。
 */
class ObjectDetectorInitializationError: public ObjectDetectorError
    { using ObjectDetectorError::ObjectDetectorError; };

/**
 * オブジェクト検出器が終了している際のエラーのためのクラス。
 */
class ObjectDetectorIsTerminatedError: public ObjectDetectorError
    { using ObjectDetectorError::ObjectDetectorError; };

/**
 * オブジェクト検出実行時のエラーのためのクラス。
 */
class ObjectDetectionError: public ObjectDetectorError
    { using ObjectDetectorError::ObjectDetectorError; };

/**
 * オブジェクトトラッキングに関連するエラーのためのクラス。
 */
class ObjectTrackerError: public Error { using Error::Error; };

/**
 * オブジェクトトラッキング実行時のエラーのためのクラス。
 */
class ObjectTrackingError: public ObjectTrackerError
    { using ObjectTrackerError::ObjectTrackerError; };

/**
 * OpenCVの例外を標準の文字列に変換する関数。
 *
 * @param e OpenCVの例外オブジェクト
 * @return 変換された例外メッセージの文字列
 */
inline std::string cvExceptionToStdString(const cv::Exception& e)
{
    return "OpenCV error: " + e.err + " (error code: " + std::to_string(e.code) + ")";
}

} // namespace opencv_object_detection
} // namespace vms_server_plugins
} // namespace sample_company