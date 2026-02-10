# Linux内核分析

实现一个简易类 busybox 程序并替代其作为1号进程启动 (题目二)

- 能够起到和实验二busybox等效的功能，并能够替换到busybox作为1号进程

- 支持不少于8条Linux中的基础命令

- 能够在实验二的根文件系统环境下运行，并完成测试

---

### Introduction

按照 `/documents` 下的文档构建，并完成题目二实现简易 busybox。目录结构如下：

```
linux-core/
├── build-i386-linux-for-qemu/         # 内核构建相关
├── linux-2.6.24/                      # 内核源码
├── linux-2.6.24.tar.xz                # 内核源码压缩包
└── rootfsmaker/                       # 根文件系统(busybox实现所在目录)
    ├── busybox-1_5_stable/            # busybox源码
    ├── rootfs_template/               # 根文件系统源码
    ├── env.sh                         # 环境变量脚本
    ├── init.c                         # 1号进程入口程序
    ├── Makefile
    └── sim-busybox/                   # 简易busybox实现
        ├── include/                   # 实现命令的 .h 文件目录
        ├── src/                       # 实现命令源文件    
        └── README.md
```

启动：

注意可能需要修改一些路径：

- `/rootfsmaker/Makefile` 中的 `KERNEL_IMAG`

其他路径见实验文档。

```bash
# 启动, bzImage和initramfs.cpio.gz路径可能需要替换
qemu-system-i386 -kernel  ../linux-2.6.24/arch/x86/boot/bzImage -initrd initramfs.cpio.gz -append "console=ttyS0 rdinit=/init" -m 256M -nographic

# 编译并启动
cd rooftsmaker
make init_run
```

其他命令见 `/rootfsmaker/Makefile`


### busybox 实现

**如何添加实现命令**

1. 在 `/sim-busybox/include/` 定义 `下划线+命令名 ` 头文件

加下划线主要是与内置头文件区分，否则有可能报错

内容参考已实现命令，主要定义 `excute` (执行命令) 和 `printSimHelp` (简易帮助) 两个函数

2. 在 `/sim-busybox/src/` 实现对应的命令

主要形式是：

- `execute` 为执行入口，解析命令选项与参数，选项用 `flag` 记录

- `sim` 具体执行

- `printSimHelp` 在总 `help` 命令中简易显示帮助

- `help` 对应命令的帮助

各个函数参数相对统一，这样比较清晰一点

3. `/sim-busybox/init.c` 中添加命令调用

引入头文件, 在 `parse_and_execute` 中 /* 执行指令 */ 处添加命令的else if，并在 help 命令中调用相应 `printSimHelp` 


