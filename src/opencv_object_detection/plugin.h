// Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

#pragma once

#include <nx/sdk/analytics/helpers/plugin.h>
#include <nx/sdk/analytics/i_engine.h>

namespace sample_company {
namespace vms_server_plugins {
namespace opencv_object_detection {

/**
 * 概要
 *
 * `plugin.h` は、OpenCVに基づくオブジェクト検出と追跡のためのプラグインのヘッダーファイルです。このファイルでは、プラグインエンジンの生成とプラグインのメタデータ取得のためのメソッドを持つ `Plugin` クラスを定義します。
 *
 * 説明
 *
 * - **クラス**
 *   - `Plugin`: VMSサーバープラグインのエントリーポイントとなるクラス。nx::sdk::analytics::Plugin を継承します。
 *
 * - **関数**
 *   - `doObtainEngine`: プラグインエンジンを取得するメソッド。オーバーライドされます。
 *   - `manifestString`: プラグインのメタデータをJSON形式で返すメソッド。オーバーライドされます。
 */

/**
 * VMSサーバープラグインのエントリーポイントとなるクラス。
 * このクラスは nx::sdk::analytics::Plugin を継承し、オブジェクト検出と追跡のためのエンジンを提供します。
 */
class Plugin: public nx::sdk::analytics::Plugin
{
protected:
    /**
     * プラグインエンジンを取得するためのメソッド。
     * このメソッドは nx::sdk::analytics::Plugin からオーバーライドされます。
     *
     * @return プラグインエンジンのインスタンス。
     */
    virtual nx::sdk::Result<nx::sdk::analytics::IEngine*> doObtainEngine() override;

    /**
     * プラグインのメタデータをJSON形式で返すメソッド。
     * このメソッドは nx::sdk::analytics::Plugin からオーバーライドされます。
     *
     * @return プラグインのメタデータを含むJSON文字列。
     */
    virtual std::string manifestString() const override;
};

} // namespace opencv_object_detection
} // namespace vms_server_plugins
} // namespace sample_company