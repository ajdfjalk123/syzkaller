package prog

import (
	"math/rand"
	"testing"
	"time"
	// 引入 Linux 目标定义 (这一步需要你先执行过 make extract)
	//	_ "github.com/google/syzkaller/sys/linux/gen"
)

func TestVerifyFuzzSetup(t *testing.T) {
	// 1. 初始化目标架构
	target, err := GetTarget("linux", "amd64")
	if err != nil {
		t.Fatal(err)
	}

	// 2. 初始化随机数种子
	rs := rand.NewSource(time.Now().UnixNano())

	t.Log("---------------------------------------------------")
	t.Log("开始验证: 检查生成的程序是否强制包含 syz_fuzz_setup")
	t.Log("---------------------------------------------------")

	// 【新增】：在测试中也准备好 ChoiceTable
	ct := target.DefaultChoiceTable()

	// 3. 尝试生成 5 个随机程序
	for i := 0; i < 5; i++ {
		// 生成一个包含 10 个调用的程序
		// 这里会调用你修改过的 Generate 函数
		p := target.Generate(rs, 10, ct)

		if len(p.Calls) == 0 {
			t.Fatalf("生成的程序为空！")
		}

		// 4. 验证第一个调用
		firstCall := p.Calls[0].Meta.Name

		if firstCall == "syz_fuzz_setup" {
			t.Logf("[PASS] 程序 #%d 第一行是: %s", i, firstCall)
		} else {
			t.Errorf("[FAIL] 程序 #%d 第一行是: %s (预期: syz_fuzz_setup)", i, firstCall)
			// 如果失败，打印出生成的程序内容以便调试
			t.Logf("程序内容:\n%s", p.Serialize())
		}
	}
}
