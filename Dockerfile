FROM ubuntu:20.04
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update
RUN apt-get install -y build-essential cmake clang libssl-dev vim  gcc-10 g++-10 gdb python3-pip libstdc++-10-dev libstdc++-10-doc

RUN update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-10 10
RUN update-alternatives --install /usr/bin/g++ g++ /usr/bin/g++-10 10
RUN pip install --no-cache-dir -r requirements.txt --break-system-packages
RUN conan profile new --detect default