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
 * @param deviceInfo Various information about the related device, such as its id, vendor, model,
 *     etc.
 */
DeviceAgent::DeviceAgent(
    const nx::sdk::IDeviceInfo* deviceInfo,
    std::filesystem::path pluginHomeDir) :
    // 呼び出し parent class DeviceAgent コンストラクタ, 冗長なレポートを stderr に出力するように設定
    ConsumingDeviceAgent(deviceInfo, /*enableOutput*/ true),
    m_objectDetector(std::make_unique<ObjectDetector>(pluginHomeDir)),
    m_objectTracker(std::make_unique<ObjectTracker>())
{
}

DeviceAgent::~DeviceAgent()
{
}

/**
 *  @return 特定の構造の JSON を返す。コンパイル時に知られない値を埋めることが可能だが、DeviceAgentの設定に依存してはいけない。
 */
std::string DeviceAgent::manifestString() const
{
    // プラグインが特定のタイプのイベントとオブジェクトを生成できることをサーバーに通知します
    // Id値は文字列でユニークである必要があります。idのフォーマット:
    // `{vendor_id}.{plugin_id}.{event_type_id/object_type_id}`.
    //
    // プラグインマニフェストの vendor_id と plugin_id の説明を参照。
    return /*suppress newline*/1 + R"json(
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
 * サーバーがカメラから新しい未圧縮フレームを送信したときに呼ばれる。
 */
bool DeviceAgent::pushUncompressedVideoFrame(const IUncompressedVideoFrame* videoFrame)
{
    m_terminated = m_terminated || m_objectDetector->isTerminated();
    if (m_terminated)
    {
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

    // フレームの周期的にオブジェクトを検知
    if (m_frameIndex % kDetectionFramePeriod == 0)
    {
        const MetadataPacketList metadataPackets = processFrame(videoFrame);
        for (const Ptr<IMetadataPacket>& metadataPacket : metadataPackets)
        {
            metadataPacket->addRef();
            pushMetadataPacket(metadataPacket.get());
        }
    }

    ++m_frameIndex;

    return true;
}

// 必要なメタデータタイプを設定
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
        *outValue = { ErrorCode::otherError, new String(e.what()) };
        m_terminated = true;
    }
    catch (const ObjectDetectorIsTerminatedError& /*e*/)
    {
        m_terminated = true;
    }
};

//-------------------------------------------------------------------------------------------------
// private

// イベントリストをイベントメタデータパケットリストに変換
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

            const std::string suffix = (event->eventType == EventType::detection_started) ?
                kStartedSuffix : kFinishedSuffix;
            const std::string caption = kClassesToDetectPluralCapitalized.at(event->classLabel) +
                " detection" + suffix;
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
            caption[0] = (char)toupper(caption[0]);
            std::string description = event->classLabel + kDetectionEventDescriptionSuffix;
            description[0] = (char)toupper(description[0]);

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

// 検出リストをオブジェクトメタデータパケットに変換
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
        // 他のクラスは生成される検出には含まれないため、else は不要

        objectMetadataPacket->addItem(objectMetadata.get());
    }
    objectMetadataPacket->setTimestampUs(timestampUs);

    return objectMetadataPacket;
}

// フレームサイズの変更に応じてオブジェクトトラッカーを再初期化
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

// フレームを処理してメタデータパケットを生成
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