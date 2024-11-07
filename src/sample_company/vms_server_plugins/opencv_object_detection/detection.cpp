// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#include "detection.h"

namespace sample_company {
    namespace vms_server_plugins {
        namespace opencv_object_detection {

            // ResNet-50モデル（ImageNetデータセット）のクラスラベル
            const std::vector<std::string> kClasses{
                "tench", "goldfish", "great white shark", "tiger shark", "hammerhead shark",
                "electric ray", "stingray", "cock", "hen", "ostrich", "person" // 追加のクラスラベル
            };

            // 検出対象として設定するクラス
            const std::vector<std::string> kClassesToDetect{"tench", "goldfish", "great white shark", "person"};

            // 検出対象クラスとそれらの複数形の対応表
            const std::map<std::string, std::string> kClassesToDetectPluralCapitalized{
        {"tench", "Tenches"}, {"goldfish", "Goldfishes"}, {"great white shark", "Great White Sharks"},
        {"person", "People"}
            };

        } // namespace opencv_object_detection
    } // namespace vms_server_plugins
} // namespace sample_company