FROM ubuntu:20.04
ENV DEBIAN_FRONTEND=noninteractive
RUN dpkg --add-architecture i386 && apt-get update && apt-get install -y --no-install-recommends gcc g++ gcc-multilib g++-multilib libc6-dev-i386 make cmake python3 file git binutils patchelf
