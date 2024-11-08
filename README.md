# vms_plugin_dev
本リポジトリに関して
* MetadataSDK（metadata_sdkフォルダ）はNX VMSのもののため、SK VMSの環境で使用するプラグインをビルドする場合はSK VMS用のMetadataSDKに差し替えて下さい
* srcフォルダに配置されているソースは、以下のGitに格納されているサンプルです。
　https://github.com/networkoptix/nx_open_integrations.git
　https://github.com/networkoptix/nx_open_integrations/tree/master/cpp/vms_server_plugins/opencv_object_detection_analytics_plugin/step5

## 環境構築
### DockerでUbuntu用のプラグインを作成する場合
```
PS C:\***\vms_plugin_dev> docker-compose up --build -d
```

### Windows用のプラグインを作成する場合
前提として

* Visual Studio 2022. がインストールされている
* Python3がインストールされている
* cmake、およびpythonまでのPATHが環境変数で指定されている

Visual Studio 2022のcmakeパス
```
  C:\Program Files\Microsoft Visual Studio\2022\Professional\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin
```

以下Power Shellで実行することを前提に記載する

pythonの仮想環境作成
```
PS C:\***\vms_plugin_dev> python -m venv .\venv
PS C:\***\vms_plugin_dev> .\venv\Scripts\activate.ps1
```
コンソールの表示が以下のようになっていること

(venv) PS C:\\***>

OpenCVを私用する場合はconan（pythonのパッケージ）が必要となるためconanを
仮想環境にconanのインストール
```
(venv) PS C:\***\vms_plugin_dev> pip install conan==1.61.0
```
ただし、これはサンプルに準じているためその他の方法で実装している場合は実装に合わせてください。

## ビルド
### Dockerの場合
```
PS C:\***\vms_plugin_dev> docker exec vms_plugin_dev bash -c './script/build.sh'
```

ビルドの結果として buildフォルダ配下に以下のファイルが作成されます。
```
.\build\libopencv_object_detection_analytics_plugin.so
.\build\MobileNetSSD.caffemodel
.\build\MobileNetSSD.prototxt
```


### Windows用の場合
```
(venv) PS C:\***\vms_plugin_dev> cmake -DCMAKE_BUILD_TYPE=Release -DmetadataSdkDir=metadata_sdk -B .\build
(venv) PS C:\***\vms_plugin_dev> cmake --build .\build --target ALL_BUILD --config Release
```
*C:\\***の部分はフルパス

ビルドの結果として buildフォルダ配下に以下のファイルが作成されます。
```
.\build\Release\nx_sdk.lib
.\build\Release\opencv_object_detection_analytics_plugin.dll
.\build\Release\opencv_object_detection_analytics_plugin.exp
.\build\Release\opencv_object_detection_analytics_plugin.lib
.\build\MobileNetSSD.caffemodel
.\build\MobileNetSSD.prototxt
```

## ファイル内容の要約

### 1. `object_tracker_utils.h`
- **概要**: オブジェクト追跡システムのユーティリティ関数とクラスを提供します。
- **内容**:
    - `IdMapper` クラス: トラッカーからの整数IDをUUIDに変換
    - 検出結果を変換する関数群

### 2. `engine.h`
- **概要**: プラグインのエンジン部分に関連する機能を定義
- **内容**: オブジェクト検出や追跡のインターフェース

### 3. `plugin.h`
- **概要**: プラグイン全体のヘッダーファイル
- **内容**: プラグインの初期化、設定、エントリーポイントに関連する宣言

### 4. `object_detector.h`
- **概要**: オブジェクト検出器のヘッダーファイル
- **内容**: モデルの読み込み、初期化、オブジェクト検出の実行方法を提供する `ObjectDetector` クラス

### 5. `object_tracker.cpp`
- **概要**: オブジェクトの追跡ロジックを実装
- **内容**: 具体的な追跡アルゴリズムや処理内容

### 6. `event.h`
- **概要**: イベントに関連するクラスや構造体の宣言
- **内容**: 特定のイベントが発生した際のハンドリング方法

### 7. `detection.cpp`
- **概要**: オブジェクト検出に関連する具体的な処理やアルゴリズムを実装
- **内容**: `Detection` クラスや関連する関数

### 8. `frame.h`
- **概要**: フレームデータを扱うクラスや関数の提供
- **内容**: 入力ビデオフレームや画像フレームを表現するデータ構造

### 9. `exceptions.h`
- **概要**: プラグイン内で使用される例外クラスを定義
- **内容**: 具体的なエラー状況に対応したカスタム例外

### 10. `device_agent.h`
- **概要**: デバイスエージェントに関連する機能を宣言
- **内容**: デバイスとの通信や操作を扱うクラス

### 11. `device_agent.cpp`
- **概要**: デバイスエージェントに関連する実装
- **内容**: `device_agent.h` で宣言されたクラスや関数の具体的な処理

### 12. `plugin.cpp`
- **概要**: プラグイン全体の実装
- **内容**: プラグインのエントリーポイントや主要なロジック

### 13. `detection.h`
- **概要**: オブジェクト検出に関連するクラスや関数を宣言
- **内容**: 検出結果を保持するデータ構造やそれを処理する関数

### 14. `object_tracker.h`
- **概要**: オブジェクト追跡に関連するクラスや関数を提供
- **内容**: 追跡アルゴリズムやデータ構造

### 15. `engine.cpp`
- **概要**: プラグインのエンジン部分のロジックを実装
- **内容**: `engine.h` で宣言された機能の具体的な処理

### 16. `object_detector.cpp`
- **概要**: オブジェクト検出機能の具体的な実装
- **内容**: モデルの読み込み、オブジェクト検出の実行、エラーハンドリング

### 17. `object_tracker_utils.cpp`
- **概要**: オブジェクト追跡システムのユーティリティ関数を実装
- **内容**: `object_tracker_utils.h` で宣言された関数やクラスの実際の処理内容

### 18. `geometry.h`
- **概要**: ジオメトリに関連するクラスや関数を提供
- **内容**: 画像処理やオブジェクト検出に関連するジオメトリ情報のデータ構造や関数