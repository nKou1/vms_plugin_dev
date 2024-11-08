// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#pragma once

#include <filesystem>

#include <nx/sdk/analytics/helpers/plugin.h>
#include <nx/sdk/analytics/helpers/engine.h>
#include <nx/sdk/analytics/i_uncompressed_video_frame.h>

namespace sample_company {
namespace vms_server_plugins {
namespace opencv_object_detection {

/**
 * 概要
 *
 * `Engine` クラスは、プラグインの中心的なエンジンクラスです。このクラスは、プラグインの初期化、デバイスエージェントの作成、
 * 及びプラグインのマニフェスト情報を提供する役割を担っています。
 *
 * 説明
 *
 * - **コンストラクタ**
 *   - `Engine`: プラグインのホームディレクトリを引数に取り、エンジンを初期化します。
 *
 * - **デストラクタ**
 *   - `~Engine`: エンジンのデストラクタ。
 *
 * - **メソッド**
 *   - `manifestString`: プラグインのマニフェスト情報をJSON形式で返します。この情報はサーバーに必要なビデオフレーム形式を伝えるために使用されます。
 *   - `doObtainDeviceAgent`: サーバーがデバイスエージェントを要求したときに呼び出され、エージェントを提供します。
 */
class Engine: public nx::sdk::analytics::Engine
{
public:
    /**
     * コンストラクタ
     *
     * @param pluginHomeDir プラグインのホームディレクトリのパス
     */
    explicit Engine(std::filesystem::path pluginHomeDir);

    /**
     * デストラクタ
     */
    virtual ~Engine() override;

protected:
    /**
     * プラグインのマニフェスト情報をJSON形式で返すメソッド
     *
     * @return JSON形式のマニフェスト文字列
     */
    virtual std::string manifestString() const override;

    /**
     * サーバーがデバイスエージェントを要求したときに呼び出されるメソッド
     *
     * @param outResult 結果（成功ならばIDeviceAgentオブジェクト、エラー情報）
     * @param deviceInfo デバイスに関する情報（ID、ベンダー、モデルなど）
     */
    virtual void doObtainDeviceAgent(
        nx::sdk::Result<nx::sdk::analytics::IDeviceAgent*>* outResult,
        const nx::sdk::IDeviceInfo* deviceInfo) override;

private:
    std::filesystem::path m_pluginHomeDir; // プラグインのホームディレクトリのパス
};

} // namespace opencv_object_detection
} // namespace vms_server_plugins
} // namespace sample_company