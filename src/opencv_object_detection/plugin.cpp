// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#include "plugin.h"

#include "engine.h"

namespace sample_company {
namespace vms_server_plugins {
namespace opencv_object_detection {

using namespace nx::sdk;
using namespace nx::sdk::analytics;

/**
 * 概要
 *
 * `plugin.cpp` は、OpenCVに基づいたオブジェクト検出と追跡のためのプラグインの実装を提供します。エンジンの生成とプラグインのマニフェストに関する詳細を含みます。
 *
 * 説明
 *
 * - **クラス**
 *   - `Plugin`: プラグイン全体のエントリーポイントとなるクラス。
 *
 * - **関数**
 *   - `doObtainEngine`: エンジンを取得する内部メソッド。
 *   - `manifestString`: プラグインのメタデータをJSON形式で返すメソッド。
 *   - `createNxPlugin`: Cリンクによってプラグインをインスタンス化する関数。
 */

/**
 * 内部エンジンを取得するためのメソッド。
 *
 * @return エンジンのインスタンス。このインスタンスはプラグインのホームディレクトリを使用します。
 */
Result<IEngine*> Plugin::doObtainEngine()
{
    const auto utilityProvider = this->utilityProvider();
    const std::filesystem::path pluginHomeDir = utilityProvider->homeDir();
    return new Engine(pluginHomeDir);
}

/**
 * 特定の構造を持つ JSON を返します。このメタデータはコンパイル時に知られていない値を含むことができます。
 *
 * - id: プラグインのユニーク識別子。形式は "{vendor_id}.{plugin_id}"。
 * - name: プラグインの人間が読める短い名前。
 * - description: プラグインの説明を数文で記述。
 * - version: プラグインのバージョン。
 * - vendor: プラグイン作成者の名前。
 *
 * @return プラグインのマニフェストを表す JSON 文字列。
 */
std::string Plugin::manifestString() const
{
    return /*suppress newline*/ 1 + R"json(
{
    "id": "sample.opencv_object_detection",
    "name": "OpenCV object detection",
    "description": ")json"
        "This plugin is for object detection and tracking. It's based on OpenCV."
        R"json(",
    "version": "1.0.0",
    "vendor": "Sample Inc."
}
)json";
}

/**
 * サーバーによってプラグインオブジェクトをインスタンス化するために呼び出されます。
 *
 * サーバーは C リンクを要求します。これによりプラグイン動的ライブラリのエクスポートテーブルで
 * C++ の名前修飾が行われません。そのため、任意の言語やコンパイラでプラグインを書きやすくなります。
 *
 * @return プラグインのインスタンス。サーバーが releaseRef() を呼び出すとオブジェクトは解放されます。
 */
extern "C" NX_PLUGIN_API nx::sdk::IPlugin* createNxPlugin()
{
    // オブジェクトはサーバーが releaseRef() を呼び出したときに解放されます。
    return new Plugin();
}

} // namespace opencv_object_detection
} // namespace vms_server_plugins
} // namespace sample_company