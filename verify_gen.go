package main

import (
	"fmt"
	"math/rand"
	"time"

	"github.com/google/syzkaller/prog"
	// _ "github.com/google/syzkaller/sys/linux/gen" // 导入 Linux 目标定义
)

func main() {
	// 1. 初始化目标架构 (linux/amd64)
	target, err := prog.GetTarget("linux", "amd64")
	if err != nil {
		panic(err)
	}

	// 2. 初始化随机数种子
	rs := rand.NewSource(time.Now().UnixNano())

	// 3. 尝试生成 5 个随机程序
	fmt.Println("Start generating programs...")
	for i := 0; i < 5; i++ {
		// 生成一个包含 10 个调用的程序
		p := target.Generate(rs, 10, nil)

		// 4. 打印生成的程序代码
		fmt.Printf("--- Program #%d ---\n", i)
		// 序列化为 syz 文本格式
		code := p.Serialize()
		fmt.Printf("%s\n", code)

		// 5. 验证：检查第一行是否是 syz_fuzz_setup
		if len(p.Calls) > 0 && p.Calls[0].Meta.Name == "syz_fuzz_setup" {
			fmt.Println("[PASS] First call IS syz_fuzz_setup")
		} else {
			fmt.Println("[FAIL] First call is NOT syz_fuzz_setup")
		}
		fmt.Println("-------------------")
	}
}
