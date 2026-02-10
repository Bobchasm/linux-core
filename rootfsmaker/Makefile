# 编译器
CC = gcc-4.1

# 编译选项
ARCH_FLAGS = -m32
OPT_FLAGS = -O2
# LINK_FLAGS = -static -s
LINK_FLAGS =
CFLAGS = $(ARCH_FLAGS) $(OPT_FLAGS) $(LINK_FLAGS) -I./sim-busybox/include
LDFLAGS = $(ARCH_FLAGS) $(LINK_FLAGS)

# 内核地址
KERNEL_IMAGE := ../linux-2.6.24/arch/x86/boot/bzImage

# 根文件系统
ROOTFS := initramfs.cpio.gz

# sim-busybox 对象文件
SIMBUSYBOX_OBJ_DIR = sim-busybox/obj

# 主程序
TARGET = init
MAIN_SRC = init.c
MAIN_OBJ = $(MAIN_SRC:.c=.o)

# 简易busybox
SIMBUSYBOX_SRC_DIR = sim-busybox/src
SIMBUSYBOX_SRCS = $(wildcard $(SIMBUSYBOX_SRC_DIR)/*.c)
SIMBUSYBOX_OBJS = $(patsubst $(SIMBUSYBOX_SRC_DIR)/%.c,$(SIMBUSYBOX_OBJ_DIR)/%.o,$(SIMBUSYBOX_SRCS))

# 所有对象文件
OBJS = $(MAIN_OBJ) $(SIMBUSYBOX_OBJS)

# 构建规则
all: $(SIMBUSYBOX_OBJ_DIR) $(TARGET)

# 创建 sim-busybox 对象目录
$(SIMBUSYBOX_OBJ_DIR):
	mkdir -p $(SIMBUSYBOX_OBJ_DIR)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(SIMBUSYBOX_OBJ_DIR)/%.o: $(SIMBUSYBOX_SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# 根文件系统构建
init_rootfs: $(TARGET)
	sudo rm rootfs -rf
	sudo cp rootfs_template rootfs -rf
	cp $(TARGET) rootfs
	cd rootfs && find . | cpio -o -H newc | gzip > ../$(ROOTFS)

bb_rootfs:
	sudo rm rootfs -rf
	sudo cp rootfs_template rootfs -rf
	cd busybox-1_5_stable && make install CONFIG_PREFIX=../rootfs
	cd rootfs && find . | cpio -o -H newc | gzip > ../$(ROOTFS)

# 运行
init_run:
	make clean
	make
	cp init rootfs
	cd rootfs && find . | cpio -o -H newc | gzip > ../$(ROOTFS) && cd ..
	qemu-system-i386 -kernel $(KERNEL_IMAGE) -initrd $(ROOTFS) -append "console=ttyS0 rdinit=/init" -m 256M -nographic

bb_run: $(ROOTFS)
	qemu-system-i386 -kernel $(KERNEL_IMAGE) -initrd $(ROOTFS) -append "console=ttyS0 rdinit=/bin/sh" -m 256M -nographic

# 清理
clean:
	rm -rf $(SIMBUSYBOX_OBJ_DIR)
	rm -f $(TARGET) $(MAIN_OBJ) $(ROOTFS)

.PHONY: all clean init_rootfs bb_rootfs init_run bb_run