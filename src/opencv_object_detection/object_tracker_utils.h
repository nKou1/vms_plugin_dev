// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#pragma once

#include <map>
#include <memory>
#include <set>

#include <opencv2/tracking/tracking_by_matching.hpp>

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
 * `object_tracker_utils.h` は、オブジェクト追跡システムのユーティリティ関数とクラスのヘッダーを提供します。具体的には、IDのマッピング、検出結果の変換、および検出リストの操作を支援します。
 *
 * 説明
 *
 * - **クラス**
 *   - `IdMapper`: トラッカーからの整数IDをサーバーで必要となるUUIDに変換するクラス。
 *
 * - **構造体**
 *   - `DetectionInternal`: 内部使用の検出データを保持する構造体。
 *   - `CompositeDetectionId`: フレームインデックスとバウンディングボックスの組み合わせを表す構造体。
 *
 * - **型定義**
 *   - `DetectionInternalList`: 内部検出データのリスト型。
 *   - `ClassLabelMap`: `CompositeDetectionId`をキーとし、クラスラベルを値とするマップ型。
 *
 * - **関数**
 *   - `convertDetectionsToTrackedObjects`: 検出結果を追跡オブジェクトに変換する関数。
 *   - `convertTrackedObjectToDetection`: 追跡オブジェクトを内部検出データ形式に変換する関数。
 *   - `convertTrackedObjectsToDetections`: 追跡オブジェクトを内部検出データリストに変換する関数。
 *   - `extractDetectionList`: 内部検出データリストから検出リストを抽出する関数。
 */

/**
 * トラッカーからの整数IDをサーバーで必要となるUUIDに変換するクラス。
 */
class IdMapper
{
public:
    nx::sdk::Uuid get(int64_t id);
    void removeAllExcept(const std::set<nx::sdk::Uuid>& idsToKeep);

private:
    std::map<int64_t, nx::sdk::Uuid> m_map;
};

/**
 * 内部使用の検出データを保持する構造体。
 */
struct DetectionInternal
{
    std::shared_ptr<Detection> detection; // 検出データの共有ポインタ。
    int64_t cvTrackId; // OpenCVトラックID。
};

using DetectionInternalList = std::vector<std::shared_ptr<DetectionInternal>>;

/**
 * フレームインデックスとバウンディングボックスの組み合わせを表す構造体。
 */
struct CompositeDetectionId
{
    const int64_t frameIndex; // フレームインデックス。
    const cv::Rect rect;      // バウンディングボックス。
};

using ClassLabelMap = std::map<const CompositeDetectionId, std::string>;

/**
 * 検出結果を追跡オブジェクトに変換し、クラスラベルを保持します。
 *
 * @param frame 入力フレーム。
 * @param detections 検出結果リスト。
 * @param inOutClassLabels クラスラベルのマップ（入出力）。
 * @return 追跡オブジェクトのリスト。
 */
cv::detail::tracking::tbm::TrackedObjects convertDetectionsToTrackedObjects(
    const Frame& frame,
    const DetectionList& detections,
    ClassLabelMap* inOutClassLabels);

/**
 * 追跡オブジェクトを内部検出データ形式に変換し、クラスラベルを復元します。
 *
 * @param frame 入力フレーム。
 * @param trackedDetection 追跡された検出オブジェクト。
 * @param classLabel クラスラベル。
 * @param idMapper IDマッパーインスタンス。
 * @return 内部検出データの共有ポインタ。
 */
std::shared_ptr<DetectionInternal> convertTrackedObjectToDetection(
    const Frame& frame,
    const cv::detail::tracking::tbm::TrackedObject& trackedDetection,
    const std::string& classLabel,
    IdMapper* idMapper);

/**
 * 追跡オブジェクトを内部検出データリストに変換し、クラスラベルを復元します。
 *
 * @param frame 入力フレーム。
 * @param trackedDetections 追跡された検出オブジェクトのリスト。
 * @param classLabels クラスラベルのマップ。
 * @param idMapper IDマッパーインスタンス。
 * @return 内部検出データリスト。
 */
DetectionInternalList convertTrackedObjectsToDetections(
    const Frame& frame,
    const cv::detail::tracking::tbm::TrackedObjects& trackedDetections,
    const ClassLabelMap& classLabels,
    IdMapper* idMapper);

/**
 * 内部検出データリストから検出リストを抽出します。
 *
 * @param detectionsInternal 内部検出データリスト。
 * @return 検出リスト。
 */
DetectionList extractDetectionList(const DetectionInternalList& detectionsInternal);

} // namespace opencv_object_detection
} // namespace vms_server_plugins
} // namespace sample_company

namespace std
{
/**
 * `CompositeDetectionId`のためのカスタム比較関数。
 */
template<> struct less<
    const sample_company::vms_server_plugins::opencv_object_detection::CompositeDetectionId>
{
    bool operator()(
        const sample_company::vms_server_plugins::opencv_object_detection::CompositeDetectionId&
        lhs,
        const sample_company::vms_server_plugins::opencv_object_detection::CompositeDetectionId&
        rhs) const
    {
        if (lhs.frameIndex != rhs.frameIndex)
            return lhs.frameIndex < rhs.frameIndex;
        if (lhs.rect.x != rhs.rect.x)
            return lhs.rect.x < rhs.rect.x;
        if (lhs.rect.y != rhs.rect.y)
            return lhs.rect.y < rhs.rect.y;
        if (lhs.rect.width != rhs.rect.width)
            return lhs.rect.width < rhs.rect.width;
        return lhs.rect.width < rhs.rect.width;
    }
};
}