// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#pragma once

#include <algorithm>
#include <map>

#include <opencv2/tracking/tracking_by_matching.hpp>

#include <nx/sdk/helpers/uuid_helper.h>
#include <nx/sdk/uuid.h>

#include "detection.h"
#include "frame.h"
#include "event.h"
#include "object_tracker_utils.h"

namespace sample_company {
namespace vms_server_plugins {
namespace opencv_object_detection {

/**
 * 概要
 *
 * `ObjectTracker` クラスは、高度なオブジェクト追跡を行うためのクラスです。このクラスは、フレーム内のオブジェクト検出と対応するイベント生成を管理します。
 *
 * 説明
 *
 * - **メソッド**
 *   - `run`: 入力フレームと検出結果を基にオブジェクト追跡を実行し結果を返すメソッド。
 *
 * - **内部構造体**
 *   - `Result`: 追跡の結果を保持する構造体で、検出結果とイベントリストを含む。
 *
 * - **内部クラス**
 *   - `Track`: 各オブジェクトの検出履歴を管理するクラス。
 */

using namespace std::chrono_literals;

using EventList = std::vector<std::shared_ptr<Event>>;

/**
 * `ObjectTracker` クラス定義
 */
class ObjectTracker
{
public:
    /**
     * 追跡結果を格納する構造体。
     */
    struct Result
    {
        DetectionList detections; // 検出されたオブジェクトのリスト。
        EventList events;         // 発生したイベントのリスト。
    };

public:
    /**
     * コンストラクタ。
     */
    ObjectTracker();

    /**
     * 入力フレームと検出結果を基にオブジェクト追跡を実行し、結果を返します。
     *
     * @param frame 入力フレームデータ。
     * @param detections 検出結果のリスト。
     * @return 追跡結果の構造体。
     */
    Result run(const Frame& frame, const DetectionList& detections);

private:
    class Track;

    /**
     * 指定されたタイムスタンプまでの検出終了イベントを生成します。
     *
     * @param timestampUs タイムスタンプ（マイクロ秒）。
     * @return 検出終了イベントのリスト。
     */
    EventList generateDetectionFinishedEvents(int64_t timestampUs);

    /**
     * 検出履歴を指定されたトラックにコピーします。
     *
     * @param frame 入力フレームデータ。
     * @param cvTrackId OpenCVトラックID。
     * @param track トラックオブジェクト。
     * @param classLabel クラスラベル。
     */
    void copyDetectionsHistoryToTrack(
        const Frame& frame,
        int64_t cvTrackId,
        Track* track,
        const std::string& classLabel) const;

    /**
     * 指定されたトラックIDに対応するトラックオブジェクトを取得または新規作成します。
     *
     * @param trackId トラックID。
     * @return トラックオブジェクトの共有ポインタ。
     */
    std::shared_ptr<Track> getOrCreateTrack(const nx::sdk::Uuid& trackId);

    /**
     * 内部検出結果を処理し、イベントを生成します。
     *
     * @param frame 入力フレームデータ。
     * @param detection 内部検出結果。
     * @return イベントのリスト。
     */
    EventList processDetection(
        const Frame& frame,
        const std::shared_ptr<DetectionInternal>& detection);

    /**
     * 内部検出結果リストを基にイベントを生成します。
     *
     * @param frame 入力フレームデータ。
     * @param detectionsInternal 内部検出結果のリスト。
     * @return イベントのリスト。
     */
    EventList generateEvents(
        const Frame& frame,
        const DetectionInternalList& detectionsInternal);

    /**
     * 入力フレームと検出結果を基にオブジェクト追跡を実行します（内部実装）。
     *
     * @param frame 入力フレームデータ。
     * @param detections 検出結果のリスト。
     * @return 追跡結果の構造体。
     */
    Result runImpl(
        const Frame& frame,
        const DetectionList& detections);

    /**
     * 忘れられたトラックに属するオブジェクトのIDをクリーンアップします。
     */
    void cleanupIds();

    /**
     * 忘れられたトラックをクリーンアップします。
     */
    void cleanupTracks();

    /**
     * 追跡データ全体をクリーンアップします。
     */
    void cleanup();

private:
    /**
     * OpenCVの`ITrackerByMatching`インターフェースによるトラッカー。
     */
    const cv::Ptr<cv::detail::tracking::tbm::ITrackerByMatching> m_tracker;

    /**
     * IDマッピングを管理するためのユニークポインタ。
     */
    const std::unique_ptr<IdMapper> m_idMapper{new IdMapper()};

    /**
     * トラックIDとトラックオブジェクトを格納するマップ。
     */
    std::map</*trackId*/ const nx::sdk::Uuid, /*track*/ std::shared_ptr<Track>> m_tracks;

    /**
     * クラスラベルと検出のアクティブ状態を管理するマップ。
     */
    std::map</*classLabel*/ const std::string, /*detectionActive*/ bool> m_detectionActive;
};

} // namespace opencv_object_detection
} // namespace vms_server_plugins
} // namespace sample_company