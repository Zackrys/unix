# GitHub上传与提交地址

本项目仓库地址为：https://github.com/Zackrys/unix 。下列步骤保留为自行维护仓库时的参考，YOUR_NAME是占位符。

## 方法一 浏览器上传

1. 解压源码ZIP，不要直接把ZIP作为唯一代码文件上传。
2. 登录自己的GitHub账号，右上角“+”选择“New repository”。仓库名可用unix-file-analyzer。
3. 选择仓库可见性。Public便于老师直接查看；Private需要给老师访问权限。仓库是否公开由你自己决定。
4. 可以先勾选Add README创建仓库，然后在仓库页面通过Add file、Upload files上传项目内容。上传本项目README时覆盖初始README即可。
5. 将src、include、samples、tests、scripts、docs、evidence、Makefile和README.md拖入上传区域，保留目录结构。不要只上传源码截图，不必上传build中的可执行文件。
6. 完成Commit changes。浏览器如果未带入隐藏的.github文件夹或.gitignore，可另行添加；它们不影响本地三项核心功能。
7. 检查仓库根目录直接能看到Makefile、README.md及src。打开src/thread_mode.c确认包含pthread_create；打开src/process_mode.c确认包含fork。
8. 复制仓库主页地址，形如https://github.com/YOUR_NAME/unix-file-analyzer，在提交页面填写该实际地址，并同步填写功能点表。

## 方法二 Git命令上传

在GitHub先创建一个空仓库，不要自动添加README。以下命令由你在自己的终端中运行，用户名和URL换成自己的。Git提交需要自己的姓名和邮箱，若尚未设置，请先按Git提示配置。

```sh
cd unix-file-analyzer
git init
git add .
git commit -m "Implement UNIX file analyzer with pthreads and fork"
git branch -M main
git remote add origin https://github.com/YOUR_NAME/unix-file-analyzer.git
git push -u origin main
```

认证按GitHub正常流程完成，不在源码、报告或聊天中填写密码或Token。仓库上传完成后，老师应能从仓库主页浏览源码，必要时用Code、Download ZIP重新下载并运行make test核验。

官方参考：https://docs.github.com/en/repositories/creating-and-managing-repositories/quickstart-for-repositories
