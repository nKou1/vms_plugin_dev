// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#include "object_detector.h"

#include <opencv2/core.hpp>

#include "exceptions.h"
#include "frame.h"

namespace sample_company {
namespace vms_server_plugins {
namespace opencv_object_detection {

using namespace std::string_literals;
using namespace cv;
using namespace cv::dnn;

/**
 * 概要
 *
 * `ObjectDetector` クラスは、モデルファイルを用いてオブジェクト検出を行うためのクラスです。
 * 初期化から実際の検出、エラー処理までをカバーしています。
 *
 * 説明
 *
 * - **コンストラクタ**
 *   - `ObjectDetector`: モデルファイルのパスを引数に取り、オブジェクト検出器を初期化します。
 *
 * - **メソッド**
 *   - `ensureInitialized`: モデルが読み込まれていなければ読み込みを行います。エラーが発生した場合は例外を投げます。
 *   - `isTerminated`: オブジェクト検出器が終了しているかどうかを確認します。
 *   - `terminate`: オブジェクト検出器を終了します。
 *   - `run`: フレームデータを基にオブジェクト検出を実行します。
 *   - `loadModel`: モデルファイルを読み込みます。
 *   - `convertRawDetectionToDetection`: 生の検出データを検出結果に変換します。
 *   - `runImpl`: 実際の検出処理を行います。
 */

/**
 * コンストラクタ
 *
 * @param modelPath モデルファイルのパス
 */
ObjectDetector::ObjectDetector(std::filesystem::path modelPath):
    m_modelPath(std::move(modelPath))
{
}

/**
 * モデルが読み込まれていない場合にモデルを読み込みます。エラーが発生した場合はプラグインを終了し、
 * 専門の例外を投げます。
 */
void ObjectDetector::ensureInitialized()
{
    // オブジェクト検出器が終了している場合のエラーハンドリング
    if (isTerminated())
    {
        throw ObjectDetectorIsTerminatedError(
            "Object detector initialization error: object detector is terminated.");
    }

    // モデルが既に読み込まれている場合は何もしない
    if (m_netLoaded)
        return;

    try
    {
        // モデルを読み込む
        loadModel();
    }
    catch (const cv::Exception& e)
    {
        terminate();
        throw ObjectDetectorInitializationError("Loading model: " + cvExceptionToStdString(e));
    }
    catch (const std::exception& e)
    {
        terminate();
        throw ObjectDetectorInitializationError("Loading model: Error: "s + e.what());
    }
}

/**
 * オブジェクト検出器が終了しているか確認します。
 *
 * @return `true` 終了している場合、`false` 終了していない場合
 */
bool ObjectDetector::isTerminated() const
{
    return m_terminated;
}

/**
 * オブジェクト検出器を終了します。
 */
void ObjectDetector::terminate()
{
    m_terminated = true;
}

/**
 * フレームデータを基にオブジェクト検出を実行します。
 *
 * @param frame 入力フレームデータ
 * @return 検出結果のリスト
 */
DetectionList ObjectDetector::run(const Frame& frame)
{
    // オブジェクト検出器が終了している場合のエラーハンドリング
    if (isTerminated())
        throw ObjectDetectorIsTerminatedError("Detection error: object detector is terminated.");

    try
    {
        // 実際のオブジェクト検出処理を実行
        return runImpl(frame);
    }
    catch (const cv::Exception& e)
    {
        terminate();
        throw ObjectDetectionError(cvExceptionToStdString(e));
    }
    catch (const std::exception& e)
    {
        terminate();
        throw ObjectDetectionError("Error: "s + e.what());
    }
}

//-------------------------------------------------------------------------------------------------
// private

/**
 * モデルファイルを読み込む関数
 */
void ObjectDetector::loadModel()
{
    // モデルファイルのパスを準備
    static const auto modelBin = m_modelPath /
        std::filesystem::path("MobileNetSSD.caffemodel");
    static const auto modelTxt = m_modelPath /
        std::filesystem::path("MobileNetSSD.prototxt");

    // OpenCVを用いてモデルを読み込む
    m_net = std::make_unique<Net>(
        readNetFromCaffe(modelTxt.string(), modelBin.string()));

    // モデルが読み込まれているかどうかを保存
    m_netLoaded = !m_net->empty();

    if (!m_netLoaded)
        throw ObjectDetectorInitializationError("Loading model: network is empty.");
}

/**
 * 生の検出データを検出結果に変換する関数
 *
 * @param rawDetections 生の検出データ
 * @param detectionIndex 検出インデックス
 * @return 検出結果の共有ポインタ
 */
std::shared_ptr<Detection> convertRawDetectionToDetection(
    const Mat& rawDetections,
    int detectionIndex)
{
    // 出力データのインデックス
    enum class OutputIndex
    {
        classIndex = 1,
        confidence = 2,
        xBottomLeft = 3,
        yBottomLeft = 4,
        xTopRight = 5,
        yTopRight = 6,
    };
    static constexpr float confidenceThreshold = 0.5F; //< 任意の信頼度閾値

    const int& i = detectionIndex;
    const float confidence = rawDetections.at<float>(i, (int) OutputIndex::confidence);
    const auto classIndex = (int) (rawDetections.at<float>(i, (int) OutputIndex::classIndex));
    const std::string classLabel = kClasses[(size_t) classIndex];

    // 信頼度とクラスラベルを確認
    const bool confidentDetection = confidence >= confidenceThreshold;
    const bool oneOfRequiredClasses = std::find(
        kClassesToDetect.begin(), kClassesToDetect.end(), classLabel) != kClassesToDetect.end();
    if (confidentDetection && oneOfRequiredClasses)
    {
        const float xBottomLeft = rawDetections.at<float>(i, (int) OutputIndex::xBottomLeft);
        const float yBottomLeft = rawDetections.at<float>(i, (int) OutputIndex::yBottomLeft);
        const float xTopRight = rawDetections.at<float>(i, (int) OutputIndex::xTopRight);
        const float yTopRight = rawDetections.at<float>(i, (int) OutputIndex::yTopRight);
        const float width = xTopRight - xBottomLeft;
        const float height = yTopRight - yBottomLeft;

        // 検出結果を作成し、共有ポインタを返す
        return std::make_shared<Detection>(Detection{
            /*boundingBox*/ nx::sdk::analytics::Rect(xBottomLeft, yBottomLeft, width, height),
            classLabel,
            confidence,
            /*trackId*/ nx::sdk::Uuid() //< 実際の値は ObjectTracker で設定される
        });
    }
    return nullptr;
}

/**
 * 実際のオブジェクト検出処理を行う関数
 *
 * @param frame 入力フレームデータ
 * @return 検出結果のリスト
 */
DetectionList ObjectDetector::runImpl(const Frame& frame)
{
    if (isTerminated())
    {
        throw ObjectDetectorIsTerminatedError(
            "Object detection error: object detector is terminated.");
    }

    const Mat image = frame.cvMat;

    // MobileNet SSD のパラメータ
    static const Size netInputImageSize(300, 300);
    static constexpr double scaleFactor = 1.0 / 127.5;
    static const Scalar mean(127.5, 127.5, 127.5);
    static constexpr int kHeightIndex = 2;
    static constexpr int kWidthIndex = 3;

    // ネットワーク入力の Blob を作成
    const Mat netInputBlob = blobFromImage(image, scaleFactor, netInputImageSize, mean);

    m_net->setInput(netInputBlob);
    Mat rawDetections = m_net->forward();
    const Mat detections(
        /*_rows*/ rawDetections.size[kHeightIndex],
        /*_cols*/ rawDetections.size[kWidthIndex],
        /*_type*/ CV_32F,
        /*_s*/ rawDetections.ptr<float>());

    DetectionList result;

    // 検出結果を変換しリストに追加
    for (int i = 0; i < detections.rows; ++i)
    {
        const std::shared_ptr<Detection> detection = convertRawDetectionToDetection(detections, i);
        if (detection)
            result.push_back(detection);
    }

    return result;
}

} // namespace opencv_object_detection
} // namespace vms_server_plugins
} // namespace sample_company