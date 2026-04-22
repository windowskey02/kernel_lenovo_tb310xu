#########################################################################
# File Name: kernel_build.sh
# Created Time: 2022年09月08日 星期四 16时26分59秒
#########################################################################
#!/bin/bash
ROOT_DIR=${PWD}
TARGET_OUT=../kernel-4.19/out
#CC=${PWD}/prebuilts/clang/host/linux-x86/clang-r383902/bin/clang
LD_LIBRARY_PATH=${PWD}/prebuilts/clang/host/linux-x86/clang-r383902/lib64:$LD_LIBRARY_PATH
PATH=${PWD}/prebuilts/clang/host/linux-x86/clang-r383902/bin:/${PWD}/prebuilts/gcc/linux-x86/aarch64/aarch64-linux-android-4.9/bin:/usr/bin:/bin:$PATH

export PATH=$PATH

make -j15 -C kernel-4.19 O=${TARGET_OUT} ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- LLVM=1 LLVM_IAS=1 HOSTLD=ld.lld HOSTLDFLAGS=-fuse-ld=lld LD=ld.lld HOSTCC=clang CC=clang ROOTDIR=${ROOT_DIR} PROJECT_DTB_NAMES='mediatek/t6100a_lte'  t6100a_lte_defconfig

make -j15 -C kernel-4.19 O=${TARGET_OUT} ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- LLVM=1 LLVM_IAS=1 HOSTLD=ld.lld HOSTLDFLAGS=-fuse-ld=lld LD=ld.lld HOSTCC=clang CC=clang ROOTDIR=${ROOT_DIR} PROJECT_DTB_NAMES='mediatek/t6100a_lte'

make -j15 -C kernel-4.19 O=${TARGET_OUT} ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- LLVM=1 LLVM_IAS=1 HOSTLD=ld.lld HOSTLDFLAGS=-fuse-ld=lld LD=ld.lld HOSTCC=clang CC=clang ROOTDIR=${ROOT_DIR} PROJECT_DTB_NAMES='mediatek/t6100a_lte' modules

make -j15 -C kernel-4.19 O=${TARGET_OUT} ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- LLVM=1 LLVM_IAS=1 HOSTLD=ld.lld HOSTLDFLAGS=-fuse-ld=lld LD=ld.lld HOSTCC=clang CC=clang ROOTDIR=${ROOT_DIR} PROJECT_DTB_NAMES='mediatek/t6100a_lte' modules_install INSTALL_MOD_PATH=../vendor


#YOU can get kernel img:
#out/arch/arm64/Image.gz



