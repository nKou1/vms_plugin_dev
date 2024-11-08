// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#pragma once

#include <cstdint>
#include <string>

namespace sample_company {
namespace vms_server_plugins {
namespace opencv_object_detection {

/**
 * 概要
 *
 * `EventType` 列挙型と `Event` 構造体は、オブジェクト検出に関連するイベント情報を表現しています。
 *
 * 説明
 *
 * - **EventType 列挙型**
 *   - 検出開始 (`detection_started`)
 *   - 検出終了 (`detection_finished`)
 *   - オブジェクト検出 (`object_detected`)
 *
 * - **Event 構造体**
 *   - `eventType`: イベントの種類を表すフィールド。
 *   - `timestampUs`: イベントの発生時刻（マイクロ秒単位）。
 *   - `classLabel`: 検出されたオブジェクトのクラスラベル。
 */

/**
 * オブジェクト検出に関連するイベントの種類を定義する列挙型
 */
enum class EventType
{
    detection_started, // 検出開始
    detection_finished, // 検出終了
    object_detected // オブジェクト検出
};

/**
 * オブジェクト検出に関連するイベントの情報を格納する構造体
 */
struct Event
{
    const EventType eventType; // イベントの種類
    const int64_t timestampUs; // イベントの発生時刻 (マイクロ秒単位)
    const std::string classLabel; // 検出されたオブジェクトのクラスラベル
};

} // namespace opencv_object_detection
} // namespace vms_server_plugins
} // namespace sample_company