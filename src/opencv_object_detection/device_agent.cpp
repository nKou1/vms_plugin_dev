// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#include "device_agent.h"

#include <chrono>
#include <exception>
#include <cctype>

#include <opencv2/core.hpp>
#include <opencv2/dnn/dnn.hpp>

#include <nx/sdk/analytics/helpers/event_metadata.h>
#include <nx/sdk/analytics/helpers/event_metadata_packet.h>
#include <nx/sdk/analytics/helpers/object_metadata.h>
#include <nx/sdk/analytics/helpers/object_metadata_packet.h>
#include <nx/sdk/helpers/string.h>

#include "detection.h"
#include "exceptions.h"
#include "frame.h"

namespace sample_company {
namespace vms_server_plugins {
namespace opencv_object_detection {

using namespace nx::sdk;
using namespace nx::sdk::analytics;

using namespace std::string_literals;

/**
 * @brief DeviceAgentクラスのコンストラクタ
 *
 * @param deviceInfo デバイスに関する様々な情報（ID、ベンダー、モデルなど）
 * @param pluginHomeDir プラグインのホームディレクトリ
 *
 * ConsumingDeviceAgentヘルパークラスのコンストラクタを呼び出し、標準エラー出力に詳細を表示する設定。
 * オブジェクト検出器とトラッカーのインスタンスを生成。
 */
DeviceAgent::DeviceAgent(
    const nx::sdk::IDeviceInfo* deviceInfo,
    std::filesystem::path pluginHomeDir):
    ConsumingDeviceAgent(deviceInfo, /*enableOutput*/ true),
    m_objectDetector(std::make_unique<ObjectDetector>(pluginHomeDir)),
    m_objectTracker(std::make_unique<ObjectTracker>())
{
}

/**
 * @brief DeviceAgentクラスのデストラクタ
 */
DeviceAgent::~DeviceAgent()
{
}

/**
 * @brief プラグインが生成可能なイベントとオブジェクトの種類をJSON形式で返す。
 *
 * @return JSON形式の文字列
 *
 * このメソッドは、サーバーに対してプラグインが生成可能なイベント（検出イベント）とサポートされるオブジェクトタイプのリストを定義します。
 */
std::string DeviceAgent::manifestString() const
{
    return 1 + R"json(
{
    "eventTypes": [
        {
            "id": ")json" + kDetectionEventType + R"json(",
            "name": "Object detected"
        },
        {
            "id": ")json" + kProlongedDetectionEventType + R"json(",
            "name": "Object detected (prolonged)",
            "flags": "stateDependent"
        }
    ],
    "supportedTypes": [
        {
            "objectTypeId": ")json" + kPersonObjectType + R"json("
        },
        {
            "objectTypeId": ")json" + kCatObjectType + R"json("
        },
        {
            "objectTypeId": ")json" + kDogObjectType + R"json("
        }
    ]
}
)json";
}

/**
 * @brief サーバーがカメラから新しい非圧縮フレームを受け取った際に呼び出される。
 *
 * @param videoFrame 新しい非圧縮ビデオフレーム
 * @return 新しいビデオフレームが処理された場合はtrue、それ以外の場合はfalse
 *
 * プラグインが終了状態にある場合、エラーメッセージを送信しフレームの処理を中断します。
 * 各kDetectionFramePeriodフレームごとにオブジェクトを検出し、メタデータパケットをサーバーに送信します。
 */
bool DeviceAgent::pushUncompressedVideoFrame(const IUncompressedVideoFrame* videoFrame)
{
    // プラグインが終了状態にあるかどうかをチェック
    m_terminated = m_terminated || m_objectDetector->isTerminated();
    if (m_terminated)
    {
        // 初回の終了状態検出時にエラーイベントを送信
        if (!m_terminatedPrevious)
        {
            pushPluginDiagnosticEvent(
                IPluginDiagnosticEvent::Level::error,
                "Plugin is in broken state.",
                "Disable the plugin.");
            m_terminatedPrevious = true;
        }
        return true;
    }

    /**
     * @brief 概要
     *
     * このファイルは `DeviceAgent` クラスを定義しており、OpenCVを用いたオブジェクト検出の主要な機能を提供します。主な内容は以下の通りです:
     *
     * 1. **コンストラクタとデストラクタ**
     *   - `DeviceAgent::DeviceAgent` コンストラクタはデバイス情報とプラグインのホームディレクトリを受け取り、初期設定を行います。オブジェクト検出器とトラッカーのインスタンスを生成します。
     *   - `DeviceAgent::~DeviceAgent` デストラクタはオブジェクトのクリーンアップを行います。
     *
     * 2. **メタデータ生成**
     *   - `DeviceAgent::manifestString` メソッドは、サーバーに対してプラグインが生成可能なイベントとサポートされるオブジェクトの種類をJSON形式で通知します。
     *
     * 3. **フレーム処理**
     *   - `DeviceAgent::pushUncompressedVideoFrame` メソッドは、新しく送信された非圧縮ビデオフレームを処理し、必要に応じてオブジェクトの検出とトラッキングを行います。各 `kDetectionFramePeriod` フレームごとにオブジェクトを検出し、メタデータパケットをサーバーに送信します。
     *
     * 4. **メタデータタイプの設定**
     *   - `DeviceAgent::doSetNeededMetadataTypes` メソッドは、必要なメタデータタイプの設定を行います。プラグインが終了状態にない場合、オブジェクト検出器の初期化を確認し、必要であれば初期化します。初期化に失敗した場合、エラーを結果に設定します。
     *
     * 5. **プライベートヘルパーメソッド**
     *   - `DeviceAgent::eventsToEventMetadataPacketList` メソッドは、検出イベントをメタデータパケットリストに変換します。イベントの情報をメタデータパケットに格納し返します。
     *   - `DeviceAgent::detectionsToObjectMetadataPacket` メソッドは、検出結果をオブジェクトメタデータパケットに変換します。検出結果の情報を格納し返します。
     *   - `DeviceAgent::reinitializeObjectTrackerOnFrameSizeChanges` メソッドは、フレームサイズの変更時にオブジェクトトラッカーを再初期化します。フレームサイズが初期化されていない場合や変更された場合に新しいオブジェクトトラッカーをインスタンス化します。
     *   - `DeviceAgent::processFrame` メソッドは、フレームを処理し、オブジェクトの検出、トラッキングを実行し、それに基づいてメタデータパケットを生成します。エラーが発生した場合には、プラグインの状態を終了状態に設定し、エラーメッセージを送信します。
     *
     * @note このクラスは、オブジェクト検出に関わる主要なロジックを包括し、効率的にビデオフレームを処理し、メタデータを生成するための仕組みを提供します。
     */

    // 各kDetectionFramePeriodフレームごとにオブジェクトを検出
    if (m_frameIndex % kDetectionFramePeriod == 0)
    {
        const MetadataPacketList metadataPackets = processFrame(videoFrame);
        for (const Ptr<IMetadataPacket>& metadataPacket : metadataPackets)
        {
            metadataPacket->addRef();
            pushMetadataPacket(metadataPacket.get());
        }
    }

    // フレームインデックスをインクリメント
    ++m_frameIndex;

    return true;
}

/**
 * @brief 必要なメタデータタイプを設定する。
 *
 * @param outValue 結果を格納する
 * @param neededMetadataTypes 必要なメタデータタイプ
 *
 * プラグインが終了状態にない場合、オブジェクト検出器の初期化をチェックし、必要なら初期化を行います。
 * 初期化に失敗した場合、エラーを結果に設定します。
 */
void DeviceAgent::doSetNeededMetadataTypes(
    nx::sdk::Result<void>* outValue,
    const nx::sdk::analytics::IMetadataTypes* /*neededMetadataTypes*/)
{
    if (m_terminated)
        return;

    try
    {
        m_objectDetector->ensureInitialized();
    }
    catch (const ObjectDetectorInitializationError& e)
    {
        *outValue = {ErrorCode::otherError, new String(e.what())};
        m_terminated = true;
    }
    catch (const ObjectDetectorIsTerminatedError& /*e*/)
    {
        m_terminated = true;
    }
};

//-------------------------------------------------------------------------------------------------
// private

/**
 * @brief イベントリストをイベントメタデータパケットリストに変換する。
 *
 * @param events イベントリスト
 * @param timestampUs タイムスタンプ（マイクロ秒）
 * @return イベントメタデータパケットリスト
 *
 * 検出されたイベントの情報をメタデータパケットとして格納し返します。
 */
DeviceAgent::MetadataPacketList DeviceAgent::eventsToEventMetadataPacketList(
    const EventList& events,
    int64_t timestampUs)
{
    if (events.empty())
        return {};

    MetadataPacketList result;

    const auto objectDetectedEventMetadataPacket = makePtr<EventMetadataPacket>();

    for (const std::shared_ptr<Event>& event : events)
    {
        const auto eventMetadata = makePtr<EventMetadata>();

        if (event->eventType == EventType::detection_started ||
            event->eventType == EventType::detection_finished)
        {
            static const std::string kStartedSuffix = " STARTED";
            static const std::string kFinishedSuffix = " FINISHED";

            const std::string suffix = (event->eventType == EventType::detection_started) ? kStartedSuffix : kFinishedSuffix;
            const std::string caption = kClassesToDetectPluralCapitalized.at(event->classLabel) + " detection" + suffix;
            const std::string description = caption;

            eventMetadata->setCaption(caption);
            eventMetadata->setDescription(description);
            eventMetadata->setIsActive(event->eventType == EventType::detection_started);
            eventMetadata->setTypeId(kProlongedDetectionEventType);

            const auto eventMetadataPacket = makePtr<EventMetadataPacket>();
            eventMetadataPacket->addItem(eventMetadata.get());
            eventMetadataPacket->setTimestampUs(event->timestampUs);
            result.push_back(eventMetadataPacket);
        }
        else if (event->eventType == EventType::object_detected)
        {
            std::string caption = event->classLabel + kDetectionEventCaptionSuffix;
            caption[0] = static_cast<char>(toupper(caption[0]));
            std::string description = event->classLabel + kDetectionEventDescriptionSuffix;
            description[0] = static_cast<char>(toupper(description[0]));

            eventMetadata->setCaption(caption);
            eventMetadata->setDescription(description);
            eventMetadata->setIsActive(true);
            eventMetadata->setTypeId(kDetectionEventType);

            objectDetectedEventMetadataPacket->addItem(eventMetadata.get());
        }
    }

    objectDetectedEventMetadataPacket->setTimestampUs(timestampUs);
    result.push_back(objectDetectedEventMetadataPacket);

    return result;
}

/**
 * @brief 検出リストをオブジェクトメタデータパケットに変換する。
 *
 * @param detections 検出リスト
 * @param timestampUs タイムスタンプ（マイクロ秒）
 * @return オブジェクトメタデータパケット
 *
 * 検出結果の情報をオブジェクトメタデータパケットとして格納し返します。
 */
Ptr<ObjectMetadataPacket> DeviceAgent::detectionsToObjectMetadataPacket(
    const DetectionList& detections,
    int64_t timestampUs)
{
    if (detections.empty())
        return nullptr;

    const auto objectMetadataPacket = makePtr<ObjectMetadataPacket>();

    for (const std::shared_ptr<Detection>& detection : detections)
    {
        const auto objectMetadata = makePtr<ObjectMetadata>();

        objectMetadata->setBoundingBox(detection->boundingBox);
        objectMetadata->setConfidence(detection->confidence);
        objectMetadata->setTrackId(detection->trackId);

        // クラスラベルをオブジェクトメタデータのタイプIDに変換
        if (detection->classLabel == "person")
            objectMetadata->setTypeId(kPersonObjectType);
        else if (detection->classLabel == "cat")
            objectMetadata->setTypeId(kCatObjectType);
        else if (detection->classLabel == "dog")
            objectMetadata->setTypeId(kDogObjectType);

        objectMetadataPacket->addItem(objectMetadata.get());
    }
    objectMetadataPacket->setTimestampUs(timestampUs);

    return objectMetadataPacket;
}

/**
 * @brief フレームサイズの変更時にオブジェクトトラッカーを再初期化する。
 *
 * @param frame フレーム情報
 *
 * フレームサイズが初期化されていない場合や変更された場合、新しいオブジェクトトラッカーをインスタンス化します。
 */
void DeviceAgent::reinitializeObjectTrackerOnFrameSizeChanges(const Frame& frame)
{
    const bool frameSizeUnset = m_previousFrameWidth == 0 && m_previousFrameHeight == 0;
    if (frameSizeUnset)
    {
        m_previousFrameWidth = frame.width;
        m_previousFrameHeight = frame.height;
        return;
    }

    const bool frameSizeChanged = frame.width != m_previousFrameWidth ||
        frame.height != m_previousFrameHeight;
    if (frameSizeChanged)
    {
        m_objectTracker = std::make_unique<ObjectTracker>();
        m_previousFrameWidth = frame.width;
        m_previousFrameHeight = frame.height;
    }
}

/**
 * @brief フレームを処理し、メタデータを生成する。
 *
 * @param videoFrame 非圧縮ビデオフレーム
 * @return メタデータパケットリスト
 *
 * フレームの情報を元にオブジェクトの検出、トラッキングを行い、それに基づいてメタデータパケットを生成します。
 * エラーが発生した場合、プラグインの状態を終了状態に設定し、エラーメッセージを送信します。
 */
DeviceAgent::MetadataPacketList DeviceAgent::processFrame(
    const IUncompressedVideoFrame* videoFrame)
{
    const Frame frame(videoFrame, m_frameIndex);

    reinitializeObjectTrackerOnFrameSizeChanges(frame);

    try
    {
        DetectionList detections = m_objectDetector->run(frame);
        ObjectTracker::Result objectTrackerResult = m_objectTracker->run(frame, detections);
        const auto& objectMetadataPacket =
            detectionsToObjectMetadataPacket(objectTrackerResult.detections, frame.timestampUs);
        const auto& eventMetadataPacketList = eventsToEventMetadataPacketList(
            objectTrackerResult.events, frame.timestampUs);
        MetadataPacketList result;
        if (objectMetadataPacket)
            result.push_back(objectMetadataPacket);
        result.insert(
            result.end(),
            std::make_move_iterator(eventMetadataPacketList.begin()),
            std::make_move_iterator(eventMetadataPacketList.end()));
        return result;
    }
    catch (const ObjectDetectionError& e)
    {
        pushPluginDiagnosticEvent(
            IPluginDiagnosticEvent::Level::error,
            "Object detection error.",
            e.what());
        m_terminated = true;
    }
    catch (const ObjectTrackingError& e)
    {
        pushPluginDiagnosticEvent(
            IPluginDiagnosticEvent::Level::error,
            "Object tracking error.",
            e.what());
        m_terminated = true;
    }

    return {};
}

} // namespace opencv_object_detection
} // namespace vms_server_plugins
} // namespace sample_company