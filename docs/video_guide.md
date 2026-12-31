# 讲解视频录制与逐段讲稿

建议录制约8分钟，输出MP4。画面包含PPT、Linux终端和代码编辑器。不要求露脸。以下时间均为计划时间，不代表已经录制的视频；录完后将功能点实施表中的实际时间列改为真实时间。

## 录制前准备

解压源码并在Linux、WSL Ubuntu或Linux虚拟机进入项目目录，先执行make test确认环境。终端字体调大到看得清代码和输出，准备打开src/thread_mode.c与src/process_mode.c。不要在普通Windows命令提示符中演示fork。PPT从生成的演示文稿菜单导出.pptx，补上自己的姓名与学号。

## 00分00秒至00分40秒 项目与范围

画面：PPT第1至第3页。

可以这样讲：

“老师好，我的项目是UNIX文件批量统计工具。它接受多个文件，统计每个文件的行数、单词数和字节数，并汇总结果。本次对应课程要求前三项：UNIX下可编译运行、包含多线程部分、包含多进程部分。程序提供串行、thread和process三种模式，便于对照同一个任务在不同执行方式下的实现。”

“这里行数按换行字节计算，单词按ASCII空白分隔，字节数是原始字节，不是中文字符数。”

## 00分40秒至01分40秒 证明可编译运行

画面：切到Linux终端，依次输入以下命令。不要只展示已有截图。

```sh
pwd
uname -s
cc --version
make clean
make
./build/unix-analyzer --help
```

可以这样讲：

“我在当前Linux环境编译运行。Makefile调用C编译器，使用C11和pthread编译链接选项。现在先清理旧构建再重新编译，生成build/unix-analyzer。help显示可用模式与输入限制，说明程序已经能正常启动。这部分对应技术要求第1项。”

## 01分40秒至02分30秒 样例与串行基准

画面：查看样例并运行串行。

```sh
cat samples/alpha.txt samples/beta.txt samples/notes.txt
LC_ALL=C wc -l -w -c samples/alpha.txt samples/beta.txt samples/notes.txt
./build/unix-analyzer --mode serial -- samples/alpha.txt samples/beta.txt samples/notes.txt
```

可以这样讲：

“这三个样例总计5行、16个单词、117字节。先用系统wc作为直观对照，再运行串行版本。串行版本逐个处理文件，后面两个并发版本都应得到相同结果。每次PID不同属于正常现象。”

## 02分30秒至03分50秒 多线程运行与代码

画面：先运行，再打开src/thread_mode.c，重点指向thread_worker、pthread_create循环和pthread_join循环。

```sh
./build/unix-analyzer --mode thread -- samples/alpha.txt samples/beta.txt samples/notes.txt
```

可以这样讲：

“thread模式为每个文件启动一个工作线程。先创建所有线程，再统一join等待，避免创建一个就马上等待一个而把流程串行化。每个ThreadTask包含一个文件路径和独立的结果地址。工作线程调用同一个analyze_file函数，写入各自results位置。”

“各工作任务显示相同PID，因为线程属于同一个进程。这里WORKER是任务编号，不是操作系统线程ID。多线程的直接代码依据是pthread_create。每个线程独占一个结果槽，主线程等全部join完成才汇总，所以没有多个线程同时修改同一个计数器，不需要额外的锁。这部分对应第2项。”

## 03分50秒至05分20秒 多进程运行与代码

画面：运行process，再打开src/process_mode.c。指向pipe、fork、子分支、write_all、read_all和waitpid。

```sh
./build/unix-analyzer --mode process -- samples/alpha.txt samples/beta.txt samples/notes.txt
```

可以这样讲：

“process模式为每个文件fork一个子进程，可以看到各任务PID互不相同，也不同于父进程。fork返回0进入子进程分支，返回正数时父进程拿到子PID。这里先启动所有子进程，之后再接收结果并等待。”

“子进程拥有独立地址空间，所以修改自己的局部结果不会自动更新父进程数组。我为每个任务创建一个匿名管道，子进程统计完通过写端发送结果结构，父进程从读端接收，最后用waitpid回收子进程。代码关闭了无关的管道端，也处理了读写中断和短读短写。子进程使用_exit退出。这部分对应第3项。”

“thread和process是分别选择的运行模式，并没有在多个线程运行时再fork。”

## 05分20秒至06分10秒 错误处理与JSON

画面：演示一个正常文件和一个不存在文件，再展示JSON。

```sh
./build/unix-analyzer --mode thread -- samples/alpha.txt samples/not-found.txt
echo $?
./build/unix-analyzer --mode process --json -- samples/alpha.txt samples/beta.txt
```

可以这样讲：

“不存在的文件会显示错误，程序仍保留成功文件的统计，退出码为1。总计只包含成功文件。JSON输出方便后续脚本读取。本项目每次最多处理32个普通文件，目录和FIFO会被拒绝。”

## 06分10秒至07分00秒 自动测试

画面：现场运行make test并展示OK，打开tests/test_analyzer.py的PID检查与wc对照测试。

```sh
make test
```

可以这样讲：

“测试覆盖空文件、无尾部换行、UTF-8、长单词跨缓冲区、中文路径、部分失败、32任务上限等情况。使用独立的Python字节统计作为参考，还对照C语言环境下的wc。process模式检查子PID互不相同，另外两种模式检查PID与主进程相同。当前应显示Ran 20 tests和OK，实际耗时以本机输出为准。”

## 07分00秒至08分00秒 总结与提交材料

画面：PPT最后一页，然后展示自己的真实GitHub仓库目录和功能点表。

可以这样讲：

“本项目完成课程要求前三项。同一套统计函数由不同执行模式复用，三种模式统计结果一致。线程之间共享地址空间但分别写独立结果，进程之间需要管道传递结果，主程序分别通过join和waitpid完成等待与回收。”

“并发不意味着小文件一定更快，所以本项目没有声称某个模式具有性能优势。代码、运行说明和测试记录已放在这个仓库。功能点表列出了对应代码位置和视频中的实际时间点。”

最后一句中的仓库必须已经真实上传，若尚未上传，先完成上传再录制这一段。

## 老师可能追问

1. 为什么线程不用锁？因为工作线程写各自的结果结构，主线程等join后才读取，没有共享计数器的并发写。
2. 能不能让子进程直接写父进程数组？普通fork之后不能自动共享修改，需要管道等进程间通信。
3. 不调用waitpid会怎样？子进程结束后可能保留僵尸状态，父进程需要回收。
4. 为什么不在创建循环里立即join或wait？立即等待会限制任务重叠执行。
5. 创建了线程是不是一定同时运行？不是，调度由操作系统决定，创建方式提供并发执行的可能。
6. 多线程和多进程哪个更快？取决于文件规模、I/O和创建开销，本项目没有性能对比结论。
7. 为什么没有网络功能？本次按要求只实现第1至第3项，题目选择本地文件处理。
8. 最后一行没有换行为什么显示0行？行数口径与wc -l一致，统计的是LF字节数量。

## 提交前检查

- 视频里实际演示重新编译、多线程运行、多进程运行及对应代码，不能只翻PPT。
- MP4能播放、终端字迹清楚、麦克风声音可听清。
- 录制结束后填写表中的实际视频时间点，不把计划时间当实际时间。
- GitHub字段填写自己的真实仓库主页链接，PPT导出.pptx，功能点表上传.xlsx。
