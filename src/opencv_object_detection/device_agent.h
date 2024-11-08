// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#pragma once

#include <filesystem>

#include <nx/sdk/analytics/helpers/event_metadata_packet.h>
#include <nx/sdk/analytics/helpers/object_metadata_packet.h>
#include <nx/sdk/analytics/helpers/consuming_device_agent.h>
#include <nx/sdk/helpers/uuid_helper.h>
#include <nx/sdk/ptr.h>

#include "engine.h"
#include "object_detector.h"
#include "object_tracker.h"

namespace sample_company {
namespace vms_server_plugins {
namespace opencv_object_detection {

/**
 * 概要
 *
 * `DeviceAgent` クラスは `nx::sdk::analytics::ConsumingDeviceAgent` を継承し、オブジェクト検出とトラッキングを行うためのエージェントです。
 * このクラスは、ビデオフレームを受け取り、それを解析して検出結果をメタデータパケットとして生成します。
 *
 * 説明
 *
 * - **コンストラクタとデストラクタ**
 *   - `DeviceAgent`: デバイス情報とプラグインホームディレクトリを受け取るコンストラクタ。
 *   - `~DeviceAgent`: デストラクタ。
 *
 * - **メソッド**
 *   - `manifestString`: エージェントのマニフェストを返す。
 *   - `pushUncompressedVideoFrame`: 非圧縮ビデオフレームを受け取り、処理する。
 *   - `doSetNeededMetadataTypes`: 必要なメタデータタイプを設定する。
 *
 * - **プライベートメソッド**
 *   - `reinitializeObjectTrackerOnFrameSizeChanges`: フレームのサイズ変更時にオブジェクトトラッカーを再初期化する。
 *   - `detectionsToObjectMetadataPacket`: 検出結果をオブジェクトメタデータパケットに変換する。
 *   - `eventsToEventMetadataPacketList`: イベントをイベントメタデータパケットのリストに変換する。
 *   - `processFrame`: ビデオフレームを処理する。
 *
 * - **フィールド**
 *   - `kPersonObjectType`, `kCatObjectType`, `kDogObjectType`: 各オブジェクトタイプの定数。
 *   - `kDetectionEventType`, `kDetectionEventCaptionSuffix`, `kDetectionEventDescriptionSuffix`: 検出イベントに関する定数。
 *   - `kProlongedDetectionEventType`: 長時間検出イベントのタイプ。
 *   - `kDetectionFramePeriod`: 検出フレームの周期。
 *   - `m_terminated`, `m_terminatedPrevious`: 終了フラグ。
 *   - `m_objectDetector`: オブジェクト検出器のユニークポインタ。
 *   - `m_objectTracker`: オブジェクトトラッカーのユニークポインタ。
 *   - `m_frameIndex`: フレームインデックス。検出を正しい位置で生成するために使用される。
 *   - `m_previousFrameWidth`, `m_previousFrameHeight`: フレームサイズの変更をチェックするために使われる。
 */
class DeviceAgent: public nx::sdk::analytics::ConsumingDeviceAgent
{
public:
    using MetadataPacketList = std::vector<nx::sdk::Ptr<nx::sdk::analytics::IMetadataPacket>>;

public:
    /**
     * コンストラクタ
     *
     * @param deviceInfo デバイス情報
     * @param pluginHomeDir プラグインホームディレクトリのパス
     */
    DeviceAgent(
        const nx::sdk::IDeviceInfo* deviceInfo,
        std::filesystem::path pluginHomeDir);

    /**
     * デストラクタ
     */
    virtual ~DeviceAgent() override;

protected:
    /**
     * エージェントのマニフェストを返すメソッド
     *
     * @return マニフェスト文字列
     */
    virtual std::string manifestString() const override;

    /**
     * 非圧縮ビデオフレームを受け取り、処理するメソッド
     *
     * @param videoFrame 非圧縮ビデオフレーム
     * @return 成功した場合はtrue、失敗した場合はfalse
     */
    virtual bool pushUncompressedVideoFrame(
        const nx::sdk::analytics::IUncompressedVideoFrame* videoFrame) override;

    /**
     * 必要なメタデータタイプを設定するメソッド
     *
     * @param outValue 結果の出力用
     * @param neededMetadataTypes 必要なメタデータタイプ
     */
    virtual void doSetNeededMetadataTypes(
        nx::sdk::Result<void>* outValue,
        const nx::sdk::analytics::IMetadataTypes* neededMetadataTypes) override;

private:
    /**
     * フレームのサイズ変更時にオブジェクトトラッカーを再初期化するメソッド
     *
     * @param frame フレームデータ
     */
    void reinitializeObjectTrackerOnFrameSizeChanges(const Frame& frame);

    /**
     * 検出結果をオブジェクトメタデータパケットに変換するメソッド
     *
     * @param detections 検出結果のリスト
     * @param timestampUs タイムスタンプ（マイクロ秒単位）
     * @return メタデータパケット
     */
    nx::sdk::Ptr<nx::sdk::analytics::ObjectMetadataPacket> detectionsToObjectMetadataPacket(
        const DetectionList& detections,
        int64_t timestampUs);

    /**
     * イベントをイベントメタデータパケットのリストに変換するメソッド
     *
     * @param events イベントのリスト
     * @param timestampUs タイムスタンプ（マイクロ秒単位）
     * @return メタデータパケットのリスト
     */
    MetadataPacketList eventsToEventMetadataPacketList(
        const EventList& events,
        int64_t timestampUs);

    /**
     * ビデオフレームを処理するメソッド
     *
     * @param videoFrame 非圧縮ビデオフレーム
     * @return メタデータパケットのリスト
     */
    MetadataPacketList processFrame(
        const nx::sdk::analytics::IUncompressedVideoFrame* videoFrame);

private:
    const std::string kPersonObjectType = "nx.base.Person";
    const std::string kCatObjectType = "nx.base.Cat";
    const std::string kDogObjectType = "nx.base.Dog";

    const std::string kDetectionEventType = "sample.opencv_object_detection.detection";
    const std::string kDetectionEventCaptionSuffix = " detected";
    const std::string kDetectionEventDescriptionSuffix = " detected";

    const std::string kProlongedDetectionEventType =
        "sample.opencv_object_detection.prolongedDetection";

    /** Should work on modern PCs. */
    static constexpr int kDetectionFramePeriod = 2;

private:
    bool m_terminated = false;
    bool m_terminatedPrevious = false;
    const std::unique_ptr<ObjectDetector> m_objectDetector; // オブジェクト検出器
    std::unique_ptr<ObjectTracker> m_objectTracker; // オブジェクトトラッカー
    int m_frameIndex = 0; /**< 検出を正しい位置で生成するために使用されるフレームインデックス */

    // Used for checking whether the frame size changed, and for reinitializing the tracker.
    int m_previousFrameWidth = 0; // 前回のフレーム幅
    int m_previousFrameHeight = 0; // 前回のフレーム高さ
};

} // namespace opencv_object_detection
} // namespace vms_server_plugins
} // namespace sample_company