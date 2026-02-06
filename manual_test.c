#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <stdint.h>

// ================= 配置区域 =================
#define DEVICE_PATH "/dev/fuzz_ctrl"

// 命令码 (必须与驱动一致)
#define CMD_FUZZ_ENABLE   0x4004F501
#define CMD_PREPARE_DATA  0xF510
#define CMD_READ_PORT8    0x4004F504

// 数据结构
#define BUF_LEN 1024
#define DMA_BUF_LEN 65536

typedef struct fuzz_input {
    char msr_data[BUF_LEN];
    char cpuid_data[BUF_LEN];
    char pio_data[BUF_LEN];
    char mmio_data[BUF_LEN];
    char dma_data[DMA_BUF_LEN];
} __attribute__((packed)) fuzz_input_t;

// ================= 模拟 syz_fuzz_setup =================
// 这完全对应你在 executor/common_linux.h 中的实现
static int syz_fuzz_setup(fuzz_input_t *data) {
    int fd = open(DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        perror("[-] syz_fuzz_setup: open failed");
        return -1;
    }

    int target = 1;
    // 1. Enable
    if (ioctl(fd, CMD_FUZZ_ENABLE, &target) < 0) {
        perror("[-] syz_fuzz_setup: enable failed");
        close(fd);
        return -1;
    }

    // 2. Prepare
    if (ioctl(fd, CMD_PREPARE_DATA, data) < 0) {
        perror("[-] syz_fuzz_setup: prepare failed");
        close(fd);
        return -1;
    }

    // 返回 FD 供后续调用使用
    return fd;
}

// ================= 主逻辑 =================
int main() {
    printf("[*] Starting Manual Fuzz Test (Pair-wise Mode)...\n");

    // 准备随机数据
    fuzz_input_t *input = calloc(1, sizeof(fuzz_input_t));
    if (!input) return 1;
    
    // 模拟 Syzkaller 的循环：执行 5 次 "成对调用"
    for (int i = 0; i < 5; i++) {
        printf("\n=== Iteration %d ===\n", i);

        // 填充一些变异数据，方便在 dmesg 观察变化
        memset(input->msr_data, 'A' + i, 10); 
        memset(input->dma_data, i, 10);

        // -------------------------------------------------
        // 步骤 A: 调用 setup (模拟 Syzkaller 强制插入的前缀)
        // -------------------------------------------------
        printf("[+] Step 1: Calling syz_fuzz_setup...\n");
        int fd = syz_fuzz_setup(input);
        
        if (fd < 0) {
            printf("[-] Setup failed, skipping target call.\n");
            continue;
        }
        printf("[+] Setup success, fd = %d. Host Fuzzing should be ACTIVE now.\n", fd);

        // -------------------------------------------------
        // 步骤 B: 调用 Target Syscall (模拟业务调用)
        // -------------------------------------------------
        printf("[+] Step 2: Calling Target IOCTL (READ_PORT8)...\n");
        int port = 0x3F8;
        int ret = ioctl(fd, CMD_READ_PORT8, &port);
        if (ret < 0) {
            perror("[-] Target ioctl failed");
        } else {
            printf("[+] Target ioctl success.\n");
        }

        // -------------------------------------------------
        // 步骤 C: 清理 (Syzkaller 会在程序结束时关闭 fd)
        // -------------------------------------------------
        // 注意：这里我们手动关闭，模拟 fd 生命周期结束
        close(fd);
        
        // 简单延时，防止日志刷太快看不清 (Syzkaller 实际运行极快)
        usleep(100000); 
    }

    free(input);
    printf("[*] Test finished.\n");
    return 0;
}
