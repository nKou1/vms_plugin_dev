// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#include "detection.h"

namespace sample_company {
namespace vms_server_plugins {
namespace opencv_object_detection {

// MobileNet SSDモデル（VOCデータセット）のクラスラベル
const std::vector<std::string> kClasses{
    "background", "aeroplane", "bicycle", "bird", "boat", "bottle", "bus", "car", "cat",
    "chair", "cow", "dining table", "dog", "horse", "motorbike", "person", "potted plant",
    "sheep", "sofa", "train", "tv monitor"
};

// 検出対象のクラスラベル
const std::vector<std::string> kClassesToDetect{"cat", "dog", "person"};

// 概要
//
// このファイルは、MobileNet SSDモデルを用いたオブジェクト検出のためのクラスラベルを定義しています。主な内容は以下の通りです:
//
// 1. **クラスラベル**
//   - `kClasses`: MobileNet SSDモデルのVOCデータセットに対応する全クラスラベルを格納。
//   - `kClassesToDetect`: 検出対象のクラスラベルのみを格納。「cat」、「dog」、「person」が対象。
//   - `kClassesToDetectPluralCapitalized`: 検出対象のクラスラベルを複数形および大文字で設定したマッピング。例えば、「cat」は「Cats」、「dog」は「Dogs」となります。

// 検出対象のクラスラベルを複数形および大文字で設定したマップ
const std::map<std::string, std::string> kClassesToDetectPluralCapitalized{
    {"cat", "Cats"}, {"dog", "Dogs"}, {"person", "People"}};

} // namespace opencv_object_detection
} // namespace vms_server_plugins
} // namespace sample_company