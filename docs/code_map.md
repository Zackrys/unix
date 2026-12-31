# 代码讲解定位

行号按本包源码生成；若你修改源码，请以函数名重新定位。

## src/main.c
- run_serial：第9、57行
- int main：第33行

## src/analyze.c
- void analyze_file：第17行

## src/thread_mode.c
- static void *thread_worker：第13行
- int run_threads：第20行
- pthread_create(：第31、35行
- pthread_join(：第40行

## src/process_mode.c
- int run_processes：第35行
- pipe(channels：第42行
- children[i] = fork：第55行
- write_all(channels：第63行
- read_all(channels：第74行
- waitpid(：第82行
