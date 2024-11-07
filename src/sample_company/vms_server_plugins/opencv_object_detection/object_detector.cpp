// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#include "object_detector.h"

#include <algorithm>
#include <fstream>
#include <opencv2/core.hpp>
#include <opencv2/dnn.hpp>
#include <opencv2/opencv.hpp>
#include <opencv2/core/cuda.hpp>
#include <opencv2/cudawarping.hpp>
#include <opencv2/cudaarithm.hpp>
#include <opencv2/cudaimgproc.hpp>
#include "exceptions.h"
#include "detection.h"

namespace sample_company {
namespace vms_server_plugins {
namespace opencv_object_detection {

using namespace std::string_literals;
using namespace cv;
using namespace cv::dnn;

ObjectDetector::ObjectDetector(std::filesystem::path modelPath)
    : m_modelPath(std::move(modelPath)), m_terminated(false), m_netLoaded(false)
{
    m_processingThread = std::thread(&ObjectDetector::processFrames, this);
}

ObjectDetector::~ObjectDetector()
{
    terminate();
    if (m_processingThread.joinable())
    {
        m_processingThread.join();
    }
}

void ObjectDetector::ensureInitialized()
{
    if (isTerminated())
    {
        throw ObjectDetectorIsTerminatedError(
            "Object detector initialization error: object detector is terminated.");
    }

    if (m_netLoaded)
        return;

    try
    {
        loadModel();
    }
    catch (const cv::Exception &e)
    {
        terminate();
        throw ObjectDetectorInitializationError("Loading model: " + cvExceptionToStdString(e));
    }
    catch (const std::exception &e)
    {
        terminate();
        throw ObjectDetectorInitializationError("Loading model: Error: "s + e.what());
    }
}

DetectionList ObjectDetector::run(const Frame &frame)
{
    if (isTerminated())
        throw ObjectDetectorIsTerminatedError("Detection error: object detector is terminated.");

    m_frameQueue.push(frame);
    m_frameQueueCondVar.notify_one();
    return DetectionList();  // 実際の結果はバックグラウンドスレッドで処理される
}

//-------------------------------------------------------------------------------------------------
// private

void ObjectDetector::loadModel()
{
    static const auto modelOnnx = m_modelPath / std::filesystem::path("resnet50-v1-7.onnx");

    m_net = std::make_unique<Net>(readNetFromONNX(modelOnnx.string()));

    m_net->setPreferableBackend(DNN_BACKEND_CUDA);
    m_net->setPreferableTarget(DNN_TARGET_CUDA);

    m_netLoaded = !m_net->empty();

    if (!m_netLoaded)
        throw ObjectDetectorInitializationError("Loading model: network is empty.");
}

void ObjectDetector::terminate()
{
    m_terminated = true;
    m_frameQueueCondVar.notify_one();
}

bool ObjectDetector::isTerminated() const
{
    return m_terminated;
}

void ObjectDetector::processFrames()
{
    while (!isTerminated())
    {
        Frame frame;
        {
            std::unique_lock<std::mutex> lock(m_frameQueueMutex);
            m_frameQueueCondVar.wait(lock, [this] { return !m_frameQueue.empty() || isTerminated(); });
            if (isTerminated())
                break;
            frame = m_frameQueue.front(); // キューから先頭のフレームを取得
            m_frameQueue.pop(); // キューの先頭を削除
        }
        try
        {
            runImpl(frame);
        }
        catch (const std::exception &e)
        {
            std::cerr << "Error during frame processing: " << e.what() << std::endl;
        }
    }
}

DetectionList ObjectDetector::runImpl(const Frame &frame)
{
    if (isTerminated())
    {
        throw ObjectDetectorIsTerminatedError(
            "Object detection error: object detector is terminated.");
    }

    // CUDAで画像を処理するためにGPUメモリにアップロード
    cv::cuda::GpuMat d_image;
    try {
        d_image.upload(frame.cvMat);
    } catch (const cv::Exception &e) {
        throw ObjectDetectionError("CUDAメモリのアップロードエラー: " + cvExceptionToStdString(e));
    }

    // CUDAでの画像処理の例（ここではブロブ作成と同等の処理を直接行う）
    // ResNet-50の標準入力サイズとパラメータを定義
    static const Size netInputImageSize(224, 224);  // ネットワークの入力画像サイズ
    static constexpr double scaleFactor = 1.0 / 255.0;  // 正規化のためのスケールファクター
    static const Scalar mean(0.485, 0.456, 0.406);  // 平均値の減算
    static const Scalar stdDev(0.229, 0.224, 0.225);  // 標準偏差で割る

    // 入力データのプリプロセッシング
    cv::cuda::GpuMat d_processed;
    try {
        // 画像のリサイズとスケーリング
        cv::cuda::resize(d_image, d_processed, netInputImageSize);
        d_processed.convertTo(d_processed, CV_32F, scaleFactor);

        // meanの減算をaddWeightedで実現
        cv::cuda::GpuMat d_mean(d_processed.size(), d_processed.type(), mean);
        cv::cuda::addWeighted(d_processed, 1.0, d_mean, -1.0, 0.0, d_processed);

        // stdDevによる除算をaddWeightedで近似（スケールを反映）
        cv::cuda::GpuMat d_stdDev(d_processed.size(), d_processed.type(), stdDev);
        cv::cuda::addWeighted(d_processed, 1.0 / stdDev[0], d_stdDev, 0.0, 0.0, d_processed);

    } catch (const cv::Exception &e) {
        throw ObjectDetectionError("CUDAでのプリプロセッシングエラー: " + cvExceptionToStdString(e));
    }

    // GPUメモリからCPUメモリに画像をダウンロード
    cv::Mat h_processed;
    try {
        d_processed.download(h_processed);
    } catch (const cv::Exception &e) {
        throw ObjectDetectionError("CUDAメモリのダウンロードエラー: " + cvExceptionToStdString(e));
    }

    // CPUメモリを利用して入力ブロブを作成
    cv::Mat netInputBlob;
    try {
        netInputBlob = cv::dnn::blobFromImage(h_processed);
    } catch (const cv::Exception &e) {
        throw ObjectDetectionError("入力ブロブ作成エラー: " + cvExceptionToStdString(e));
    }

    // ネットワーク入力を設定
    m_net->setInput(netInputBlob);

    // フォワードパスを実行してネットワーク出力を取得
    cv::Mat rawDetections;
    try {
        rawDetections = m_net->forward();
    } catch (const cv::Exception &e) {
        throw ObjectDetectionError("フォワードパス実行エラー: " + cvExceptionToStdString(e));
    }

    // スコアが最も高いクラスの予測結果を取得
    Point classIdPoint;
    double confidence;
    minMaxLoc(rawDetections, nullptr, &confidence, nullptr, &classIdPoint);
    int classId = classIdPoint.x;

    DetectionList result;
    if (confidence > 0.5)  // 任意の信頼度閾値を設定
    {
        // クラスIDと信頼度を元にDetectionオブジェクトを作成
        nx::sdk::analytics::Rect boundingBox; // 仮の値
        result.push_back(std::make_shared<Detection>(
            boundingBox,
            kClasses[classId],
            confidence,
            nx::sdk::Uuid()));
    }

    return result;
}

} // namespace opencv_object_detection
} // namespace vms_server_plugins
} // namespace sample_company