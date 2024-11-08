## Copyright 2018-present Network Optix, Inc. Licensed under MPL 2.0: www.mozilla.org/MPL/2.0/

# 最低限必要なCMakeのバージョンを指定
cmake_minimum_required(VERSION 3.15)

# MSVCコンパイラでマルチスレッドランタイムを使用する設定
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

# プロジェクトの名前とバージョンを指定
project(opencv_object_detection_analytics_plugin)

# メタデータSDKのバージョンとディレクトリを設定
set(metadataSdkVersion "5.0.0.35270")
set(metadataSdkDir "" CACHE PATH
        "Path to unpacked VMS Metadata SDK zip. Tested with version ${metadataSdkVersion}.")

# メタデータSDKのディレクトリが設定されていない場合、エラーメッセージを表示してビルドを停止
if(metadataSdkDir STREQUAL "")
    message(FATAL_ERROR "metadataSdkDir cache variable is undefined.")
endif()

# ARTIFACTORY_URLが設定されていない場合のデフォルトURLを指定
if(NOT DEFINED ARTIFACTORY_URL)
    set(ARTIFACTORY_URL "https://artifactory.nxvms.dev/artifactory/artifacts/nx_open_integrations")
endif()

# CMakeのモジュールパスとプレフィックスパスにビルドディレクトリを追加
list(APPEND CMAKE_MODULE_PATH ${CMAKE_BINARY_DIR})
list(APPEND CMAKE_PREFIX_PATH ${CMAKE_BINARY_DIR})

# Conan用のCMakeスクリプトをダウンロード
if(NOT EXISTS "${CMAKE_BINARY_DIR}/conan.cmake")
    message(STATUS "Downloading conan.cmake from https://github.com/conan-io/cmake-conan")
    file(DOWNLOAD "https://raw.githubusercontent.com/conan-io/cmake-conan/master/conan.cmake"
            "${CMAKE_BINARY_DIR}/conan.cmake")
endif()
include(${CMAKE_BINARY_DIR}/conan.cmake)

# Windows用のConan設定
if(WIN32)
    set(CONAN_VS_RUNTIME_MT_SETTING "compiler.runtime=MT")
endif()

# OpenCVの各種オプション設定
set(OPENCV_OPTIONS
        opencv:parallel=False                  # 並列処理を無効化
        opencv:contrib=True                    # Contribモジュールを有効化
        opencv:contrib_freetype=False          # freetypeモジュールを無効化
        opencv:contrib_sfm=False               # sfmモジュールを無効化
        opencv:with_jpeg=False                 # jpegライブラリを無効化
        opencv:with_png=False                  # pngライブラリを無効化
        opencv:with_tiff=False                 # tiffライブラリを無効化
        opencv:with_jpeg2000=False             # jpeg2000ライブラリを無効化
        opencv:with_openexr=False              # openexrライブラリを無効化
        opencv:with_eigen=False                # eigenライブラリを無効化
        opencv:with_webp=False                 # webpライブラリを無効化
        opencv:with_quirc=False                # quircライブラリを無効化
        opencv:with_cuda=False                 # CUDAサポートを無効化
        opencv:with_cublas=False               # cuBLASサポートを無効化
        opencv:dnn=True                        # DNNモジュールを有効化
        opencv:with_ffmpeg=False               # ffmpegサポートを無効化
)

# UNIXシステム用の特定のオプション設定
if(UNIX)
    set(OPENCV_OPTIONS
            ${OPENCV_OPTIONS}
            opencv:fPIC=True                    # Position Independent Code (PIC) を有効化
            opencv:with_gtk=False               # GTKサポートを無効化
            opencv:with_cufft=False             # cuFFTサポートを無効化
            opencv:with_v4l=False               # Video for Linuxサポートを無効化
    )
endif()

# Conanを使って依存関係を解決、OpenCVをインストール
conan_cmake_run(BUILD_TYPE "Release")
conan_cmake_configure(REQUIRES opencv/4.5.5
        GENERATORS cmake_find_package
        OPTIONS ${OPENCV_OPTIONS}
        SETTINGS ${CONAN_VS_RUNTIME_MT_SETTING}
)
conan_cmake_install(PATH_OR_REFERENCE .
        OPTIONS ${OPENCV_OPTIONS}
        SETTINGS ${CONAN_VS_RUNTIME_MT_SETTING}
        BUILD missing
)

# 必要なOpenCVパッケージをロード
find_package(OpenCV REQUIRED)

# モデルファイルのダウンロード設定
set(model_file_names
        MobileNetSSD.caffemodel
        MobileNetSSD.prototxt
)
foreach(model_file_name IN LISTS model_file_names)
    set(model_file "${CMAKE_BINARY_DIR}/${model_file_name}")
    list(APPEND model_files "${model_file}")
    if(NOT EXISTS "${model_file}")
        message("Downloading ${model_file_name}")
        file(DOWNLOAD
                "${ARTIFACTORY_URL}/opencv_object_detection_analytics_plugin/models/${model_file_name}"
                "${model_file}"
                SHOW_PROGRESS
                STATUS DOWNLOAD_STATUS
        )
        list(GET DOWNLOAD_STATUS 0 STATUS_CODE)
        if(NOT STATUS_CODE EQUAL 0)
            file(REMOVE "${model_file}")
            message(FATAL_ERROR "Error downloading ${ARTIFACTORY_URL}/opencv_object_detection_analytics_plugin/models/${model_file_name}")
        endif()
    else()
        message("${model_file_name} already exists")
    endif()
endforeach()

# C++標準をC++17に設定
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)

# コンパイル時のコードの可視性設定と位置独立コードの有効化
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Linux用の特定のリンク設定
if(UNIX)
    # Linuxでは、プラグイン.soライブラリの`rpath`を"$ORIGIN"に設定し、`runpath`を設定しない
    string(APPEND CMAKE_SHARED_LINKER_FLAGS " -Wl,--disable-new-dtags")
endif()
set(CMAKE_SKIP_BUILD_RPATH ON)
set(CMAKE_BUILD_WITH_INSTALL_RPATH ON)
set(CMAKE_INSTALL_RPATH "$ORIGIN")

# WindowsとUNIX用のAPIエクスポートマクロを設定
if(WIN32)
    set(API_EXPORT_MACRO "__declspec(dllexport)")
elseif(UNIX)
    set(API_EXPORT_MACRO "__attribute__((visibility(\"default\")))")
endif()

#--------------------------------------------------------------------------------------------------
# nx_kitライブラリの定義（静的）

set(nxKitLibraryType "STATIC" CACHE STRING "" FORCE)
set(nxKitWithTests "YES" CACHE STRING "" FORCE)

# nx_kitディレクトリをサブディレクトリとして追加
add_subdirectory(${metadataSdkDir}/nx_kit ${CMAKE_CURRENT_BINARY_DIR}/nx_kit)

#--------------------------------------------------------------------------------------------------
# nx_sdkライブラリの定義（静的）, nx_kitに依存

set(SDK_SRC_DIR ${metadataSdkDir}/src)
# SDKディレクトリ内の全ソースファイルを再帰的に取得
file(GLOB_RECURSE SDK_SRC ${SDK_SRC_DIR}/*)

# nx_sdk静的ライブラリを作成し、インクルードディレクトリを設定
add_library(nx_sdk STATIC ${SDK_SRC})
target_include_directories(nx_sdk PUBLIC ${SDK_SRC_DIR})
target_link_libraries(nx_sdk PRIVATE nx_kit)

# エクスポートマクロを定義
target_compile_definitions(nx_sdk PRIVATE NX_PLUGIN_API=${API_EXPORT_MACRO})

#--------------------------------------------------------------------------------------------------
# opencv_object_detection_analytics_pluginライブラリの定義（動的）, nx_kitおよびnx_sdkに依存

set(OPENCV_OBJECT_DETECTION_ANALYTICS_PLUGIN_SRC_DIR ${CMAKE_CURRENT_LIST_DIR}/src)
# ソースディレクトリ内の全ソースファイルを再帰的に取得
file(GLOB_RECURSE OPENCV_OBJECT_DETECTION_ANALYTICS_PLUGIN_SRC
        ${OPENCV_OBJECT_DETECTION_ANALYTICS_PLUGIN_SRC_DIR}/*)

# 動的ライブラリを作成し、依存関係をリンク
add_library(opencv_object_detection_analytics_plugin SHARED
        ${OPENCV_OBJECT_DETECTION_ANALYTICS_PLUGIN_SRC})
target_include_directories(opencv_object_detection_analytics_plugin PRIVATE
        ${OPENCV_ANALYTICS_PLUGIN_SRC_DIR})
set(CMAKE_EXE_LINKER_FLAGS " -static")
target_link_libraries(opencv_object_detection_analytics_plugin
        nx_kit
        nx_sdk
        opencv::core opencv::flann opencv::imgproc opencv::imgcodecs opencv::dnn opencv::opencv_dnn opencv::ml
        opencv::plot opencv::opencv_features2d opencv::opencv_calib3d opencv::datasets opencv::video opencv::tracking
)

# エクスポートマクロを定義
target_compile_definitions(opencv_object_detection_analytics_plugin
        PRIVATE NX_PLUGIN_API=${API_EXPORT_MACRO}
)