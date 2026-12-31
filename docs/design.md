# 设计与技术要求对应

本项目选择本地文件统计任务，输入1至32个普通文件，输出每个文件的行数、单词数、字节数、工作任务编号、进程PID及总计。实现范围为课程介绍第8页技术要求表的第1至第3项，不申报第4至第18项。

## 统一数据流

main解析参数并分配FileResult数组，按mode进入serial、thread或process。每种模式均调用analyze_file，执行open、fstat、read、close。模式结束后主程序按输入顺序输出，每个成功结果参与汇总，失败结果显示具体错误。

## 多线程

ThreadTask绑定文件路径和独占结果槽。工作函数接收void*任务指针，调用analyze_file并返回。任务数组在整个run_threads期间有效，主线程在返回前join所有已启动线程，不把循环变量地址传给所有线程。各线程不同时修改同一结果槽，因此无需互斥锁。pthread_create失败只影响对应任务，已创建线程仍正常join。

## 多进程

先创建每个任务的管道，随后fork。子进程只保留自己管道的写端，完成统计后write_all传回FileResult，再以_exit退出。父进程关闭全部写端，read_all读取结构，再waitpid等待并检查退出状态，处理EINTR、短读与短写。结构不包含指针，仅供同一程序fork出的进程传输，不是跨机器网络协议。

所有子进程先启动，父进程才开始读取和等待，所以没有在fork循环内立即waitpid导致串行化。主程序按参数选择单独的执行模式，不把线程和fork混在一次执行中。每个任务只运行一次，任务完成即回收，没有池化复用。

## 限制

文件读取为流式处理，单个缓冲区8192字节，不把完整文件装入内存。最多32个任务，避免无上限创建线程和进程。lines统计LF，words按ASCII空白分隔，不声称统计Unicode字符数或中文自然语言词数。多线程PID相同仅验证进程身份，线程创建本身由pthread_create代码和测试路径证明，PID不是线程ID。小文件不一定加速，未做性能排名。

## 验证

make test运行20项unittest，覆盖空文件、无尾部换行、CRLF、UTF-8、跨8192字节缓冲区的长单词、NUL与随机数据、文件名转义、部分失败、目录和FIFO拒绝、32任务上限及进程PID。独立参考由Python字节统计提供，并对照LC_ALL=C下的wc结果。实际输出保存在evidence/test_results.txt。

## API参考

- Linux man-pages pthread_create：https://man7.org/linux/man-pages/man3/pthread_create.3.html
- Linux man-pages pthread_join：https://man7.org/linux/man-pages/man3/pthread_join.3.html
- Linux man-pages fork：https://man7.org/linux/man-pages/man2/fork.2.html
- Linux man-pages pipe：https://man7.org/linux/man-pages/man2/pipe.2.html
- Linux man-pages waitpid：https://man7.org/linux/man-pages/man2/wait.2.html

课程要求来自用户提供的《课程介绍》第8页嵌入的技术要求表，提交格式来自当前成果提交页面截图。程序和测试为本项目编写。
