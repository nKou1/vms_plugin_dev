// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#pragma once

#include <map>
#include <memory>
#include <vector>
#include <string>

#include <nx/sdk/analytics/rect.h>
#include <nx/sdk/uuid.h>

namespace sample_company {
namespace vms_server_plugins {
namespace opencv_object_detection {

// MobileNet SSDモデル（VOCデータセット）のクラスラベルの定義
extern const std::vector<std::string> kClasses; // 利用可能な全クラスラベル
extern const std::vector<std::string> kClassesToDetect; // 検出対象のクラスラベル
extern const std::map<std::string, std::string> kClassesToDetectPluralCapitalized; // 検出対象のクラスラベルの複数形および大文字でのマッピング

/**
 * 概要
 *
 * このファイルはOpenCVを用いたオブジェクト検出のための構造体と定数を定義しています。主な内容は以下の通りです:
 *
 * 1. **定数**
 *   - `kClasses`: 利用可能な全クラスラベルを格納。MobileNet SSDモデルのVOCデータセットに対応。
 *   - `kClassesToDetect`: 検出対象のクラスラベルのみを格納。
 *   - `kClassesToDetectPluralCapitalized`: 検出対象のクラスラベルの複数形および大文字でのマッピングを格納。
 *
 * 2. **構造体**
 *   - `Detection`: オブジェクトの検出結果を表す構造体。各フィールドは以下の通りです。
 *     - `boundingBox`: 検出ボックスの位置とサイズを格納する`nx::sdk::analytics::Rect`オブジェクト。
 *     - `classLabel`: 検出されたオブジェクトのクラスラベル。
 *     - `confidence`: 検出の信頼度を示すフロート値。
 *     - `trackId`: トラッキングIDを示す`nx::sdk::Uuid`オブジェクト。
 *
 * 3. **型定義**
 *   - `DetectionList`: 複数の検出結果を格納するリストの型定義。`std::vector<std::shared_ptr<Detection>>`として定義されています。
 */

/**
 * 検出結果の情報を格納する構造体（各フレームごとに1つのボックスを持つ）
 */
struct Detection
{
    const nx::sdk::analytics::Rect boundingBox; // 検出ボックスの位置とサイズ
    const std::string classLabel; // クラスラベル
    const float confidence; // 検出の信頼度
    const nx::sdk::Uuid trackId; // トラッキングID
};

// 複数の検出結果を格納するリストの型定義
using DetectionList = std::vector<std::shared_ptr<Detection>>;

} // namespace opencv_object_detection
} // namespace vms_server_plugins
} // namespace sample_company