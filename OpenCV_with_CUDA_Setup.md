# OpenCV with CUDA Setup on Jetson AGX Xavier

このドキュメントは、Jetson AGX XavierでCUDAが有効なOpenCVをソースからビルドする手順を示します。

## 前提条件
Jetson AGX Xavierに適切なJetPackがインストールされていることを確認してください（CUDA、cuDNN、TensorRTが含まれている必要があります）。

## 手順

### 1. 必要なパッケージのインストール
以下のコマンドでビルドに必要なパッケージをインストールします。

```bash
sudo apt update
sudo apt install -y build-essential cmake git libgtk2.0-dev pkg-config \
    libavcodec-dev libavformat-dev libswscale-dev python3-dev python3-numpy \
    libtbb2 libtbb-dev
```

### ２. OpenCVのソースコードを取得
OpenCVのリポジトリと追加モジュール(opencv_contrib)をGitHubからクローンします。

```bash
# OpenCVのメインリポジトリをクローン
git clone https://github.com/opencv/opencv.git
# OpenCV Contribリポジトリ（追加モジュール）をクローン
git clone https://github.com/opencv/opencv_contrib.git
```

#### 特定バージョンの取得
安定したバージョン（例: 4.5.x）を使用する場合、以下のように各リポジトリでバージョンを指定します。

```bash
cd opencv
git checkout <desired_version>  # 例: git checkout 4.5.5
cd ../opencv_contrib
git checkout <desired_version>  # 同じバージョンを指定
```

### ３. CMakeでビルド設定
OpenCVのリポジトリと追加モジュール(opencv_contrib)をGitHubからクローンします。

```bash
cd opencv
mkdir build
cd build
```

次のコマンドでCUDAを有効にしたビルド設定を実行します。

```bash
cmake -D CMAKE_BUILD_TYPE=RELEASE \
      -D CMAKE_INSTALL_PREFIX=/usr/local \
      -D OPENCV_EXTRA_MODULES_PATH=../../opencv_contrib/modules \
      -D WITH_CUDA=ON \
      -D CUDA_ARCH_BIN=7.2 \
      -D WITH_CUDNN=ON \
      -D OPENCV_DNN_CUDA=ON \
      -D ENABLE_FAST_MATH=1 \
      -D CUDA_FAST_MATH=1 \
      -D WITH_CUBLAS=1 \
      ..
```

### ４. ビルドとインストール
OpenCVをビルドしてインストールします。

```bash
make -j$(nproc)
sudo make install
sudo ldconfig
```

