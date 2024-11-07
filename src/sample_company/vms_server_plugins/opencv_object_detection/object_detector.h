// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <vector>
#include <mutex>
#include <condition_variable>
#include <thread>

#include <opencv2/dnn.hpp>

#include <nx/sdk/helpers/uuid_helper.h>
#include <nx/sdk/uuid.h>

#include "detection.h"
#include "frame.h"
#include "thread_safe_queue.h"

namespace sample_company {
    namespace vms_server_plugins {
        namespace opencv_object_detection {

            class ObjectDetector
            {
            public:
                explicit ObjectDetector(std::filesystem::path modelPath);
                ~ObjectDetector();  // デストラクタを追加

                void ensureInitialized();
                bool isTerminated() const;
                void terminate();
                DetectionList run(const Frame& frame);

            private:
                void loadModel();
                DetectionList runImpl(const Frame& frame);
                void processFrames();  // フレーム処理用のバックグラウンドスレッド用メソッド

            private:
                bool m_netLoaded = false;
                bool m_terminated = false;
                const std::filesystem::path m_modelPath;
                std::unique_ptr<cv::dnn::Net> m_net;

                ThreadSafeQueue<Frame> m_frameQueue;  // スレッドセーフなフレームキュー
                std::thread m_processingThread;  // バックグラウンドスレッド
                std::mutex m_frameQueueMutex;
                std::condition_variable m_frameQueueCondVar;
            };

        } // namespace opencv_object_detection
    } // namespace vms_server_plugins
} // namespace sample_company