// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#include "object_tracker_utils.h"

#include "geometry.h"

namespace sample_company {
namespace vms_server_plugins {
namespace opencv_object_detection {

using namespace cv;
using namespace cv::detail::tracking::tbm;

using namespace nx::sdk;

/**
 * 概要
 *
 * `object_tracker_utils.cpp` には、オブジェクト追跡システムのユーティリティ関数とクラスが含まれています。これらは、オブジェクト ID のマッピング、検出データの変換、および追跡データの操作を支援します。
 *
 * 説明
 *
 * - **クラス**
 *   - `IdMapper`: オブジェクト検出IDと追跡IDを管理するクラス。
 *
 * - **関数**
 *   - `convertDetectionsToTrackedObjects`: 検出結果を OpenCV の `TrackedObjects` フォーマットに変換。
 *   - `convertTrackedObjectToDetection`: `TrackedObject` を内部検出データ形式に変換。
 *   - `convertTrackedObjectsToDetections`: `TrackedObjects` を内部検出データ形式に変換。
 *   - `extractDetectionList`: 内部検出データから検出リストを抽出。
 */

/**
 * オブジェクトIDをマッピングするためのクラス。
 */
Uuid IdMapper::get(int64_t id)
{
    const auto it = m_map.find(id);
    if (it == m_map.end())
    {
        Uuid result = UuidHelper::randomUuid();
        m_map[id] = result;
        return result;
    }
    return it->second;
}

/**
 * 指定されたID以外のすべてのIDを削除します。
 *
 * @param idsToKeep 残すべきIDの集合。
 */
void IdMapper::removeAllExcept(const std::set<Uuid>& idsToKeep)
{
    for (auto it = m_map.begin(); it != m_map.end(); )
    {
        if (idsToKeep.find(it->second) == idsToKeep.end())
            it = m_map.erase(it);
        else
            ++it;
    }
}

/**
 * 検出結果を`opencv::tbm`形式の追跡オブジェクトに変換し、classLabelsを保持します。
 *
 * @param frame 入力フレームデータ。
 * @param detections 検出結果のリスト。
 * @param inOutClassLabels クラスラベルのマップ（入出力）。
 * @return `TrackedObjects` のリスト。
 */
TrackedObjects convertDetectionsToTrackedObjects(
    const Frame& frame,
    const DetectionList& detections,
    ClassLabelMap* inOutClassLabels)
{
    TrackedObjects result;

    for (const std::shared_ptr<Detection>& detection: detections)
    {
        const cv::Rect cvRect = nxRectToCvRect(
            detection->boundingBox,
            frame.width,
            frame.height);

        inOutClassLabels->insert(std::make_pair(CompositeDetectionId{
            frame.index,
            cvRect},
            detection->classLabel));

        result.push_back(TrackedObject(
            cvRect,
            detection->confidence,
            (int) frame.index,
            /*object_id*/ -1)); //< Placeholder, to be filled in ObjectTracker::process().
    }

    return result;
}

/**
 * `tbm`形式の検出結果を内部検出データ形式に変換し、classLabelsを復元します。
 *
 * @param frame 入力フレームデータ。
 * @param trackedDetection 追跡された検出オブジェクト。
 * @param classLabel クラスラベル。
 * @param idMapper IDマッパーインスタンス。
 * @return 内部検出データの共有ポインタ。
 */
std::shared_ptr<DetectionInternal> convertTrackedObjectToDetection(
    const Frame& frame,
    const TrackedObject& trackedDetection,
    const std::string& classLabel,
    IdMapper* idMapper)
{
    auto detection = std::make_shared<Detection>(Detection{
        /*boundingBox*/ cvRectToNxRect(trackedDetection.rect, frame.width, frame.height),
        classLabel,
        (float) trackedDetection.confidence,
        /*trackId*/ idMapper->get(trackedDetection.object_id)});
    return std::make_shared<DetectionInternal>(DetectionInternal{
        detection,
        trackedDetection.object_id,
    });
}

/**
 * `opencv::tbm`形式の検出結果を内部検出データ形式に変換し、classLabelsを復元します。
 *
 * @param frame 入力フレームデータ。
 * @param trackedDetections 追跡された検出オブジェクトのリスト。
 * @param classLabels クラスラベルのマップ。
 * @param idMapper IDマッパーインスタンス。
 * @return 内部検出データのリスト。
 */
DetectionInternalList convertTrackedObjectsToDetections(
    const Frame& frame,
    const TrackedObjects& trackedDetections,
    const ClassLabelMap& classLabels,
    IdMapper* idMapper)
{
    DetectionInternalList result;
    for (const cv::detail::tracking::tbm::TrackedObject& trackedDetection: trackedDetections)
    {
        const std::string classLabel = classLabels.at({
            frame.index,
            trackedDetection.rect});
        result.push_back(convertTrackedObjectToDetection(
            frame,
            trackedDetection,
            classLabel,
            idMapper));
    }

    return result;
}

/**
 * 内部検出データから検出リストを抽出します。
 *
 * @param detectionsInternal 内部検出データのリスト。
 * @return 検出リスト。
 */
DetectionList extractDetectionList(const DetectionInternalList& detectionsInternal)
{
    DetectionList result;
    for (const std::shared_ptr<DetectionInternal>& detection: detectionsInternal)
        result.push_back(detection->detection);
    return result;
}

} // namespace opencv_object_detection
} // namespace vms_server_plugins
} // namespace sample_company