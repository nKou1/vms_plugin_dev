// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#include "engine.h"

#include "device_agent.h"

namespace sample_company {
namespace vms_server_plugins {
namespace opencv_object_detection {

using namespace nx::sdk;
using namespace nx::sdk::analytics;

/**
 * 概要
 *
 * `Engine` クラスは、オブジェクト検出プラグインの中核となる部分です。主な役割は、デバイスエージェントの管理と、
 * サーバーから要求されるマニフェスト情報の提供です。
 *
 * 説明
 *
 * - **コンストラクタ**
 *   - `Engine`: プラグインホームディレクトリを受け取り、エンジンを初期化します。
 *
 * - **デストラクタ**
 *   - `~Engine`: デストラクタ。
 *
 * - **メソッド**
 *   - `doObtainDeviceAgent`: サーバーがカメラとのビデオ接続を開いたときに呼び出され、デバイスエージェントを提供します。
 *   - `manifestString`: プラグインのマニフェスト情報をJSON形式で返します。このマニフェストは、サーバーに特定のビデオフォーマットを要求する役割を果たします。
 */
Engine::Engine(std::filesystem::path pluginHomeDir):
    // DeviceAgentヘルパークラスのコンストラクタを呼び出し、エラーレポートを標準エラー出力に出力するように設定
    nx::sdk::analytics::Engine(/*enableOutput*/ true),
    m_pluginHomeDir(pluginHomeDir)
{
}

Engine::~Engine()
{
}

/**
 * サーバーがこのプラグインを有効にしたカメラに対してビデオ接続を開いたときに呼び出されるメソッド
 *
 * @param outResult 結果（成功ならばIDeviceAgentオブジェクト、エラー情報）
 * @param deviceInfo デバイスに関する情報（ID、ベンダー、モデルなど）
 */
void Engine::doObtainDeviceAgent(Result<IDeviceAgent*>* outResult, const IDeviceInfo* deviceInfo)
{
    // DeviceAgentオブジェクトを生成し、結果に設定する
    *outResult = new DeviceAgent(deviceInfo, m_pluginHomeDir);
}

/**
 * マニフェスト情報をJSON形式で返すメソッド
 *
 * @return JSON形式のマニフェスト文字列
 */
std::string Engine::manifestString() const
{
    // サーバーに対して、OpenCVのネイティブフォーマットであるBGR形式の非圧縮ビデオフレームを提供するよう要求する
    return /*suppress newline*/ 1 + R"json(
{
    "capabilities": "needUncompressedVideoFrames_bgr"
}
)json";
}

} // namespace opencv_object_detection
} // namespace vms_server_plugins
} // namespace sample_company