# UNIX文件批量统计工具

UNIX操作系统基础课程项目。使用C语言实现串行、多线程、多进程三种文件统计模式。

| 序号 | 课程要求 | 实现位置 |
|---|---|---|
| 1 | UNIX系统下可编译运行 | Makefile、src/main.c、src/analyze.c |
| 2 | 代码中包含多线程部分 | src/thread_mode.c，pthread_create与pthread_join |
| 3 | 代码中包含多进程部分 | src/process_mode.c，fork、pipe与waitpid |

## 环境

需要支持POSIX接口的Linux/UNIX环境、C编译器与make。测试脚本需Python 3。

Windows在WSL Ubuntu中运行。



## 编译和运行

先将整个项目解压，进入包含Makefile的目录。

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

三种模式都应输出TOTAL successful=3/3 lines=5 words=16 bytes=117。

## 统计口径

- lines：换行字节LF的数量，与LC_ALL=C下wc -l一致。文件最后一段若没有LF，不额外加1行。
- words：由ASCII空白字符分隔的连续非空白字节段，与LC_ALL=C下wc -w一致。中文连续文本也按一个字节段计，不做中文分词。
- bytes：实际读取的原始字节数量，UTF-8汉字通常占多个字节，不等同于字符数。
- 只接受普通文件，支持空文件、中文与空格路径。一次最多32个文件。

## 参数与错误处理

```sh
./build/unix-analyzer --help
./build/unix-analyzer --mode process --json -- samples/alpha.txt samples/beta.txt
./build/unix-analyzer --mode thread -- samples/alpha.txt samples/not-found.txt
```


退出码0表示全部成功，1表示至少一个文件或工作任务失败，2表示参数错误或不可恢复的线程等待错误。

## 实现说明

多线程模式为每个文件创建一个工作线程，先完成全部pthread_create，再统一pthread_join。没有共享计数器，也没有锁、条件变量或线程池。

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

