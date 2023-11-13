# vms_plugin_dev
本リポジトリに関して
* MetadataSDK（metadata_sdkフォルダ）はNX VMSのもののため、SK VMSの環境で使用するプラグインをビルドする場合はSK VMS用のMetadataSDKに差し替えて下さい
* srcフォルダに配置されているソースは、以下のGitに格納されているサンプルです。
　https://github.com/networkoptix/nx_open_integrations.git
　https://github.com/networkoptix/nx_open_integrations/tree/master/cpp/vms_server_plugins/opencv_object_detection_analytics_plugin/step5

## 環境構築
### 共通
SDKをダウンロードして./metadata_sdkに展開

参照（以下のリンク先よりダウンロードしてください）
* SK VMS SDK：https://skcloud.systemk.co.jp/download/sdk
* Nx VMS SDK：https://meta.nxvms.com/download/sdk

### DockerでUbuntu用のプラグインを作成する場合
```
PS C:\***\vms_plugin_dev> docker-compose up --builld -d
```

### Windows用のプラグインを作成する場合
前提として

* Visual Studio 2022. がインストールされている
* Python3がインストールされている
* cmake、およびpythonまでのPATHが環境変数で指定されている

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
(venv) PS C:\***\vms_plugin_dev> cmake -DCMAKE_BUILD_TYPE=Release -DmetadataSdkDir=metadata_sdk  -B .\build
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


