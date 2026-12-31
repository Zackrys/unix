# UNIX文件批量统计工具

UNIX操作系统基础课程项目。使用C语言实现串行、多线程、多进程三种文件统计模式，只申报课程技术要求第1、2、3项。

| 序号 | 课程要求 | 实现位置 |
|---|---|---|
| 1 | UNIX系统下可编译运行 | Makefile、src/main.c、src/analyze.c |
| 2 | 代码中包含多线程部分 | src/thread_mode.c，pthread_create与pthread_join |
| 3 | 代码中包含多进程部分 | src/process_mode.c，fork、pipe与waitpid |

## 环境

需要支持POSIX接口的Linux/UNIX环境、C编译器与make。测试脚本另需Python 3，无第三方Python包。已在当前Linux环境实测编译并通过20项测试；macOS已配置CI工作流，但尚未运行远端CI，不把它写成已实测。

Windows请在WSL Ubuntu或Linux虚拟机中运行。Visual Studio/MSVC和普通Windows命令提示符不能直接编译pthread和fork代码。

Ubuntu缺少工具时，自己在终端执行：

```sh
sudo apt update
sudo apt install build-essential python3
```

## 编译和运行

先将整个项目解压，进入包含Makefile的目录。目录名如带-main后缀，请以实际目录名为准。

```sh
cd unix-file-analyzer
make
make demo
make test
```

分别演示：

```sh
./build/unix-analyzer --mode serial -- samples/alpha.txt samples/beta.txt samples/notes.txt
./build/unix-analyzer --mode thread -- samples/alpha.txt samples/beta.txt samples/notes.txt
./build/unix-analyzer --mode process -- samples/alpha.txt samples/beta.txt samples/notes.txt
```

三种模式都应输出TOTAL successful=3/3 lines=5 words=16 bytes=117。PID由操作系统动态分配，每次不同属于正常现象。thread模式下各工作任务PID相同，process模式下子进程PID互不相同且不同于父进程。

## 统计口径

- lines：换行字节LF的数量，与LC_ALL=C下wc -l一致。文件最后一段若没有LF，不额外加1行。
- words：由ASCII空白字符分隔的连续非空白字节段，与LC_ALL=C下wc -w一致。中文连续文本也按一个字节段计，不做中文分词。
- bytes：实际读取的原始字节数量，UTF-8汉字通常占多个字节，不等同于字符数。
- 只接受普通文件，支持空文件、中文与空格路径。一次最多32个文件。读取过程中请勿修改文件，结果反映实际读取内容而非文件系统快照。

## 参数与错误处理

```sh
./build/unix-analyzer --help
./build/unix-analyzer --mode process --json -- samples/alpha.txt samples/beta.txt
./build/unix-analyzer --mode thread -- samples/alpha.txt samples/not-found.txt
```

路径含空格请加引号。以连字符开头的文件名应放在--后。JSON路径要求有效UTF-8文件名，普通表格输出可显示原始文件名字节。

退出码0表示全部成功，1表示至少一个文件或工作任务失败，2表示参数错误或不可恢复的线程等待错误。部分文件失败时，程序继续处理其余文件，TOTAL只汇总成功结果。目录和FIFO会被拒绝，不会等待FIFO写入方。

## 实现说明

多线程模式为每个文件创建一个工作线程，先完成全部pthread_create，再统一pthread_join。每个线程只写results[i]，主线程在全部join后汇总。没有共享计数器，也没有锁、条件变量或线程池。

多进程模式为每个文件fork一个子进程，先创建全部子进程，再读取管道与waitpid。每个子进程有自己的地址空间，不能直接修改父进程结果，故通过专属匿名管道传回固定结构体。子进程关闭无关管道端，父进程关闭写端并回收所有成功创建的子进程。

每次运行仅选择一种模式，不在运行着多个线程时调用fork。并发不保证加速，尤其小文件通常受创建开销影响。项目未做性能加速声明。

## 文件说明

- include/analyzer.h：结果结构与模式接口。
- src/main.c：参数解析、模式选择、串行执行、统一输出。
- src/analyze.c：文件读取与统计。
- src/thread_mode.c：线程任务与创建回收。
- src/process_mode.c：进程创建、管道传输、子进程回收。
- tests/test_analyzer.py：20项自动测试。
- samples/：3个演示文本文件。
- evidence/：本次真实编译环境、测试输出、演示输出及样例JSON。
- docs/：设计说明、代码定位、录制讲解和GitHub上传说明。
- scripts/demo.sh：依次运行三种模式。
- .github/workflows/ci.yml：上传GitHub后可触发Linux与macOS构建测试。远端是否通过以实际Actions结果为准。

## 提交

代码仓库：https://github.com/Zackrys/unix

1. 将完整源码上传自己的GitHub仓库，在平台填写真实仓库主页地址，不填写本地路径或ZIP下载地址。
2. 将讲解PPT导出为.pptx后上传。
3. 按docs/video_guide.md录制.mp4，展示实际运行与对应代码。
4. 上传功能点实施情况.xlsx。填写姓名学号、真实仓库地址和实际视频时间点。计划时间只用于排练。

课程介绍第8页写AtomGit，当前提交页面写GitHub，本项目按当前页面准备。如老师要求AtomGit，可将同一源码同步上传，保留实际可访问链接。
