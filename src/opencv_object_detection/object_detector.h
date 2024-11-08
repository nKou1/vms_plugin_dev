// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include <opencv2/dnn.hpp>

#include <nx/sdk/helpers/uuid_helper.h>
#include <nx/sdk/uuid.h>

#include "detection.h"
#include "frame.h"

namespace sample_company {
namespace vms_server_plugins {
namespace opencv_object_detection {

/**
 * 概要
 *
 * `ObjectDetector` クラスは、指定されたモデルファイルを用いてオブジェクト検出を行うためのクラスです。
 * モデルの初期化、オブジェクト検出の実行、エラーハンドリングなどを行います。
 *
 * 説明
 *
 * - **コンストラクタ**
 *   - `ObjectDetector`: モデルのパスを引数に取り、オブジェクト検出器を初期化します。
 *
 * - **メソッド**
 *   - `ensureInitialized`: モデルを読み込みます。エラーが発生した場合は例外を投げます。
 *   - `isTerminated`: オブジェクト検出器が終了しているか確認します。
 *   - `terminate`: オブジェクト検出器を終了します。
 *   - `run`: 入力フレームに対してオブジェクト検出を実行します。
 *   - `loadModel`: モデルファイルを読み込みます。
 *   - `runImpl`: 実際のオブジェクト検出を行います。
 */

/**
 * オブジェクト検出を行うクラス
 */
class ObjectDetector
{
public:
    /**
     * コンストラクタ
     *
     * @param modelPath モデルファイルのパス
     */
    explicit ObjectDetector(std::filesystem::path modelPath);

    /**
     * モデルが読み込まれていない場合にモデルを読み込みます。
     * エラーが発生した場合は専門の例外を投げます。
     */
    void ensureInitialized();

    /**
     * オブジェクト検出器が終了しているか確認します。
     *
     * @return `true` 終了している場合、`false` 終了していない場合
     */
    bool isTerminated() const;

    /**
     * オブジェクト検出器を終了します。
     */
    void terminate();

    /**
     * 入力フレームに対してオブジェクト検出を実行します。
     *
     * @param frame 入力フレームデータ
     * @return 検出結果のリスト
     */
    DetectionList run(const Frame& frame);

private:
    /**
     * モデルファイルを読み込む関数
     */
    void loadModel();

    /**
     * 実際のオブジェクト検出を行う関数
     *
     * @param frame 入力フレームデータ
     * @return 検出結果のリスト
     */
    DetectionList runImpl(const Frame& frame);

private:
    // モデルが読み込まれているかどうかを示すフラグ
    bool m_netLoaded = false;

    // オブジェクト検出器が終了しているかどうかを示すフラグ
    bool m_terminated = false;

    // モデルファイルのパス
    const std::filesystem::path m_modelPath;

    // OpenCV の Net オブジェクト
    std::unique_ptr<cv::dnn::Net> m_net;
};

} // namespace opencv_object_detection
} // namespace vms_server_plugins
} // namespace sample_company