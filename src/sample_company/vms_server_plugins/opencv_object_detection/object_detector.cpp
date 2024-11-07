// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#include "object_detector.h"

#include <opencv2/core.hpp>
#include <opencv2/cudaimgproc.hpp>
#include <opencv2/dnn.hpp>
#include <opencv2/opencv.hpp>

#include "exceptions.h"
#include "frame.h"

namespace sample_company {
namespace vms_server_plugins {
namespace opencv_object_detection {

using namespace std::string_literals;

using namespace cv;
using namespace cv::dnn;

ObjectDetector::ObjectDetector(std::filesystem::path modelPath)
    : m_modelPath(std::move(modelPath))
{
}

void ObjectDetector::ensureInitialized()
{
    // オブジェクト検出器が終了しているかどうかをチェック
    if (isTerminated())
    {
        throw ObjectDetectorIsTerminatedError(
            "Object detector initialization error: object detector is terminated.");
    }

    // すでにネットワークがロードされている場合は、即座にリターン
    if (m_netLoaded)
        return;

    try
    {
        loadModel();
    }
    catch (const cv::Exception &e)
    {
        // OpenCVの例外が発生した場合、検出器を終了
        terminate();
        throw ObjectDetectorInitializationError("Loading model: " + cvExceptionToStdString(e));
    }
    catch (const std::exception &e)
    {
        // 標準の例外が発生した場合、検出器を終了
        terminate();
        throw ObjectDetectorInitializationError("Loading model: Error: "s + e.what());
    }
}

bool ObjectDetector::isTerminated() const
{
    // 終了状態を返す関数
    return m_terminated;
}

void ObjectDetector::terminate()
{
    // 終了フラグをtrueに設定する関数
    m_terminated = true;
}

DetectionList ObjectDetector::run(const Frame &frame)
{
    // オブジェクト検出器が終了しているかどうかをチェック
    if (isTerminated())
        throw ObjectDetectorIsTerminatedError("Detection error: object detector is terminated.");

    try
    {
        return runImpl(frame);
    }
    catch (const cv::Exception &e)
    {
        // OpenCVの例外が発生した場合、検出器を終了
        terminate();
        throw ObjectDetectionError(cvExceptionToStdString(e));
    }
    catch (const std::exception &e)
    {
        // 標準の例外が発生した場合、検出器を終了
        terminate();
        throw ObjectDetectionError("Error: "s + e.what());
    }
}

//-------------------------------------------------------------------------------------------------
// private

void ObjectDetector::loadModel()
{
    // モデルの重みと定義ファイルのパスを準備
    static const auto modelBin = m_modelPath / std::filesystem::path("mobilenet_iter_73000.caffemodel");
    static const auto modelTxt = m_modelPath / std::filesystem::path("deploy.prototxt");

    // OpenCVのDNNモジュールを使用してモデルをロード
    m_net = std::make_unique<Net>(
        readNetFromCaffe(modelTxt.string(), modelBin.string()));

    // CUDAを使用するためにバックエンドとターゲットを設定
    m_net->setPreferableBackend(DNN_BACKEND_CUDA);
    m_net->setPreferableTarget(DNN_TARGET_CUDA);

    // モデルが正常にロードされたかどうかを確認
    m_netLoaded = !m_net->empty();

    // モデルのロードに失敗した場合はエラーを投げる
    if (!m_netLoaded)
        throw ObjectDetectorInitializationError("Loading model: network is empty.");
}

std::shared_ptr<Detection> convertRawDetectionToDetection(
    const Mat &rawDetections,
    int detectionIndex)
{
    // 出力インデックスを定義
    enum class OutputIndex
    {
        classIndex = 1,
        confidence = 2,
        xBottomLeft = 3,
        yBottomLeft = 4,
        xTopRight = 5,
        yTopRight = 6,
    };
    static constexpr float confidenceThreshold = 0.5F; //< 任意に選定された閾値

    const int &i = detectionIndex;
    const float confidence = rawDetections.at<float>(i, (int)OutputIndex::confidence);
    const auto classIndex = (int)(rawDetections.at<float>(i, (int)OutputIndex::classIndex));
    const std::string classLabel = kClasses[(size_t)classIndex];

    // 検出が信頼性が高く、必要なクラスに含まれるかを確認
    const bool confidentDetection = confidence >= confidenceThreshold;
    const bool oneOfRequiredClasses = std::find(
                                          kClassesToDetect.begin(), kClassesToDetect.end(), classLabel) != kClassesToDetect.end();

    // 両方の条件が一致した場合、検出オブジェクトを作成
    if (confidentDetection && oneOfRequiredClasses)
    {
        const float xBottomLeft = rawDetections.at<float>(i, (int)OutputIndex::xBottomLeft);
        const float yBottomLeft = rawDetections.at<float>(i, (int)OutputIndex::yBottomLeft);
        const float xTopRight = rawDetections.at<float>(i, (int)OutputIndex::xTopRight);
        const float yTopRight = rawDetections.at<float>(i, (int)OutputIndex::yTopRight);
        const float width = xTopRight - xBottomLeft;
        const float height = yTopRight - yBottomLeft;

        return std::make_shared<Detection>(Detection{
            /*boundingBox*/ nx::sdk::analytics::Rect(xBottomLeft, yBottomLeft, width, height),
            classLabel,
            confidence,
            /*trackId*/ nx::sdk::Uuid() //< ObjectTrackerで実際の値が入力される
        });
    }

    // 有効な検出がない場合はnullptrを返す
    return nullptr;
}

DetectionList ObjectDetector::runImpl(const Frame &frame)
{
    // オブジェクト検出器が終了しているかどうかをチェック
    if (isTerminated())
    {
        throw ObjectDetectorIsTerminatedError(
            "Object detection error: object detector is terminated.");
    }

    // CUDAで画像を処理するためにGPUメモリにアップロード
    cv::cuda::GpuMat d_image;
    d_image.upload(frame.cvMat);

    // MobileNet SSDのパラメータを定義
    static const Size netInputImageSize(300, 300);  // ネットワークの入力画像サイズ
    static constexpr double scaleFactor = 1.0 / 127.5;  // 正規化のためのスケールファクター
    static const Scalar mean(127.5, 127.5, 127.5);  // 平均値の減算

    // GPUメモリを利用して入力ブロブを作成
    cv::Mat inputMat;
    d_image.download(inputMat); // CUDAメモリからCPUのcv::Matにダウンロード
    cv::Mat netInputBlob = cv::dnn::blobFromImage(inputMat, scaleFactor, netInputImageSize, mean, true, false);

    // ネットワーク入力を設定
    m_net->setInput(netInputBlob);

    // フォワードパスを実行してネットワーク出力を取得
    cv::Mat rawDetections = m_net->forward();

    // 生の検出出力をより便利な形式に変換
    const cv::Mat detections(
        rawDetections.size[2],
        rawDetections.size[3],
        CV_32F,
        rawDetections.ptr<float>());

    DetectionList result;

    // 各生の検出を構造化された検出オブジェクトに変換
    for (int i = 0; i < detections.rows; ++i)
    {
        const std::shared_ptr<Detection> detection = convertRawDetectionToDetection(detections, i);
        if (detection)
            result.push_back(detection);
    }

    // 検出結果のリストを返す
    return result;
}

} // namespace opencv_object_detection
} // namespace vms_server_plugins
} // namespace sample_company