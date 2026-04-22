cmd_drivers/misc/mediatek/lcm/lcm_gpio.o := clang -Wp,-MD,drivers/misc/mediatek/lcm/.lcm_gpio.o.d  -nostdinc -isystem /home/windowskey02/lenovo_kernel/prebuilts/clang/host/linux-x86/clang-r383902/lib64/clang/11.0.1/include -I../arch/arm64/include -I./arch/arm64/include/generated  -I../include -I../drivers/misc/mediatek/include -I./include -I../arch/arm64/include/uapi -I./arch/arm64/include/generated/uapi -I../include/uapi -I./include/generated/uapi -include ../include/linux/kconfig.h -include ../include/linux/compiler_types.h  -I../drivers/misc/mediatek/lcm -Idrivers/misc/mediatek/lcm -D__KERNEL__ -mlittle-endian -DKASAN_SHADOW_SCALE_SHIFT=3 -Qunused-arguments -Wall -Wundef -Wstrict-prototypes -Wno-trigraphs -fno-strict-aliasing -fno-common -fshort-wchar -Werror-implicit-function-declaration -Werror=return-type -Wno-format-security -std=gnu89 --target=aarch64-linux-gnu --prefix=aarch64-linux-gnu- --gcc-toolchain=/ -Werror=unknown-warning-option -fno-PIE -mgeneral-regs-only -DCONFIG_AS_LSE=1 -fno-asynchronous-unwind-tables -DKASAN_SHADOW_SCALE_SHIFT=3 -fno-delete-null-pointer-checks -Wno-int-in-bool-context -Wno-address-of-packed-member -O2 -Wframe-larger-than=2800 -fstack-protector-strong -Wno-format-invalid-specifier -Wno-gnu -Wno-tautological-compare -mno-global-merge -Wno-unused-const-variable -fno-omit-frame-pointer -fno-optimize-sibling-calls -g -Wdeclaration-after-statement -Wno-pointer-sign -Wno-array-bounds -fno-strict-overflow -fno-merge-all-constants -fno-stack-check -Werror=implicit-int -Werror=strict-prototypes -Werror=date-time -Werror=incompatible-pointer-types -fmacro-prefix-map=../= -Wno-initializer-overrides -Wno-unused-value -Wno-format -Wno-sign-compare -Wno-format-zero-length -Wno-uninitialized -Werror  -I../drivers/misc/mediatek/include  -I../drivers/misc/mediatek/include/mt-plat/mt6768/include  -I../drivers/misc/mediatek/include/mt-plat/  -I../drivers/mmc/host/mediatek/mt6768  -I../drivers/misc/mediatek/include/mt-plat/v1  -I../drivers/misc/mediatek/lcm/inc  -I../drivers/misc/mediatek/video/mt6768/dispsys  -I../drivers/misc/mediatek/video/mt6768/dispsys/mt6735  -I../drivers/misc/mediatek/video/mt6768/videox  -I../drivers/misc/mediatek/video/include -DFT8201AB_HD720_DSI_VDO_TIANMA -DFT8201AB_HD720_DSI_VDO_INX -DMTK_LCM_PHYSICAL_ROTATION=\"\"    -DKBUILD_BASENAME='"lcm_gpio"' -DKBUILD_MODNAME='"lcm_gpio"' -c -o drivers/misc/mediatek/lcm/.tmp_lcm_gpio.o ../drivers/misc/mediatek/lcm/lcm_gpio.c

source_drivers/misc/mediatek/lcm/lcm_gpio.o := ../drivers/misc/mediatek/lcm/lcm_gpio.c

deps_drivers/misc/mediatek/lcm/lcm_gpio.o := \
    $(wildcard include/config/mtk/legacy.h) \
    $(wildcard include/config/pinctrl.h) \
    $(wildcard include/config/of.h) \
  ../include/linux/kconfig.h \
    $(wildcard include/config/cpu/big/endian.h) \
    $(wildcard include/config/booger.h) \
    $(wildcard include/config/foo.h) \
  ../include/linux/compiler_types.h \
    $(wildcard include/config/have/arch/compiler/h.h) \
    $(wildcard include/config/enable/must/check.h) \
    $(wildcard include/config/arch/supports/optimized/inlining.h) \
    $(wildcard include/config/optimize/inlining.h) \
  ../include/linux/compiler-clang.h \
    $(wildcard include/config/lto/clang.h) \
    $(wildcard include/config/ftrace/mcount/record.h) \

drivers/misc/mediatek/lcm/lcm_gpio.o: $(deps_drivers/misc/mediatek/lcm/lcm_gpio.o)

$(deps_drivers/misc/mediatek/lcm/lcm_gpio.o):
